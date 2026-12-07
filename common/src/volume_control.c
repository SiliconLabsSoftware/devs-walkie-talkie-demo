/***************************************************************************//**
 * @file volume_control.c
 * @brief Volume control implementation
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

#include "volume_control.h"

#include "i2scodec.h"
#include "system.h"

#include <stdio.h>

/***************************************************************************//**
 * @addtogroup volume_control Volume control interface
 *
 * Implementation notes:
 * - `packed_volume` stores the queued target volume.
 * - `current_volume` stores the last successfully applied codec volume.
 * - `volume_control_adjust_relative()` is IRQ-safe and only updates queued
 *   state through atomics and IRQ-safe codec helpers.
 * - `volume_control_check_adjustment()` performs the hardware apply step from
 *   normal thread mode and does not busy-retry failed writes on its own.
 * @{
 ******************************************************************************/

#define VOLUME_LEFT_SHIFT                  16U
#define VOLUME_RIGHT_MASK                  UINT16_MAX

// Top 16 bits are for left channel, bottom 16 bits are for right channel.
static _Atomic(uint32_t) packed_volume;
static _Atomic(uint32_t) current_volume;
static atomic_bool sync_pending;
static int16_t volume_min;
static int16_t volume_max;

static bool volume_control_initialized = false;

/***************************************************************************//**
 * @brief Pack left and right channel volumes into one atomic word.
 ******************************************************************************/
static uint32_t volume_pack(int16_t left_volume_cB, int16_t right_volume_cB)
{
  return ((uint32_t)(uint16_t)left_volume_cB << VOLUME_LEFT_SHIFT)
         | (uint32_t)(uint16_t)right_volume_cB;
}

/***************************************************************************//**
 * @brief Unpack one atomic shadow word into left and right channel volumes.
 ******************************************************************************/
static void volume_unpack(uint32_t packed,
                          int16_t *left_volume_cB,
                          int16_t *right_volume_cB)
{
  *left_volume_cB = (int16_t)(packed >> VOLUME_LEFT_SHIFT);
  *right_volume_cB = (int16_t)(packed & VOLUME_RIGHT_MASK);
}

bool volume_control_get_volume_range(int16_t *min_volume_cB,
                                     int16_t *max_volume_cB)
{
  if (!volume_control_initialized) {
    printf("%s: Called when not initialized.\n", __func__);

    return false;
  }

  if (!min_volume_cB || !max_volume_cB) {
    printf("%s: Called with invalid parameters.\n", __func__);

    return false;
  }

  *min_volume_cB = volume_min;
  *max_volume_cB = volume_max;

  return true;
}

bool volume_control_set_volume(int16_t left_volume_cB, int16_t right_volume_cB)
{
  if (!volume_control_initialized) {
    printf("%s: Called when not initialized.\n", __func__);

    return false;
  }

  if (left_volume_cB < volume_min
      || left_volume_cB > volume_max
      || right_volume_cB < volume_min
      || right_volume_cB > volume_max) {
    printf("%s: Called with invalid volume.\n", __func__);

    return false;
  }

  if (!i2scodec_quantize_master_volume(&left_volume_cB, &right_volume_cB)) {
    printf("%s: Failed to quantize master volume.\n", __func__);

    return false;
  }

  __atomic_store(&packed_volume,
                 volume_pack(left_volume_cB, right_volume_cB),
                 memory_order_release);
  __atomic_store(&sync_pending, true, memory_order_release);

  return true;
}

bool volume_control_adjust_relative(int16_t amount_cB)
{
  if (!volume_control_initialized) {
    printf("%s: Called when not initialized.\n", __func__);

    return false;
  }

  for (;; ) {
    uint32_t volume = __atomic_load(&packed_volume, memory_order_acquire);
    uint32_t new_volume;
    int16_t left_volume_cB;
    int16_t right_volume_cB;

    volume_unpack(volume, &left_volume_cB, &right_volume_cB);

    if (!i2scodec_step_master_volume(amount_cB, &left_volume_cB, &right_volume_cB)) {
      printf("%s: Failed to step master volume.\n", __func__);

      return false;
    }

    new_volume = volume_pack(left_volume_cB, right_volume_cB);

    if (new_volume == volume) {
      if (volume != __atomic_load(&current_volume, memory_order_acquire)) {
        __atomic_store(&sync_pending, true, memory_order_release);
      }

      return true;
    }

    if (__atomic_compare_exchange(&packed_volume, &volume, new_volume, false,
                                  memory_order_acq_rel, memory_order_acquire)) {
      __atomic_store(&sync_pending, true, memory_order_release);

      return true;
    }
  }
}

bool volume_control_get_volume(int16_t *left_volume_cB, int16_t *right_volume_cB)
{
  if (!volume_control_initialized) {
    printf("%s: Called when not initialized.\n", __func__);

    return false;
  }

  if (!left_volume_cB || !right_volume_cB) {
    printf("%s: Called with invalid parameters.\n", __func__);

    return false;
  }

  volume_unpack(__atomic_load(&current_volume, memory_order_acquire),
                left_volume_cB,
                right_volume_cB);

  return true;
}

void volume_control_check_adjustment(void)
{
  uint32_t volume;

  if (!__atomic_exchange(&sync_pending, false, memory_order_acq_rel)) {
    return;
  }

  if (!volume_control_initialized) {
    printf("%s: Called when not initialized.\n", __func__);

    return;
  }

  volume = __atomic_load(&packed_volume, memory_order_acquire);

  if (volume != __atomic_load(&current_volume, memory_order_acquire)) {
    int16_t left_volume_cB;
    int16_t right_volume_cB;

    volume_unpack(volume, &left_volume_cB, &right_volume_cB);

    if (!i2scodec_apply_master_volume(left_volume_cB, right_volume_cB)) {
      printf("%s: Failed to apply master volume.\n", __func__);

      return;
    }

    __atomic_store(&current_volume, volume, memory_order_release);
  }
}

bool volume_control_init(void)
{
  int16_t left_volume;
  int16_t right_volume;
  uint32_t volume;

  if (volume_control_initialized) {
    return true;
  }

  if (!i2scodec_get_master_volume_range(&volume_min, &volume_max)) {
    printf("%s: Failed to get master volume range.\n", __func__);

    return false;
  }

  if (!i2scodec_get_master_volume(&left_volume, &right_volume)) {
    printf("%s: Failed to get master volume.\n", __func__);

    return false;
  }

  if (!i2scodec_quantize_master_volume(&left_volume, &right_volume)) {
    printf("%s: Failed to quantize master volume.\n", __func__);

    return false;
  }

  volume = volume_pack(left_volume, right_volume);
  __atomic_store(&current_volume, volume, memory_order_release);
  __atomic_store(&packed_volume, volume, memory_order_release);
  __atomic_store(&sync_pending, false, memory_order_release);
  volume_control_initialized = true;

  return true;
}

bool volume_control_deinit(void)
{
  if (!volume_control_initialized) {
    return true;
  }

  __atomic_store(&sync_pending, false, memory_order_release);
  volume_control_initialized = false;

  return true;
}

/** @} (end addtogroup volume_control) */
