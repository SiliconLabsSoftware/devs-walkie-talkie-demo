/***************************************************************************//**
 * @file asrc.c
 * @brief Continuous fixed-point cubic Farrow resampler.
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

#include "asrc.h"

#include "audiobuf.h"
#include "dma_driver.h"

#include <limits.h>
#include <stddef.h>

#if defined(__ARM_FEATURE_DSP) && (__ARM_FEATURE_DSP == 1)
#include "cmsis_compiler.h"
#endif

#define ASRC_PHASE_BITS                     30U
#define ASRC_PHASE_MASK                     (ASRC_STEP_UNITY_Q30 - 1U)

_Static_assert(AUDIO_SAMPLE_SIZE == 16U, "ASRC requires signed 16-bit PCM");
_Static_assert(AUDIO_MAX_BUFFER_SIZE_SPC > 0U
               && AUDIO_MAX_BUFFER_SIZE_SPC <= UINT_MAX / AUDIO_MAX_CHANNELS,
               "ASRC frame indexing must fit unsigned int");
/* Arm GCC/Clang/IAR implement the signed shifts used in fixed-point rounding. */
_Static_assert((-1 >> 1) == -1, "ASRC requires arithmetic signed right shifts");

#if defined(__ARM_FEATURE_DSP) && (__ARM_FEATURE_DSP == 1)
static inline uint32_t asrc_pack(int16_t low, int16_t high)
{
  /* Construct lanes explicitly: no alignment, aliasing, or endian assumptions. */
  return (uint32_t)(uint16_t)low | ((uint32_t)(uint16_t)high << 16U);
}
#endif

static inline int32_t asrc_mul_q30(int32_t value, int32_t fraction)
{
  /* Round to nearest, ties towards +infinity, retaining all 30 phase bits. */
  return (int32_t)(((int64_t)value * fraction + (INT64_C(1) << 29U))
                   >> ASRC_PHASE_BITS);
}

static inline int16_t asrc_interpolate(int16_t xm1, int16_t x0,
                                       int16_t x1, int16_t x2,
                                       int32_t fraction)
{
  if (fraction == 0) {
    return x0;
  }

  int32_t a1;
  int32_t a2;
  int32_t a3;

  /* Six times the Lagrange coefficients for nodes -1, 0, 1, 2.
   * Keeping the factor six until the end makes these coefficients exact.
   * |a1|, |a2| < 2^19, |a3| < 2^18; even independent worst-case bounds
   * keep Horner intermediates below 2^21 and products below 2^51.
   */
#if defined(__ARM_FEATURE_DSP) && (__ARM_FEATURE_DSP == 1)
  uint32_t left = asrc_pack(xm1, x0);
  uint32_t right = asrc_pack(x1, x2);

  a1 = (int32_t)__SMLAD(left, asrc_pack(-2, -3),
                        __SMLAD(right, asrc_pack(6, -1), 0U));
  a2 = (int32_t)__SMLAD(left, asrc_pack(3, -6), (uint32_t)(3 * (int32_t)x1));
  a3 = (int32_t)__SMLAD(left, asrc_pack(-1, 3),
                        __SMLAD(right, asrc_pack(-3, 1), 0U));
#else
  a1 = -2 * (int32_t)xm1 - 3 * (int32_t)x0 + 6 * (int32_t)x1 - (int32_t)x2;
  a2 = 3 * (int32_t)xm1 - 6 * (int32_t)x0 + 3 * (int32_t)x1;
  a3 = -(int32_t)xm1 + 3 * (int32_t)x0 - 3 * (int32_t)x1 + (int32_t)x2;
#endif

  int32_t value = asrc_mul_q30(a3, fraction) + a2;
  value = asrc_mul_q30(value, fraction) + a1;
  value = asrc_mul_q30(value, fraction) + 6 * (int32_t)x0;
  /* Round the final division symmetrically; constant division is optimized. */
  value = (value + ((value < 0) ? -3 : 3)) / 6;

#if defined(__ARM_FEATURE_DSP) && (__ARM_FEATURE_DSP == 1)
  return (int16_t)__SSAT(value, 16U);
#else
  if (value > INT16_MAX) {
    value = INT16_MAX;
  } else if (value < INT16_MIN) {
    value = INT16_MIN;
  }
  return (int16_t)value;
#endif
}

bool asrc_init(asrc_state_t *state, unsigned int channels)
{
  if (!state || channels == 0 || channels > AUDIO_MAX_CHANNELS) {
    return false;
  }

  if (state->initialized) {
    return true;
  }

  state->channels = channels;
  state->history_valid = false;
  state->initialized = true;

  return true;
}

bool asrc_deinit(asrc_state_t *state)
{
  if (!state) {
    return false;
  }

  *state = (asrc_state_t){ 0 };
  return true;
}

bool asrc_reset(asrc_state_t *state)
{
  if (!state || !state->initialized) {
    return false;
  }

  state->phase_q30 = 0;
  state->history_valid = false;

  return true;
}

bool asrc_resample(asrc_state_t *state, int16_t **buf, unsigned int *spc, uint32_t step_q30)
{
  if (!state || !state->initialized || buf == NULL || *buf == NULL || spc == NULL
      || *spc == 0U || *spc > AUDIO_MAX_BUFFER_SIZE_SPC || step_q30 == 0U) {
    return false;
  }

  const unsigned int channels = state->channels;

  if (channels == 0U || channels > AUDIO_MAX_CHANNELS) {
    return false;
  }

  const unsigned int input_spc = *spc;
  const int16_t *input = *buf;
  const uint64_t end_q30 = (uint64_t)input_spc << ASRC_PHASE_BITS;
  uint64_t position_q30 = state->phase_q30;
  /* Preflight before allocation or changes, including arbitrarily small steps.
   * The only variable-width division is once per block, outside the hot loop.
   */
  uint64_t output_spc = (position_q30 < end_q30)
                        ? 1U + (end_q30 - 1U - position_q30) / step_q30 : 0U;
  if (output_spc > AUDIO_MAX_BUFFER_SIZE_SPC) {
    return false;
  }

  int16_t *output = audiobuf_alloc();
  if (output == NULL) {
    return false;
  }

  if (!state->history_valid) {
    for (unsigned int h = 0; h < ASRC_HISTORY_FRAMES; h++) {
      for (unsigned int ch = 0; ch < channels; ch++) {
        state->history[h][ch] = input[ch];
      }
    }

    state->history_valid = true;
  }

  for (unsigned int out = 0; out < (unsigned int)output_spc; out++) {
    unsigned int index = (unsigned int)(position_q30 >> ASRC_PHASE_BITS);
    int32_t fraction = (int32_t)(position_q30 & ASRC_PHASE_MASK);
    const int16_t *xm1;
    const int16_t *x0;
    const int16_t *x1;
    const int16_t *x2 = input + index * channels;

    /* Evaluate at position - 2: the entire stencil is already available.
     * Only the first three input positions need the previous block's history.
     */
    if (index < ASRC_HISTORY_FRAMES) {
      xm1 = state->history[index];
      x0 = (index < 2U) ? state->history[index + 1U] : input;
      x1 = (index < 1U) ? state->history[index + 2U] : input + (index - 1U) * channels;
    } else {
      xm1 = x2 - 3U * channels;
      x0 = x2 - 2U * channels;
      x1 = x2 - channels;
    }

    for (unsigned int ch = 0; ch < channels; ch++) {
      output[out * channels + ch] = asrc_interpolate(xm1[ch], x0[ch], x1[ch], x2[ch],
                                                     fraction);
    }
    position_q30 += step_q30;
  }

  /* After output, the residual is smaller than the 32-bit step. Without output,
   * it is smaller than the previous 32-bit residual, even after a step change.
   * Local 64-bit positions prevent overflow on long blocks; persistent state
   * never accumulates a long-run total sample counter.
   */
  state->phase_q30 = (uint32_t)(position_q30 - end_q30);
  for (unsigned int h = 0; h < ASRC_HISTORY_FRAMES; h++) {
    for (unsigned int ch = 0; ch < channels; ch++) {
      unsigned int frame = h + input_spc;
      state->history[h][ch] = (frame < ASRC_HISTORY_FRAMES)
                              ? state->history[frame][ch]
                              : input[(frame - ASRC_HISTORY_FRAMES) * channels + ch];
    }
  }

  /* Commit only after the input has been returned successfully. */
  if (!audiobuf_release(*buf)) {
    (void)audiobuf_release(output);
    return false;
  }

  *buf = output;
  *spc = (unsigned int)output_spc;

  return true;
}
