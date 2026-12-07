/***************************************************************************//**
 * @file opuscustomcodec.c
 * @brief Audio frame encoding and decoding with Opus using the custom API
 *******************************************************************************
 * # License
 * <b>Copyright 2026 Silicon Laboratories Inc. www.silabs.com</b>
 *******************************************************************************
 *
 * SPDX-License-Identifier: LicenseRef-MSLA
 *
 * The licensor of this software is Silicon Laboratories Inc. Your use of this
 * software is governed by the terms of Silicon Labs Master Software License
 * Agreement (MSLA) available at
 * www.silabs.com/about-us/legal/master-software-license-agreement. This
 * software is distributed to you in Source Code format and is governed by the
 * sections of the MSLA applicable to Source Code.
 *
 ******************************************************************************/

#include "opuscustomcodec.h"
#include "system.h"

#include <opus_custom.h>

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#define OPUS_TOTAL_BITS                     16

const opuscustomcodec_config_t default_opuscustom_config = {
  .sample_rate = OPUS_SAMPLE_RATE,
  .channels = OPUS_CHANNELS,
  .frame_time = OPUS_FRAME_TIME_MS,
  .data_rate = OPUS_DATA_RATE,
  .noise_bits = OPUS_NOISE_BITS,
  .vbr_mode = OPUS_VBR_MODE,
  .vbr_constrained = OPUS_VBR_CONSTRAINED,
  .complexity = OPUS_COMPLEXITY,
};

static opuscustomcodec_config_t last_config = default_opuscustom_config;

#define OPUS_VALID_BITS(cfg)                (OPUS_TOTAL_BITS - (cfg)->noise_bits)

static OpusCustomMode* custom;
static OpusCustomEncoder *enc;
static OpusCustomDecoder *dec;

void opuscustomcodec_destroy(void)
{
  if (dec) {
    opus_custom_decoder_destroy(dec);
    dec = NULL;
  }

  if (enc) {
    opus_custom_encoder_destroy(enc);
    enc = NULL;
  }

  if (custom) {
    opus_custom_mode_destroy(custom);
    custom = NULL;
  }
}

static bool opuscustomcodec_init_internal(const opuscustomcodec_config_t *cfg, bool init_enc, bool init_dec)
{
  int err = 0;

  if (!cfg) {
    cfg = &last_config;
  }

  if (init_enc) {
    if (enc) {
      opus_custom_encoder_destroy(enc);
      enc = NULL;
    }

    enc = opus_custom_encoder_create(custom, cfg->channels, &err);
    if (!enc || err != OPUS_OK) {
      printf("%s: Failed to create custom Opus encoder: %s\n", __func__, opus_strerror(err));

      enc = NULL;
      goto cleanup_dec;
    }

    if ((err = opus_custom_encoder_ctl(enc, OPUS_SET_BITRATE(cfg->data_rate))) != OPUS_OK) {
      printf("%s: OPUS_SET_BITRATE failed: %s\n", __func__, opus_strerror(err));

      goto cleanup_enc;
    }

    if ((err = opus_custom_encoder_ctl(enc, OPUS_SET_LSB_DEPTH(OPUS_VALID_BITS(cfg)))) != OPUS_OK) {
      printf("%s: OPUS_SET_LSB_DEPTH failed: %s\n", __func__, opus_strerror(err));

      goto cleanup_enc;
    }

    if ((err = opus_custom_encoder_ctl(enc, OPUS_SET_VBR(cfg->vbr_mode))) != OPUS_OK) {
      printf("%s: OPUS_SET_VBR failed: %s\n", __func__, opus_strerror(err));

      goto cleanup_enc;
    }

    if ((err = opus_custom_encoder_ctl(enc, OPUS_SET_VBR_CONSTRAINT(cfg->vbr_constrained))) != OPUS_OK) {
      printf("%s: OPUS_SET_VBR_CONSTRAINT failed: %s\n", __func__, opus_strerror(err));

      goto cleanup_enc;
    }

    if ((err = opus_custom_encoder_ctl(enc, OPUS_SET_COMPLEXITY(cfg->complexity))) != OPUS_OK) {
      printf("%s: OPUS_SET_COMPLEXITY failed: %s\n", __func__, opus_strerror(err));

      goto cleanup_enc;
    }
  }

  if (init_dec) {
    if (dec) {
      opus_custom_decoder_destroy(dec);
      dec = NULL;
    }

    dec = opus_custom_decoder_create(custom, cfg->channels, &err);
    if (!dec || err != OPUS_OK) {
      printf("%s: Failed to create custom Opus decoder: %s\n", __func__, opus_strerror(err));

      dec = NULL;
      goto cleanup_enc;
    }
  }

  last_config = *cfg;

  return true;

  cleanup_dec:
  if (dec) {
    opus_custom_decoder_destroy(dec);
    dec = NULL;
  }

  cleanup_enc:
  if (init_enc && enc) {
    opus_custom_encoder_destroy(enc);
    enc = NULL;
  }

  return false;
}

bool opuscustomcodec_init(const opuscustomcodec_config_t *cfg)
{
  int err;

  if (!cfg) {
    cfg = &last_config;
  }

  if (custom) {
    if (dec) {
      opus_custom_decoder_destroy(dec);
      dec = NULL;
    }

    if (enc) {
      opus_custom_encoder_destroy(enc);
      enc = NULL;
    }

    opus_custom_mode_destroy(custom);
    custom = NULL;
  }

  custom = opus_custom_mode_create(cfg->sample_rate, cfg->sample_rate * cfg->frame_time / MSECS_PER_SEC, &err);
  if (err < 0) {
    printf("%s: Failed to create a custom mode: %s\n", __func__, opus_strerror(err));

    return false;
  }

  return opuscustomcodec_init_internal(cfg, true, true);
}

int opuscustomcodec_decode(const unsigned char *data, int len,
                           int16_t *pcm, int frame_size,
                           int16_t *next_pcm,
                           bool prev_lost,
                           bool lost)
{
  (void)next_pcm;
  (void)prev_lost;
  int decoded_samples;

  if (!pcm || frame_size <= 0 || (lost ? (data || len != 0) : (!data || len <= 0))) {
    printf("%s: Called with invalid parameters.\n", __func__);

    return -1;
  }

  if (!dec) {
    printf("%s: Decoder is not initialized.\n", __func__);

    return -1;
  }

  if (!lost) {
    decoded_samples = opus_custom_decode(dec, data, len, pcm, frame_size);
    if (decoded_samples < 0) {
      printf("%s: opus_custom_decode() failed: %s\n", __func__, opus_strerror(decoded_samples));

      opus_custom_decoder_destroy(dec);
      dec = NULL;
      if (!opuscustomcodec_init_internal(NULL, false, true)) {
        return -1;
      }

      decoded_samples = opus_custom_decode(dec, NULL, 0, pcm, frame_size);
      if (decoded_samples < 0) {
        printf("%s: opus_custom_decode() failed: %s\n", __func__, opus_strerror(decoded_samples));

        return -1;
      }
    }

    if (decoded_samples != frame_size) {
      printf("%s: opus_decode() returned unexpected number of samples: %d\n", __func__, decoded_samples);

      return -1;
    }
  } else {
    decoded_samples = opus_custom_decode(dec, NULL, 0, pcm, frame_size);
    if (decoded_samples < 0) {
      printf("%s: opus_custom_decode() failed: %s\n", __func__, opus_strerror(decoded_samples));

      return -1;
    }

    if (decoded_samples != frame_size) {
      printf("%s: opus_decode() returned unexpected number of samples: %d\n", __func__, decoded_samples);

      return -1;
    }
  }

  // always 1 frame is decoded
  return 1;
}

int opuscustomcodec_encode(const int16_t *pcm, int frame_size,
                           unsigned char *data, int max_len)
{
  int encoded_bytes;

  if (!pcm || frame_size <= 0 || !data || max_len <= 0) {
    printf("%s: Called with invalid parameters.\n", __func__);

    return -1;
  }

  if (!enc) {
    printf("%s: Encoder is not initialized.\n", __func__);

    return -1;
  }

  encoded_bytes = opus_custom_encode(enc, pcm, frame_size, data, max_len);
  if (encoded_bytes < 0) {
    printf("%s: opus_custom_encode() failed: %s\n", __func__, opus_strerror(encoded_bytes));

    return -1;
  }

  return encoded_bytes;
}

bool opuscustomcodec_reset_encoder(void)
{
  int res;

  if (!enc) {
    printf("%s: Encoder is not initialized.\n", __func__);

    return false;
  }

  res = opus_custom_encoder_ctl(enc, OPUS_RESET_STATE);
  if (res < 0) {
    printf("%s: opus_custom_encoder_ctl() failed: %s\n", __func__, opus_strerror(res));

    return false;
  }

  return true;
}

bool opuscustomcodec_reset_decoder(void)
{
  int res;

  if (!dec) {
    printf("%s: Decoder is not initialized.\n", __func__);

    return false;
  }

  res = opus_custom_decoder_ctl(dec, OPUS_RESET_STATE);
  if (res < 0) {
    printf("%s: opus_custom_decoder_ctl() failed: %s\n", __func__, opus_strerror(res));

    return false;
  }

  return true;
}
