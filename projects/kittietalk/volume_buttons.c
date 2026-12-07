/***************************************************************************//**
 * @file volume_buttons.c
 * @brief Optional volume button frontend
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

#include "volume_buttons.h"

#include "btn.h"
#include "channel_buttons.h"
#include "pushtotalk.h"
#include "system.h"
#include "volume_control.h"

#include <stdio.h>

#include "pin_config.h"

#define VOLUME_STEP_FINE_REPEAT_LIMIT      3U
#define VOLUME_STEP_MEDIUM_REPEAT_LIMIT    7U
#define VOLUME_STEP_COARSE_REPEAT_LIMIT    12U
#define VOLUME_STEP_FINE_cB                10
#define VOLUME_STEP_MEDIUM_cB              20
#define VOLUME_STEP_COARSE_cB              30
#define VOLUME_STEP_FAST_cB                50

static atomic_bool volume_locked = ATOMIC_VAR_INIT(false);
static atomic_bool channel_up_armed = ATOMIC_VAR_INIT(false);
static atomic_bool channel_down_armed = ATOMIC_VAR_INIT(false);

static void volume_up_cb(void *ctx, uint32_t when, btn_event_t event);
static void volume_down_cb(void *ctx, uint32_t when, btn_event_t event);

static BTN_DECLARE_REPEAT(btn_volume_up, VOLUME_UP_PORT, VOLUME_UP_PIN, 2,
                          BTN_FLAGS_PULL_TO_IDLE | BTN_FLAGS_ACTIVE_LOW
                          | BTN_FLAGS_FORCE_EXTI | BTN_FLAGS_WAKEUP_EM2,
                          50U, 250U, 250U, 0U, 0U, volume_up_cb, NULL);
static BTN_DECLARE_REPEAT(btn_volume_down, VOLUME_DOWN_PORT, VOLUME_DOWN_PIN,
                          5, BTN_FLAGS_PULL_TO_IDLE | BTN_FLAGS_ACTIVE_LOW
                          | BTN_FLAGS_FORCE_EXTI | BTN_FLAGS_WAKEUP_EM2,
                          50U, 250U, 250U, 0U, 0U, volume_down_cb, NULL);

extern const btn_config_t btn_ptt;

static bool volume_buttons_initialized = false;

/***************************************************************************//**
 * @brief Convert a repeat count into a relative volume step in cB.
 ******************************************************************************/
static int16_t volume_step_cb(uint16_t repeat)
{
  if (repeat < VOLUME_STEP_FINE_REPEAT_LIMIT) {
    return VOLUME_STEP_FINE_cB;   /* 0.5 dB: precise initial adjustment */
  }

  if (repeat < VOLUME_STEP_MEDIUM_REPEAT_LIMIT) {
    return VOLUME_STEP_MEDIUM_cB;  /* 1 dB */
  }

  if (repeat < VOLUME_STEP_COARSE_REPEAT_LIMIT) {
    return VOLUME_STEP_COARSE_cB;  /* 2 dB */
  }

  return VOLUME_STEP_FAST_cB;      /* 5 dB: rapid traversal */
}

/***************************************************************************//**
 * @brief Handle one volume-up repeat event.
 *
 * Press notifications are ignored. Only repeat counts and the repeat-mode
 * release catch-up count produce a queued adjustment.
 ******************************************************************************/
static void volume_up_cb(void *ctx, uint32_t when, btn_event_t event)
{
  (void)ctx;
  (void)when;

  if (event == BTN_EVENT_PRESS) {
    __atomic_store(&channel_up_armed, false, memory_order_release);
  }

  if (!btn_get_pressed(&btn_volume_down)) {
    bool ptt_pressed = btn_get_pressed(&btn_ptt);

    if (event == BTN_EVENT_PRESS) {
      /*
       * Arm the gesture before deciding whether it is a channel change.
       * PTT may still be inside its debounce interval when both buttons are
       * pressed together, so classify the gesture at the first repeat.
       */
      __atomic_store(&volume_locked, ptt_pressed, memory_order_release);
      __atomic_store(&channel_up_armed, true, memory_order_release);
    } else if (event == 1U
               && __atomic_exchange(&channel_up_armed, false,
                                    memory_order_acq_rel)
               && ptt_pressed) {
      __atomic_store(&volume_locked, true, memory_order_release);
      channel_buttons_up_cb(ctx, when, event);
    } else if (!ptt_pressed
               && !__atomic_load(&volume_locked, memory_order_acquire)) {
      (void)volume_control_adjust_relative(volume_step_cb(event));
    }
  }
}

/***************************************************************************//**
 * @brief Handle one volume-down repeat event.
 *
 * Press notifications are ignored. Only repeat counts and the repeat-mode
 * release catch-up count produce a queued adjustment.
 ******************************************************************************/
static void volume_down_cb(void *ctx, uint32_t when, btn_event_t event)
{
  (void)ctx;
  (void)when;

  if (event == BTN_EVENT_PRESS) {
    __atomic_store(&channel_down_armed, false, memory_order_release);
  }

  if (!btn_get_pressed(&btn_volume_up)) {
    bool ptt_pressed = btn_get_pressed(&btn_ptt);

    if (event == BTN_EVENT_PRESS) {
      /*
       * See volume_up_cb(): defer classification until PTT has had time to
       * complete its own debounce interval.
       */
      __atomic_store(&volume_locked, ptt_pressed, memory_order_release);
      __atomic_store(&channel_down_armed, true, memory_order_release);
    } else if (event == 1U
               && __atomic_exchange(&channel_down_armed, false,
                                    memory_order_acq_rel)
               && ptt_pressed) {
      __atomic_store(&volume_locked, true, memory_order_release);
      channel_buttons_down_cb(ctx, when, event);
    } else if (!ptt_pressed
               && !__atomic_load(&volume_locked, memory_order_acquire)) {
      (void)volume_control_adjust_relative((int16_t)-volume_step_cb(event));
    }
  }
}

bool volume_buttons_init(void)
{
  if (volume_buttons_initialized) {
    return true;
  }

  if (!volume_control_init()) {
    printf("%s: Failed to initialize volume control core.\n", __func__);

    return false;
  }

  __atomic_store(&volume_locked, false, memory_order_release);
  __atomic_store(&channel_up_armed, false, memory_order_release);
  __atomic_store(&channel_down_armed, false, memory_order_release);

  if (!btn_init_button(&btn_volume_up)) {
    printf("%s: Failed to initialize volume up button.\n", __func__);

    goto deinit_volume_control;
  }

  if (!btn_init_button(&btn_volume_down)) {
    printf("%s: Failed to initialize volume down button.\n", __func__);

    goto free_volume_up;
  }

  volume_buttons_initialized = true;

  return true;

  free_volume_up:
  btn_deinit_button(&btn_volume_up);

  deinit_volume_control:
  (void)volume_control_deinit();

  return false;
}

bool volume_buttons_deinit(void)
{
  bool ret;

  if (!volume_buttons_initialized) {
    return true;
  }

  btn_deinit_button(&btn_volume_up);
  btn_deinit_button(&btn_volume_down);

  __atomic_store(&volume_locked, false, memory_order_release);
  __atomic_store(&channel_up_armed, false, memory_order_release);
  __atomic_store(&channel_down_armed, false, memory_order_release);

  ret = volume_control_deinit();

  volume_buttons_initialized = false;

  return ret;
}
