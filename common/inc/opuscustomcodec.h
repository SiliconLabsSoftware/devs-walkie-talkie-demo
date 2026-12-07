/***************************************************************************//**
 * @file opuscustomcodec.h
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

#ifndef OPUSCUSTOMCODEC__H
#define OPUSCUSTOMCODEC__H

#include "opuscodec_config.h"

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/***************************************************************************//**
 * @addtogroup opuscodec Audio Frame Encoding and Decoding with Opus
 *
 * Wrapper around the Opus Custom API for fixed-frame audio paths that do not
 * use the standard Opus operating modes.
 * @{
 ******************************************************************************/

/***************************************************************************//**
 * @brief Runtime configuration for the Opus Custom encoder/decoder pair.
 ******************************************************************************/
typedef struct opuscustomcodec_config{
  int sample_rate;      /**< Codec sample rate in Hz. */
  int channels;         /**< Number of channels (1 or 2). */
  int frame_time;       /**< Frame duration in milliseconds. */
  int data_rate;        /**< Target bitrate in bit/s. */
  int noise_bits;       /**< Number of low bits treated as noise (0..8). */
  int vbr_mode;         /**< Non-zero enables VBR, zero uses CBR. */
  int vbr_constrained;  /**< Non-zero constrains VBR instantaneous bitrate. */
  int complexity;       /**< Encoder complexity level (0..10). */
} opuscustomcodec_config_t;

/***************************************************************************//**
 * @brief Built-in configuration initialized from `opuscodec_config.h`.
 ******************************************************************************/
extern const opuscustomcodec_config_t default_opuscustom_config;

/***************************************************************************//**
 * @brief Initialize or reinitialize custom mode, encoder and decoder.
 *
 * @param[in] cfg Configuration to apply, or NULL to reuse previous settings.
 * @return `true` on successful initialization, `false` on any setup failure.
 * @note
 *   Pass NULL in @p cfg to reuse the last successful configuration (default
 *   settings on first call).
 ******************************************************************************/
bool opuscustomcodec_init(const opuscustomcodec_config_t *cfg);

/***************************************************************************//**
 * @brief Destroy custom mode, encoder and decoder instances.
 *
 * Safe to call multiple times.
 ******************************************************************************/
void opuscustomcodec_destroy(void);

/***************************************************************************//**
 * @brief Decode one frame or generate packet-loss concealment output.
 *
 * @param[in] data Encoded packet bytes, or NULL when @p lost is true.
 * @param[in] len Packet length in bytes, or 0 when @p lost is true.
 * @param[out] pcm Output PCM for the decoded frame.
 * @param[in] frame_size Expected frame size in samples per channel.
 * @param[out] next_pcm Unused; kept for API compatibility.
 * @param[in] prev_lost Unused; kept for API compatibility.
 * @param[in] lost true if the current packet is lost.
 * @return `1` on success when one frame was produced, `-1` on error.
 *
 * @note
 *   If @p lost is false, @p data must point to a packet and @p len must be
 *   positive. If @p lost is true, @p data must be NULL and @p len must be 0.
 ******************************************************************************/
int opuscustomcodec_decode(const unsigned char *data, int len,
                           int16_t *pcm, int frame_size,
                           int16_t *next_pcm,
                           bool prev_lost,
                           bool lost);

/***************************************************************************//**
 * @brief Encode one PCM frame with the Opus Custom encoder.
 *
 * @param[in] pcm Input PCM samples.
 * @param[in] frame_size Frame size in samples per channel.
 * @param[out] data Output buffer for encoded bytes.
 * @param[in] max_len Size of @p data in bytes.
 * @return Encoded byte count on success, `-1` on error.
 ******************************************************************************/
int opuscustomcodec_encode(const int16_t *pcm, int frame_size,
                           unsigned char *data, int max_len);

/***************************************************************************//**
 * @brief Reset the Opus Custom encoder.
 *
 * @return `true` when the encoder was reset successfully, `false` otherwise.
 ******************************************************************************/
bool opuscustomcodec_reset_encoder(void);

/***************************************************************************//**
 * @brief Reset the Opus Custom decoder.
 *
 * @return `true` when the decoder was reset successfully, `false` otherwise.
 ******************************************************************************/
bool opuscustomcodec_reset_decoder(void);

/** @} (end addtogroup opuscodec) */

#ifdef __cplusplus
}
#endif

#endif
