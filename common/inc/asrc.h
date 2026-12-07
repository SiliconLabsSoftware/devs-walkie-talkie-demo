/***************************************************************************//**
 * @file asrc.h
 * @brief Continuous fixed-point audio clock-drift resampler.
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

#ifndef ASRC_H
#define ASRC_H

#include <stdbool.h>
#include <stdint.h>

#include "audio_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/***************************************************************************//**
 * @addtogroup asrc Asynchronous audio sample-rate conversion
 *
 * One instance, signed 16-bit PCM, and one or two interleaved channels. All
 * calls must be serialized, including calls from an IRQ. No heap, blocking
 * operations, or floating-point arithmetic are used by the resampler.
 *
 * Cubic Lagrange interpolation in Farrow form targets small clock differences
 * near unity. It is not a band-limited converter for large sample-rate changes;
 * high-frequency attenuation depends on fractional phase. Overshoot saturates
 * to signed 16-bit PCM.
 * @{
 ******************************************************************************/

/** Input samples advanced per output sample at unity, in unsigned Q2.30. */
#define ASRC_STEP_UNITY_Q30                 UINT32_C(1073741824)

#define ASRC_HISTORY_FRAMES                 3U

typedef struct {
  uint32_t phase_q30;  /* Next output position relative to the next block. */
  unsigned int channels;
  int16_t history[ASRC_HISTORY_FRAMES][AUDIO_MAX_CHANNELS];
  bool initialized;
  bool history_valid;
} asrc_state_t;

/***************************************************************************//**
 * @brief Initialize the instance; repeated initialization preserves the stream.
 *
 * @param[in] state The ASRC instance to initialize.
 * @param[in] channels 1 or 2, limited by AUDIO_MAX_CHANNELS.
 *
 * @return True on success, false on invalid number of channels given.
 ******************************************************************************/
bool asrc_init(asrc_state_t *state, unsigned int channels);

/***************************************************************************//**
 * @brief Discard the stream and deinitialize; safe to call repeatedly.
 *
 * @param[in] state The ASRC instance to deinitialize.
 *
 * @return Always true. No caller-owned buffers are released.
 ******************************************************************************/
bool asrc_deinit(asrc_state_t *state);

/***************************************************************************//**
 * @brief Discard phase/history and allow a new channel count for a new stream.
 *
 * @param[in] state The ASRC instance to reset.
 *
 * @return True on success, false if not initialized.
 * @note Pending samples are discarded; this is not an end-of-stream flush.
 ******************************************************************************/
bool asrc_reset(asrc_state_t *state);

/***************************************************************************//**
 * @brief Resample a block, carrying fractional phase and history between calls.
 *
 * @param[in] state The ASRC instance to use.
 * @param[in,out] buf On entry, an exclusively owned audiobuf_alloc() buffer
 *   containing interleaved input PCM. On success, replaced by a newly allocated
 *   output buffer and the input is released. The caller owns the output even
 *   when zero samples are produced and must eventually release it.
 * @param[in,out] spc Input/output samples per channel. Input must be in
 *   1..AUDIO_MAX_BUFFER_SIZE_SPC; output is in 0..AUDIO_MAX_BUFFER_SIZE_SPC.
 * @param[in] step_q30 Nonzero unsigned Q2.30 input-sample advance per output
 *   sample, normally input_rate / playback_rate. Unity is ASRC_STEP_UNITY_Q30.
 *   Larger values produce fewer samples; smaller values produce more. One
 *   step unit is about 0.0009313 ppm at unity. Changes preserve the next output
 *   position; the new step determines the advance after each output this call.
 *
 * @return True on success. False for invalid arguments, an uninitialized
 *   instance, pool exhaustion, or failure to release the input.
 *   On failure, *buf, *spc and  input contents/ownership are unchanged.
 *   The stream state is unspecified after failure and requires reset before reuse.
 *
 * @pre The audio pool is initialized and the input has at least *spc * channels
 *   samples. Neither pointer argument may point inside the audio buffer.
 * @note A fixed delay of two input samples provides real future neighbours
 *   across block boundaries. Startup history repeats the first frame; the last
 *   two input frames remain pending in history at the end of a stream. Even at
 *   unity, a separate output buffer is allocated and the delay is retained.
 * @note Expansion needs spare output capacity: a maximum-size input may fail
 *   even just below unity. Leave headroom in incoming blocks. Zero-length
 *   outputs must not be submitted to an I2S/DMA transfer.
 * @note May run in IRQ context subject to the audio pool's IRQ/priority rules.
 *   Requires one free audio buffer in addition to the input; no scratch buffer.
 ******************************************************************************/
bool asrc_resample(asrc_state_t *state, int16_t **buf, unsigned int *spc, uint32_t step_q30);

/** @} (end addtogroup asrc) */

#ifdef __cplusplus
}
#endif

#endif
