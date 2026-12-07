/***************************************************************************//**
 * @file opuscodec.c
 * @brief Audio frame encoding and decoding with Opus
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

#include "opuscodec.h"

#include <opus.h>

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#define OPUS_TOTAL_BITS                     16

const opuscodec_config_t default_opus_config = {
  .sample_rate = OPUS_SAMPLE_RATE,
  .channels = OPUS_CHANNELS,
  .force_mono = OPUS_FORCE_MONO,
  .application_type = OPUS_APPLICATION_TYPE,
  .data_rate = OPUS_DATA_RATE,
  .signal_type = OPUS_SIGNAL_TYPE,
  .forced_mode = OPUS_FORCED_MODE,
  .skip_silence = OPUS_SKIP_SILENCE,
  .noise_bits = OPUS_NOISE_BITS,
  .decoder_gain = OPUS_DECODER_GAIN,
  .vbr_mode = OPUS_VBR_MODE,
  .vbr_constrained = OPUS_VBR_CONSTRAINED,
#if OPUSCODEC_FEC_DYNAMIC
  .enable_fec = OPUS_ENABLE_FEC,
#endif
  .packet_loss_perc = OPUS_PACKET_LOSS_PERC,
  .complexity = OPUS_COMPLEXITY,
};

static opuscodec_config_t last_config = default_opus_config;

#define OPUS_ENCODED_CHANNELS(cfg)          (((cfg)->force_mono) ? 1 : (cfg)->channels)
#define OPUS_VALID_BITS(cfg)                (OPUS_TOTAL_BITS - (cfg)->noise_bits)

#if OPUSCODEC_FEC_DYNAMIC
#define OPUS_FEC_CHOOSER(cfg)               ((cfg)->enable_fec)
#else
#define OPUS_FEC_CHOOSER(cfg)               OPUS_ENABLE_FEC
#endif

static OpusEncoder *enc;
static OpusDecoder *dec;

void opuscodec_destroy(void)
{
  if (dec) {
    opus_decoder_destroy(dec);
    dec = NULL;
  }

  if (enc) {
    opus_encoder_destroy(enc);
    enc = NULL;
  }
}

static bool opuscodec_init_internal(const opuscodec_config_t *cfg, bool init_enc, bool init_dec)
{
  int err = 0;

  if (!cfg) {
    cfg = &last_config;
  }

  if (init_enc) {
    if (enc) {
      opus_encoder_destroy(enc);
      enc = NULL;
    }

    enc = opus_encoder_create(cfg->sample_rate, cfg->channels, cfg->application_type, &err);
    if (!enc || err != OPUS_OK) {
      printf("%s: Failed to create Opus encoder: %s\n", __func__, opus_strerror(err));

      enc = NULL;
      goto cleanup_dec;
    }

    if ((err = opus_encoder_ctl(enc, OPUS_SET_FORCE_CHANNELS(OPUS_ENCODED_CHANNELS(cfg)))) != OPUS_OK) {
      printf("%s: OPUS_SET_FORCE_CHANNELS failed: %s\n", __func__, opus_strerror(err));

      goto cleanup_enc;
    }

    if ((err = opus_encoder_ctl(enc, OPUS_SET_BITRATE(cfg->data_rate))) != OPUS_OK) {
      printf("%s: OPUS_SET_BITRATE failed: %s\n", __func__, opus_strerror(err));

      goto cleanup_enc;
    }

    if ((err = opus_encoder_ctl(enc, OPUS_SET_SIGNAL(cfg->signal_type))) != OPUS_OK) {
      printf("%s: OPUS_SET_SIGNAL failed: %s\n", __func__, opus_strerror(err));

      goto cleanup_enc;
    }

    if (cfg->max_bandwidth) {
      if ((err = opus_encoder_ctl(enc, OPUS_SET_MAX_BANDWIDTH(cfg->max_bandwidth))) != OPUS_OK) {
        printf("%s: OPUS_SET_MAX_BANDWIDTH failed: %s\n", __func__, opus_strerror(err));

        goto cleanup_enc;
      }
    }

    if (cfg->forced_mode > 0) {
      if ((err = opus_encoder_ctl(enc, OPUS_SET_FORCE_MODE(cfg->forced_mode))) != OPUS_OK) {
        printf("%s: OPUS_SET_FORCE_MODE failed: %s\n", __func__, opus_strerror(err));

        goto cleanup_enc;
      }
    }

    if ((err = opus_encoder_ctl(enc, OPUS_SET_DTX(cfg->skip_silence))) != OPUS_OK) {
      printf("%s: OPUS_SET_DTX failed: %s\n", __func__, opus_strerror(err));

      goto cleanup_enc;
    }

    if ((err = opus_encoder_ctl(enc, OPUS_SET_LSB_DEPTH(OPUS_VALID_BITS(cfg)))) != OPUS_OK) {
      printf("%s: OPUS_SET_LSB_DEPTH failed: %s\n", __func__, opus_strerror(err));

      goto cleanup_enc;
    }

    if ((err = opus_encoder_ctl(enc, OPUS_SET_VBR(cfg->vbr_mode))) != OPUS_OK) {
      printf("%s: OPUS_SET_VBR failed: %s\n", __func__, opus_strerror(err));

      goto cleanup_enc;
    }

    if ((err = opus_encoder_ctl(enc, OPUS_SET_VBR_CONSTRAINT(cfg->vbr_constrained))) != OPUS_OK) {
      printf("%s: OPUS_SET_VBR_CONSTRAINT failed: %s\n", __func__, opus_strerror(err));

      goto cleanup_enc;
    }

    if ((err = opus_encoder_ctl(enc, OPUS_SET_INBAND_FEC(OPUS_FEC_CHOOSER(cfg)))) != OPUS_OK) {
      printf("%s: OPUS_SET_INBAND_FEC failed: %s\n", __func__, opus_strerror(err));

      goto cleanup_enc;
    }

    if ((err = opus_encoder_ctl(enc, OPUS_SET_PACKET_LOSS_PERC(cfg->packet_loss_perc))) != OPUS_OK) {
      printf("%s: OPUS_SET_PACKET_LOSS_PERC failed: %s\n", __func__, opus_strerror(err));

      goto cleanup_enc;
    }

    if ((err = opus_encoder_ctl(enc, OPUS_SET_COMPLEXITY(cfg->complexity))) != OPUS_OK) {
      printf("%s: OPUS_SET_COMPLEXITY failed: %s\n", __func__, opus_strerror(err));

      goto cleanup_enc;
    }
  }

  if (init_dec) {
    if (dec) {
      opus_decoder_destroy(dec);
      dec = NULL;
    }

    dec = opus_decoder_create(cfg->sample_rate, cfg->channels, &err);
    if (!dec || err != OPUS_OK) {
      printf("%s: Failed to create Opus decoder: %s\n", __func__, opus_strerror(err));

      dec = NULL;
      goto cleanup_enc;
    }

    if ((err = opus_decoder_ctl(dec, OPUS_SET_GAIN(cfg->decoder_gain))) != OPUS_OK) {
      printf("%s: OPUS_SET_GAIN failed: %s\n", __func__, opus_strerror(err));

      goto cleanup_dec;
    }
  }

  last_config = *cfg;

  return true;

  cleanup_dec:
  if (dec) {
    opus_decoder_destroy(dec);
    dec = NULL;
  }

  cleanup_enc:
  if (init_enc && enc) {
    opus_encoder_destroy(enc);
    enc = NULL;
  }

  return false;
}

bool opuscodec_init(const opuscodec_config_t *cfg)
{
  return opuscodec_init_internal(cfg, true, true);
}

int opuscodec_decode(const unsigned char *data, int len,
                     int16_t *pcm, int frame_size,
                     int16_t *next_pcm,
                     bool prev_lost,
                     bool lost)
{
#if !OPUS_ENABLE_FEC && !OPUSCODEC_FEC_DYNAMIC
  (void)next_pcm;
  (void)prev_lost;
#endif
  int output_frames = 0;
  int decoded_samples;

  if (!pcm || frame_size <= 0 || (lost ? (data || len != 0) : (!data || len <= 0))) {
    printf("%s: Called with invalid parameters.\n", __func__);

    return -1;
  }

#if OPUSCODEC_FEC_DYNAMIC
  if (last_config.enable_fec) {
#endif
#if OPUS_ENABLE_FEC || OPUSCODEC_FEC_DYNAMIC
  if (!next_pcm) {
    printf("%s: Called with invalid parameters.\n", __func__);

    return -1;
  }
#endif
#if OPUSCODEC_FEC_DYNAMIC
}
#endif

  if (!dec) {
    printf("%s: Decoder is not initialized.\n", __func__);

    return -1;
  }

  if (!lost) {
#if OPUSCODEC_FEC_DYNAMIC
    if (last_config.enable_fec) {
#endif
#if OPUS_ENABLE_FEC || OPUSCODEC_FEC_DYNAMIC
    if (prev_lost) {
      decoded_samples = opus_decode(dec, data, len, pcm, frame_size, 1);
      if (decoded_samples < 0) {
        printf("%s: opus_decode() failed: %s\n", __func__, opus_strerror(decoded_samples));

        opus_decoder_destroy(dec);
        dec = NULL;
        if (!opuscodec_init_internal(NULL, false, true)) {
          return -1;
        }

        decoded_samples = opus_decode(dec, NULL, 0, pcm, frame_size, 0);
        if (decoded_samples < 0) {
          printf("%s: opus_decode() failed: %s\n", __func__, opus_strerror(decoded_samples));

          return -1;
        }
      }

      if (decoded_samples != frame_size) {
        printf("%s: opus_decode() returned unexpected number of samples: %d\n", __func__, decoded_samples);

        return -1;
      }

      pcm = next_pcm;
      output_frames++;
    } else {
      // nothing to do here, the previous frame has already been handled
    }
#endif
#if OPUSCODEC_FEC_DYNAMIC
  }
#endif

    decoded_samples = opus_decode(dec, data, len, pcm, frame_size, 0);
    if (decoded_samples < 0) {
      printf("%s: opus_decode() failed: %s\n", __func__, opus_strerror(decoded_samples));

      opus_decoder_destroy(dec);
      dec = NULL;
      if (!opuscodec_init_internal(NULL, false, true)) {
        return -1;
      }

      decoded_samples = opus_decode(dec, NULL, 0, pcm, frame_size, 0);
      if (decoded_samples < 0) {
        printf("%s: opus_decode() failed: %s\n", __func__, opus_strerror(decoded_samples));

        return -1;
      }
    }

    if (decoded_samples != frame_size) {
      printf("%s: opus_decode() returned unexpected number of samples: %d\n", __func__, decoded_samples);

      return -1;
    }

    output_frames++;
  } else
  // In case of FEC is in effect:
  //   if the previous frame was lost too, it is not possible to recover it -> empty frame
  //   if the previous frame was not lost -> do no nothing
  //   in both cases the current lost frame still could be recovered in the next round
  // Without FEC:
  //   the state of the previous frame is not relevant -> empty frame
#if OPUSCODEC_FEC_DYNAMIC
  if (!last_config.enable_fec || prev_lost)
#elif OPUS_ENABLE_FEC
  if (prev_lost)
#endif
  {
    decoded_samples = opus_decode(dec, NULL, 0, pcm, frame_size, 0);
    if (decoded_samples < 0) {
      printf("%s: opus_decode() failed: %s\n", __func__, opus_strerror(decoded_samples));

      return -1;
    }

    if (decoded_samples != frame_size) {
      printf("%s: opus_decode() returned unexpected number of samples: %d\n", __func__, decoded_samples);

      return -1;
    }

    output_frames++;
  }
#if OPUSCODEC_FEC_DYNAMIC || OPUS_ENABLE_FEC
  else {
    // do nothing
  }
#endif

  return output_frames;
}

int opuscodec_encode(const int16_t *pcm, int frame_size,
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

  encoded_bytes = opus_encode(enc, pcm, frame_size, data, max_len);
  if (encoded_bytes < 0) {
    printf("%s: opus_encode() failed: %s\n", __func__, opus_strerror(encoded_bytes));

    return -1;
  }

  return encoded_bytes;
}

bool opuscodec_reset_encoder(void)
{
  int res;

  if (!enc) {
    printf("%s: Encoder is not initialized.\n", __func__);

    return false;
  }

  res = opus_encoder_ctl(enc, OPUS_RESET_STATE);
  if (res < 0) {
    printf("%s: opus_encoder_ctl() failed: %s\n", __func__, opus_strerror(res));

    return false;
  }

  return true;
}

bool opuscodec_reset_decoder(void)
{
  int res;

  if (!dec) {
    printf("%s: Decoder is not initialized.\n", __func__);

    return false;
  }

  res = opus_decoder_ctl(dec, OPUS_RESET_STATE);
  if (res < 0) {
    printf("%s: opus_decoder_ctl() failed: %s\n", __func__, opus_strerror(res));

    return false;
  }

  return true;
}
