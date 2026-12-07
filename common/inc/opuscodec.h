/***************************************************************************//**
 * @file opuscodec.h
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

#ifndef OPUSCODEC__H
#define OPUSCODEC__H

#include "opuscodec_config.h"

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/***************************************************************************//**
 * @addtogroup opuscodec Audio Frame Encoding and Decoding with Opus
 *
 * Thin wrapper around the bundled Opus encoder and decoder that keeps the demo
 * applications on a small, fixed audio-frame API.
 * @{
 ******************************************************************************/

/***************************************************************************//**
 * @brief Runtime configuration for the Opus encoder/decoder pair.
 ******************************************************************************/
typedef struct opuscodec_config {
  int sample_rate;       /**< Codec sample rate in Hz. */
  int channels;          /**< Number of channels (1 or 2). */
  int force_mono;        /**< Non-zero encodes mono, zero keeps @ref channels. */
  int application_type;  /**< Opus application (for example @ref OPUS_APPLICATION_VOIP). */
  int data_rate;         /**< Target bitrate in bit/s. */
  int signal_type;       /**< Expected signal type (for example @ref OPUS_SIGNAL_VOICE). */
  int max_bandwidth;     /**< Max bandwidth, or 0 to leave it unrestricted. */
  int forced_mode;       /**< Forced Opus mode, or 0 to let the encoder decide. */
  int skip_silence;      /**< Non-zero enables DTX/silence skipping. */
  int noise_bits;        /**< Number of low bits treated as noise (0..8). */
  int decoder_gain;      /**< Decoder gain in Q8 dB units used by OPUS_SET_GAIN. */
  int vbr_mode;          /**< Non-zero enables VBR, zero uses CBR. */
  int vbr_constrained;   /**< Non-zero constrains VBR instantaneous bitrate. */
#if OPUSCODEC_FEC_DYNAMIC
  int enable_fec;        /**< Non-zero enables in-band FEC, zero disables it. */
#endif
  int packet_loss_perc;  /**< Expected packet loss percent (0..100). */
  int complexity;        /**< Encoder complexity level (0..10). */
} opuscodec_config_t;

/***************************************************************************//**
 * @brief Built-in configuration initialized from `opuscodec_config.h`.
 ******************************************************************************/
extern const opuscodec_config_t default_opus_config;

/***************************************************************************//**
 * @brief Initialize or reinitialize encoder and decoder instances.
 *
 * @param[in] cfg Configuration to apply, or NULL to reuse previous settings.
 * @return `true` on successful initialization, `false` on any setup failure.
 *
 * @note
 *   Pass NULL in @p cfg to reuse the last successful configuration (default
 *   settings on first call).
 ******************************************************************************/
bool opuscodec_init(const opuscodec_config_t *cfg);

/***************************************************************************//**
 * @brief Destroy encoder and decoder instances.
 *
 * Safe to call multiple times.
 ******************************************************************************/
void opuscodec_destroy(void);

/***************************************************************************//**
 * @brief Decode one frame with packet-loss and optional FEC handling.
 *
 * @param[in] data Encoded packet bytes, or NULL when @p lost is true.
 * @param[in] len Packet length in bytes, or 0 when @p lost is true.
 * @param[out] pcm Output PCM for the current frame.
 * @param[in] frame_size Expected frame size in samples per channel.
 * @param[out] next_pcm Output PCM for a recovered previous frame when FEC
 *                      emits two frames; required when FEC is enabled.
 * @param[in] prev_lost true if the previous packet was lost.
 * @param[in] lost true if the current packet is lost.
 * @return Decoded frame count:
 *         - `2`: FEC recovered previous frame and decoded current frame
 *         - `1`: exactly one frame produced (normal decode or PLC)
 *         - `0`: no frame emitted because FEC waits for recovery
 *         - `-1`: invalid parameters, uninitialized codec, or decode error
 * @note
 *   If @p lost is false, @p data must point to a packet and @p len must be
 *   positive. If @p lost is true, @p data must be NULL and @p len must be 0.
 ******************************************************************************/
int opuscodec_decode(const unsigned char *data, int len,
                     int16_t *pcm, int frame_size,
                     int16_t *next_pcm,
                     bool prev_lost,
                     bool lost);

/***************************************************************************//**
 * @brief Encode one PCM frame.
 *
 * @param[in] pcm Input PCM samples.
 * @param[in] frame_size Frame size in samples per channel.
 * @param[out] data Output buffer for encoded bytes.
 * @param[in] max_len Size of @p data in bytes.
 * @return Encoded byte count on success, `-1` on error.
 ******************************************************************************/
int opuscodec_encode(const int16_t *pcm, int frame_size,
                     unsigned char *data, int max_len);

/***************************************************************************//**
 * @brief Reset the Opus encoder.
 *
 * @return `true` when the encoder was reset successfully, `false` otherwise.
 ******************************************************************************/
bool opuscodec_reset_encoder(void);

/***************************************************************************//**
 * @brief Reset the Opus decoder.
 *
 * @return `true` when the decoder was reset successfully, `false` otherwise.
 ******************************************************************************/
bool opuscodec_reset_decoder(void);

/** @} (end addtogroup opuscodec) */

#ifdef __cplusplus
}
#endif

#endif
