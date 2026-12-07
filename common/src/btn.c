/***************************************************************************//**
 * @file btn.c
 * @brief Button interface implementation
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

#include "board_config.h"

#if BOARD_HAVE_BTN

#include "btn.h"
#include "system.h"

#include <sl_clock_manager.h>
#include <sl_gpio.h>
#include <sl_hal_gpio.h>
#include <sl_hal_prs.h>
#include <sl_sleeptimer.h>

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <inttypes.h>

/***************************************************************************//**
 * @addtogroup btn Button interface
 *
 * Implementation notes:
 * - Public callbacks are dispatched directly from GPIO interrupt handlers and
 *   sleeptimer callbacks.
 * - The public ISR-safety contract therefore applies to every callback path in
 *   this file.
 * - EXTI ownership checks are best-effort because the current SDK does not
 *   expose a centralized EXTI allocator or lock.
 * @{
 ******************************************************************************/

#define BTN_EXTI_PER_GROUP                     4
#define BTN_EXTI_PER_REG                       8
#define BTN_BITS_PER_EXTI                      4

#if defined(_GPIO_IEN_EXTIEN15_SHIFT)
#define BTN_CONFIG_EXTI_MAX_NO                 15
#elif defined(_GPIO_IEN_EXTIEN14_SHIFT)
#define BTN_CONFIG_EXTI_MAX_NO                 14
#elif defined(_GPIO_IEN_EXTIEN13_SHIFT)
#define BTN_CONFIG_EXTI_MAX_NO                 13
#elif defined(_GPIO_IEN_EXTIEN12_SHIFT)
#define BTN_CONFIG_EXTI_MAX_NO                 12
#elif defined(_GPIO_IEN_EXTIEN11_SHIFT)
#define BTN_CONFIG_EXTI_MAX_NO                 11
#elif defined(_GPIO_IEN_EXTIEN10_SHIFT)
#define BTN_CONFIG_EXTI_MAX_NO                 10
#elif defined(_GPIO_IEN_EXTIEN9_SHIFT)
#define BTN_CONFIG_EXTI_MAX_NO                 9
#elif defined(_GPIO_IEN_EXTIEN8_SHIFT)
#define BTN_CONFIG_EXTI_MAX_NO                 8
#elif defined(_GPIO_IEN_EXTIEN7_SHIFT)
#define BTN_CONFIG_EXTI_MAX_NO                 7
#elif defined(_GPIO_IEN_EXTIEN6_SHIFT)
#define BTN_CONFIG_EXTI_MAX_NO                 6
#elif defined(_GPIO_IEN_EXTIEN5_SHIFT)
#define BTN_CONFIG_EXTI_MAX_NO                 5
#elif defined(_GPIO_IEN_EXTIEN4_SHIFT)
#define BTN_CONFIG_EXTI_MAX_NO                 4
#elif defined(_GPIO_IEN_EXTIEN3_SHIFT)
#define BTN_CONFIG_EXTI_MAX_NO                 3
#elif defined(_GPIO_IEN_EXTIEN2_SHIFT)
#define BTN_CONFIG_EXTI_MAX_NO                 2
#elif defined(_GPIO_IEN_EXTIEN1_SHIFT)
#define BTN_CONFIG_EXTI_MAX_NO                 1
#elif defined(_GPIO_IEN_EXTIEN0_SHIFT)
#define BTN_CONFIG_EXTI_MAX_NO                 0
#else
#error "Unsupported EXTI count"
#endif

#if !defined(SL_GPIO_PORT_INTERRUPT)
#define SL_GPIO_PORT_INTERRUPT                 0xFF
#endif

#define BTN_HAS_FLAG(btn, flag)               (((btn)->flags & (flag)) != 0U)

static bool __btn_initialized = false;

static btn_state_t *__btn_buttons = NULL;

static const sl_gpio_t btn_managed_interrupt = {
  .port = SL_GPIO_PORT_INTERRUPT,
};

/***************************************************************************//**
 * @brief Compare sleeptimer ticks using wrap-safe arithmetic.
 ******************************************************************************/
__STATIC_INLINE uint32_t btn_time_before_eq(uint32_t a, uint32_t b)
{
  return (int32_t)(b - a) >= 0;
}

/***************************************************************************//**
 * @brief Compare sleeptimer ticks using wrap-safe strict-after arithmetic.
 ******************************************************************************/
__STATIC_INLINE uint32_t btn_time_after(uint32_t a, uint32_t b)
{
  return (int32_t)(a - b) > 0;
}

/***************************************************************************//**
 * @brief Emit the hold event and latch that it has been delivered.
 ******************************************************************************/
static void btn_check_hold_detection(btn_state_t *state)
{
  if (state->hold_event_fired) {
    return;
  }

  state->hold_event_fired = true;

  const btn_config_t *btn = state->btn;

  btn->event_cb(btn->context, state->deadline, BTN_EVENT_HOLD);
}

static void btn_handle_deadline(btn_state_t *state);
static void btn_handle_debounce(btn_state_t *state);
static void btn_handle_gpio_edge(btn_state_t *state);

/***************************************************************************//**
 * @brief Coalesce pending ISR and timer work for one button instance.
 *
 * The first submitter becomes the active worker and drains every pending bit
 * until no more work arrives.
 ******************************************************************************/
static void btn_submit_pending(btn_state_t *state, uint32_t mask)
{
  bool pending_serviced;

  __atomic_fetch_or(&state->pending_mask, mask, memory_order_acq_rel);

  pending_serviced = false;
  if (!__atomic_compare_exchange(&state->pending_serviced, &pending_serviced, true, false, memory_order_acq_rel, memory_order_acquire)) {
    return;
  }

  for (;; ) {
    uint32_t pending = __atomic_exchange(&state->pending_mask, 0U, memory_order_acq_rel);

    if (pending & BTN_PENDING_GPIO_EDGE) {
      btn_handle_gpio_edge(state);
    }

    if (pending & BTN_PENDING_DEBOUNCE) {
      btn_handle_debounce(state);
    }

    if (pending & BTN_PENDING_DEADLINE) {
      btn_handle_deadline(state);
    }

    __atomic_store(&state->pending_serviced, false, memory_order_release);

    if (!__atomic_load(&state->pending_mask, memory_order_acquire)) {
      break;
    }

    pending_serviced = false;
    if (!__atomic_compare_exchange(&state->pending_serviced, &pending_serviced, true, false, memory_order_acq_rel, memory_order_acquire)) {
      break;
    }
  }
}

/***************************************************************************//**
 * @brief Handle repeat, hold, and multiclick deadlines.
 *
 * This callback runs in sleeptimer callback context and may invoke the public
 * `btn_event_callback_t` directly.
 ******************************************************************************/
static void btn_deadline_callback(sl_sleeptimer_timer_handle_t *handle, void *context)
{
  (void)handle;
  btn_state_t *state = (btn_state_t *)context;

  __atomic_add_fetch(&state->callbacks_in_flight, 1U, memory_order_relaxed);

  btn_submit_pending(state, BTN_PENDING_DEADLINE);

  __atomic_sub_fetch(&state->callbacks_in_flight, 1U, memory_order_release);
}

/***************************************************************************//**
 * @brief Consume one pending deadline event for a button instance.
 *
 * This worker runs after `btn_deadline_callback()` queues the deadline bit and
 * may invoke the public `btn_event_callback_t` directly.
 ******************************************************************************/
static void btn_handle_deadline(btn_state_t *state)
{
  if (!state || btn_time_after(state->deadline, sl_sleeptimer_get_tick_count())) {
    return;
  }

  const btn_config_t *btn = state->btn;
  btn_phase_t phase = __atomic_load(&state->phase, memory_order_acquire);

  if ((phase != BTN_PHASE_PRESSED) && (btn->mode != BTN_MODE_MULTICLICK || phase != BTN_PHASE_MULTICLICK_WAIT)) {
    return;
  }

  switch (btn->mode) {
    case BTN_MODE_REPEAT:
    {
      // hold_limit_ms is not supported for repeat mode

      if (state->runtime.repeat.repeat_count < BTN_EVENT_LIMIT) {
        state->runtime.repeat.repeat_count++;
      }

      btn->event_cb(btn->context, state->deadline, state->runtime.repeat.repeat_count);

      if (state->runtime.repeat.repeat_count > btn->mode_config.repeat.accel_start && state->runtime.repeat.current_interval > state->runtime.repeat.min_interval) {
        uint32_t reduction = (uint32_t)((((uint64_t)state->runtime.repeat.current_interval * btn->mode_config.repeat.accel_factor) + UINT8_MAX) >> BITS_PER_BYTE);

        if ((state->runtime.repeat.current_interval - state->runtime.repeat.min_interval) >= reduction) {
          state->runtime.repeat.current_interval -= reduction;
        } else {
          state->runtime.repeat.current_interval = state->runtime.repeat.min_interval;
        }
      }

      state->deadline += state->runtime.repeat.current_interval;
      sl_sleeptimer_start_timer_absolute(&state->deadline_timer, state->deadline, btn_deadline_callback, state, 0, 0);

      break;
    }

    case BTN_MODE_SIMPLE:
    case BTN_MODE_LONGPRESS:
    {
      if (state->hold_limit) {
        btn_check_hold_detection(state);
      }

      break;
    }

    case BTN_MODE_MULTICLICK:
    {
      // BTN_MODE_MULTICLICK uses the deadline timer for two purposes:
      // 1) detecting that no new click happens in the specified timeout after
      //    the last release, in which case the phase is
      //    BTN_PHASE_MULTICLICK_WAIT
      // 2) detecting that the button has remained pressed long enough for
      //    hold detection, in which case the phase is BTN_PHASE_PRESSED
      // A raw follow-up press that is still debouncing temporarily moves into
      // BTN_PHASE_MULTICLICK_PRESS_DEBOUNCE and suppresses timeout handling
      // until the debounce state resolves it back to WAIT or PRESSED.
      if (phase == BTN_PHASE_MULTICLICK_WAIT) {
        btn->event_cb(btn->context, state->runtime.multiclick.last_release_at, state->runtime.multiclick.click_count);

        __atomic_store(&state->phase, BTN_PHASE_IDLE, memory_order_release);
      } else if (phase == BTN_PHASE_PRESSED && state->hold_limit) {
        btn_check_hold_detection(state);
      }

      break;
    }
  }
}

/***************************************************************************//**
 * @brief Start hold detection for the current press if enabled.
 ******************************************************************************/
static void btn_start_hold_detection(uint32_t now, btn_state_t *state)
{
  // For hold detection (hold_limit_ms is set), start the deadline timer
  if (state->hold_limit) {
    state->hold_event_fired = false;
    state->deadline = now + state->hold_limit;
    sl_sleeptimer_start_timer_absolute(&state->deadline_timer, state->deadline, btn_deadline_callback, state, 0, 0);
  }
}

/***************************************************************************//**
 * @brief Stop hold detection and emit a due hold event if necessary.
 ******************************************************************************/
static void btn_stop_hold_detection(uint32_t now, btn_state_t *state)
{
  const btn_config_t *btn = state->btn;

  if (state->hold_limit) {
    // Temporarily suppress the shared deadline callback while tearing down the
    // hold timer. The caller will publish the next steady-state phase.
    __atomic_store(&state->phase, BTN_PHASE_STOP_DEADLINE, memory_order_release);
    sl_sleeptimer_stop_timer(&state->deadline_timer);

    // If the timer would have fired, emit a hold event
    if (!state->hold_event_fired && btn_time_before_eq(state->deadline, now)) {
      state->hold_event_fired = true;
      btn->event_cb(btn->context, state->deadline, BTN_EVENT_HOLD);
    }
  }
}

/***************************************************************************//**
 * @brief Transition a button into the pressed-side state machine.
 *
 * Emits the press event when required and arms the mode-specific timers and
 * counters for repeat, hold, or multiclick handling.
 ******************************************************************************/
static void btn_handle_pressed_state(uint32_t now, btn_state_t *state)
{
  const btn_config_t *btn = state->btn;

  // For non-multiclick buttons, the transition to pressed state shall emit a pressed event
  // For multiclick buttons, only emit a pressed event for the first click (when the phase is still BTN_PHASE_IDLE)
  btn_phase_t phase = __atomic_load(&state->phase, memory_order_acquire);
  if (btn->mode != BTN_MODE_MULTICLICK || phase == BTN_PHASE_IDLE) {
    __atomic_store(&state->phase, BTN_PHASE_PRESSED, memory_order_release);
    btn->event_cb(btn->context, now, BTN_EVENT_PRESS);
  }

  switch (btn->mode) {
    case BTN_MODE_REPEAT:
    {
      // hold_limit_ms is not supported for repeat mode
      // For repeat mode, reset the repeat count and current interval
      uint32_t interval = state->runtime.repeat.init_interval;

      state->runtime.repeat.repeat_count = 0U;
      state->runtime.repeat.current_interval = interval;

      // And start the deadline timer
      state->deadline = now + interval;
      sl_sleeptimer_start_timer_absolute(&state->deadline_timer, state->deadline, btn_deadline_callback, state, 0, 0);

      break;
    }

    case BTN_MODE_MULTICLICK:
    {
      // Check if the ORIGINAL phase was IDLE (it has since been replaced by
      // PRESSED), or whether a raw follow-up press has already paused the
      // inter-click timeout and is now being accepted as part of the current
      // sequence.
      if (phase == BTN_PHASE_IDLE) {
        // For first multiclick press, set the click count to 1
        state->runtime.multiclick.click_count = 1U;
      } else if (phase == BTN_PHASE_MULTICLICK_PRESS_DEBOUNCE) {
        __atomic_store(&state->phase, BTN_PHASE_PRESSED, memory_order_release);

        if (state->runtime.multiclick.click_count < BTN_EVENT_LIMIT) {
          state->runtime.multiclick.click_count++;
        }
      } else {
        // For non-first multiclick press, cancel the deadline timer
        __atomic_store(&state->phase, BTN_PHASE_STOP_DEADLINE, memory_order_release);
        sl_sleeptimer_stop_timer(&state->deadline_timer);
        __atomic_store(&state->phase, BTN_PHASE_PRESSED, memory_order_release);

        if (btn_time_before_eq(state->deadline, now)) {
          // If the timer would have fired, terminate the sequence and start a new one
          btn->event_cb(btn->context, state->runtime.multiclick.last_release_at, state->runtime.multiclick.click_count);

          state->runtime.multiclick.click_count = 0U;
          state->runtime.multiclick.last_release_at = now;
          btn->event_cb(btn->context, now, BTN_EVENT_PRESS);
        }

        if (state->runtime.multiclick.click_count < BTN_EVENT_LIMIT) {
          // Otherwise increase the click count unless it is already saturated
          state->runtime.multiclick.click_count++;
        }
      }
    }

    // fallthrough

    case BTN_MODE_SIMPLE:
    case BTN_MODE_LONGPRESS:
    {
      btn_start_hold_detection(now, state);

      break;
    }
  }
}

/***************************************************************************//**
 * @brief Transition a button out of the pressed-side state machine.
 *
 * Emits the mode-specific release, repeat catch-up, or multiclick-close event
 * and returns non-multiclick buttons to the idle phase.
 ******************************************************************************/
static void btn_handle_released_state(uint32_t now, btn_state_t *state)
{
  const btn_config_t *btn = state->btn;

  switch (btn->mode) {
    case BTN_MODE_SIMPLE:
    {
      btn_stop_hold_detection(now, state);

      btn->event_cb(btn->context, now, BTN_EVENT_RELEASE);

      break;
    }

    case BTN_MODE_REPEAT:
    {
      // hold_limit_ms is not supported for repeat mode
      uint32_t count = state->runtime.repeat.repeat_count;

      // Temporarily suppress the shared deadline callback while cancelling the
      // repeat timer. The state transitions back to IDLE once the release path
      // completes.
      __atomic_store(&state->phase, BTN_PHASE_STOP_DEADLINE, memory_order_release);
      sl_sleeptimer_stop_timer(&state->deadline_timer);

      // 1) The timer might have completed just before setting the phase to stop the deadline.
      //    In that case the timer has rearmed itself (deadline_active is true).
      //    The deadline time will be in the future, but the callback will bail out if it fires at all.
      // 2) The timer might have just started after setting the phase, but before it is stopped.
      //    In that case it bails out early and sets deadline_active to false.
      //    If the deadline time is <= now, the timer would have fired, need to emit one more repeat.
      // 3) The timer could have fired just before stopping it. This is the same as case 2.

      // If the timer would have fired or no repeats have been emitted yet, emit one more repeat event
      bool repeats_emitted = (count != 0U);
      if (!repeats_emitted || btn_time_before_eq(state->deadline, now)) {
        if (count < BTN_EVENT_LIMIT) {
          count++;
        }

        btn->event_cb(btn->context, (repeats_emitted) ? state->deadline : now, (uint16_t)count);
      }

      break;
    }

    case BTN_MODE_LONGPRESS:
    {
      btn_stop_hold_detection(now, state);

      uint32_t elapsed = now - state->pressed_at;
      uint32_t delta = state->delta;
      uint32_t counts = 1U;

      if (elapsed >= delta) {
        counts = 2 + ((elapsed - delta) / (2U * delta));

        if (counts > BTN_EVENT_LIMIT) {
          counts = BTN_EVENT_LIMIT;
        }
      }

      btn->event_cb(btn->context, now, (uint16_t)counts);

      break;
    }

    case BTN_MODE_MULTICLICK:
    {
      btn_stop_hold_detection(now, state);

      // For multiclick mode, set the last release time and start the deadline timer
      __atomic_store(&state->phase, BTN_PHASE_MULTICLICK_WAIT, memory_order_release);
      state->runtime.multiclick.last_release_at = now;
      state->deadline = now + state->delta;
      sl_sleeptimer_start_timer_absolute(&state->deadline_timer, state->deadline, btn_deadline_callback, state, 0, 0);

      break;
    }
  }

  if (btn->mode != BTN_MODE_MULTICLICK) {
    __atomic_store(&state->phase, BTN_PHASE_IDLE, memory_order_release);
  }
}

/***************************************************************************//**
 * @brief Propagate one debounced raw-level transition into button events.
 ******************************************************************************/
static void btn_handle_raw_pressed(uint32_t now, btn_state_t *state)
{
  bool raw_pressed, old_stable_pressed;

  raw_pressed = state->raw_pressed;
  old_stable_pressed = __atomic_exchange(&state->stable_pressed, raw_pressed, memory_order_acq_rel);
  if (raw_pressed != old_stable_pressed) {
    if (__atomic_load(&state->phase, memory_order_acquire) == BTN_PHASE_WAIT_RELEASE) {
      // Only releases count, presses are not expected to happen
      if (!raw_pressed) {
        // A button that started already pressed and was initialized with
        // BTN_FLAGS_IGNORE_INITIAL_PRESSED becomes idle for the first time
        // here, so it can now enter the normal IDLE state.
        __atomic_store(&state->phase, BTN_PHASE_IDLE, memory_order_release);
      }

      return;
    }

    if (raw_pressed) {
      state->pressed_at = now;
      btn_handle_pressed_state(now, state);
    } else {
      btn_handle_released_state(now, state);
    }
  }
}

/***************************************************************************//**
 * @brief Re-check a raw level after the debounce interval expires.
 *
 * This callback runs in sleeptimer callback context and may invoke the public
 * `btn_event_callback_t` once the raw level has remained stable long enough.
 ******************************************************************************/
static void btn_debounce_callback(sl_sleeptimer_timer_handle_t *handle, void *context)
{
  (void)handle;
  btn_state_t *state = (btn_state_t *)context;

  __atomic_add_fetch(&state->callbacks_in_flight, 1U, memory_order_relaxed);

  btn_submit_pending(state, BTN_PENDING_DEBOUNCE);

  __atomic_sub_fetch(&state->callbacks_in_flight, 1U, memory_order_release);
}

/***************************************************************************//**
 * @brief Consume one pending debounce timer event for a button instance.
 *
 * This worker runs after `btn_debounce_callback()` queues the debounce bit and
 * finalizes the raw-level transition once it remains stable long enough.
 ******************************************************************************/
static void btn_handle_debounce(btn_state_t *state)
{
  const btn_config_t *btn = state->btn;

  if (__atomic_load(&state->phase, memory_order_acquire) == BTN_PHASE_TERMINATING) {
    return;
  }

  // Clear the flags in case a transition just happened
  sl_hal_gpio_clear_interrupts(state->int_mask);
  bool raw_pressed = sl_hal_gpio_get_pin_input(&btn->gpio) != BTN_HAS_FLAG(btn, BTN_FLAGS_ACTIVE_LOW);
  uint32_t now = sl_sleeptimer_get_tick_count();

  // If the debounce deadline has been moved into the future in the meantime, bail out.
  if (btn_time_after(__atomic_load(&state->debounce_deadline, memory_order_acquire), now)) {
    return;
  }

  btn_phase_t phase = __atomic_load(&state->phase, memory_order_acquire);

  if (raw_pressed != state->raw_pressed) {
    state->raw_pressed = raw_pressed;

    if (phase == BTN_PHASE_MULTICLICK_PRESS_DEBOUNCE && !raw_pressed) {
      __atomic_store(&state->phase, BTN_PHASE_MULTICLICK_WAIT, memory_order_release);
      sl_sleeptimer_start_timer_absolute(&state->deadline_timer, state->deadline, btn_deadline_callback, state, 0, 0);
    }

    // Update the debounce expiration time
    uint32_t debounce_deadline = now + state->debounce;
    __atomic_store(&state->debounce_deadline, debounce_deadline, memory_order_release);

    sl_sleeptimer_start_timer_absolute(&state->debounce_timer, debounce_deadline,
                                       btn_debounce_callback, state, 0, 0);

    return;
  }

  if (phase == BTN_PHASE_MULTICLICK_PRESS_DEBOUNCE) {
    if (raw_pressed) {
      __atomic_store(&state->stable_pressed, true, memory_order_release);
      state->pressed_at = now;
      btn_handle_pressed_state(now, state);
    } else {
      __atomic_store(&state->phase, BTN_PHASE_MULTICLICK_WAIT, memory_order_release);
      sl_sleeptimer_start_timer_absolute(&state->deadline_timer, state->deadline, btn_deadline_callback, state, 0, 0);
    }

    return;
  }

  btn_handle_raw_pressed(now, state);
}

/***************************************************************************//**
 * @brief Handle the GPIO edge that starts or completes a debounced transition.
 *
 * This callback runs in interrupt context and may invoke the public
 * `btn_event_callback_t` directly when debounce is disabled.
 ******************************************************************************/
static void btn_handle_gpio_edge(btn_state_t *state)
{
  btn_phase_t phase = __atomic_load(&state->phase, memory_order_acquire);

  if (phase == BTN_PHASE_TERMINATING) {
    return;
  }

  const btn_config_t *btn = state->btn;

  // The flags are already cleared by the dispatcher, but it might have happened quite a while ago, so clear them again
  sl_hal_gpio_clear_interrupts(state->int_mask);
  bool raw_pressed = sl_hal_gpio_get_pin_input(&btn->gpio) != BTN_HAS_FLAG(btn, BTN_FLAGS_ACTIVE_LOW);
  uint32_t now = sl_sleeptimer_get_tick_count();

  if (raw_pressed == state->raw_pressed) {
    return;
  }

  state->raw_pressed = raw_pressed;

  uint32_t debounce = state->debounce;
  if (!debounce) {
    btn_handle_raw_pressed(now, state);
    return;
  }

  if (btn->mode == BTN_MODE_MULTICLICK) {
    if (phase == BTN_PHASE_MULTICLICK_WAIT && raw_pressed && btn_time_before_eq(now, state->deadline)) {
      __atomic_store(&state->phase, BTN_PHASE_STOP_DEADLINE, memory_order_release);
      sl_sleeptimer_stop_timer(&state->deadline_timer);
      __atomic_store(&state->phase, BTN_PHASE_MULTICLICK_PRESS_DEBOUNCE, memory_order_release);
    } else if (phase == BTN_PHASE_MULTICLICK_PRESS_DEBOUNCE && !raw_pressed) {
      __atomic_store(&state->phase, BTN_PHASE_MULTICLICK_WAIT, memory_order_release);
      sl_sleeptimer_start_timer_absolute(&state->deadline_timer, state->deadline, btn_deadline_callback, state, 0, 0);
    }
  }

  // Update the debounce expiration time
  uint32_t debounce_deadline = now + debounce;
  __atomic_store(&state->debounce_deadline, debounce_deadline, memory_order_release);

  sl_sleeptimer_restart_timer_absolute(&state->debounce_timer, debounce_deadline,
                                       btn_debounce_callback, state, 0, 0);
}

/***************************************************************************//**
 * @brief Queue a GPIO edge for deferred servicing.
 *
 * This interrupt callback only marks pending work; `btn_handle_gpio_edge()`
 * performs the actual edge processing.
 ******************************************************************************/
static void btn_gpio_callback(uint8_t int_no, void *context)
{
  (void)int_no;
  btn_state_t *state = (btn_state_t *)context;

  __atomic_add_fetch(&state->callbacks_in_flight, 1U, memory_order_relaxed);

  btn_submit_pending(state, BTN_PENDING_GPIO_EDGE);

  __atomic_sub_fetch(&state->callbacks_in_flight, 1U, memory_order_release);
}

/***************************************************************************//**
 * @brief Detect whether a PRS channel already consumes an EXTI line.
 ******************************************************************************/
static bool btn_prs_uses_exti(int exti_no)
{
  for (unsigned int i = 0; i < SL_HAL_PRS_ASYNC_CHAN_COUNT; i++) {
    if ((PRS->ASYNC_CH[i].CTRL & (_PRS_ASYNC_CH_CTRL_SOURCESEL_MASK | _PRS_ASYNC_CH_CTRL_SIGSEL_MASK))
        == (_PRS_ASYNC_CH_CTRL_SOURCESEL_GPIO << (unsigned int)_PRS_ASYNC_CH_CTRL_SOURCESEL_SHIFT
            | ((unsigned int)exti_no << (unsigned int)_PRS_ASYNC_CH_CTRL_SIGSEL_SHIFT))) {
      return true;
    }
  }

  return false;
}

/***************************************************************************//**
 * @brief Reserve the GPIO/EXTI resources required by one button.
 *
 * The ownership checks are intentionally conservative but still best-effort;
 * unrelated code can race these checks because the SDK offers no global EXTI
 * resource manager.
 ******************************************************************************/
static bool btn_reserve_pin_and_exti(const btn_config_t *btn, int32_t *exti)
{
  bool result = false;
  int exti_no;

  if (!btn || !exti) {
    return false;
  }

  exti_no = *exti;

  // The EXTI must be available
  // Due to how EXTI is managed, there are only signs of actual usage and the detection cannot be fool-proof
  // Also there is no way to protect against concurrent access, the issue shall be fixed in the SDK by adding a proper manager

  // Check the GPIO first - if it is not DISABLED, fail early
  if (!BTN_HAS_FLAG(btn, BTN_FLAGS_SHARED_PIN) && sl_hal_gpio_get_pin_mode(&btn->gpio) != SL_GPIO_MODE_DISABLED) {
    printf("%s: The chosen GPIO of the non-shared button %p is already in use\n", __func__, (const void *)btn);
    goto error;
  }

  if (exti_no > BTN_CONFIG_EXTI_AUTO_DETECT) {
    uint32_t exti_shift = ((unsigned int)exti_no & (BTN_EXTI_PER_REG - 1U)) * BTN_BITS_PER_EXTI;
    uint32_t exti_mask = 3U << exti_shift;
    uint32_t exitf_mask = 1U << (unsigned int)exti_no;

    const volatile uint32_t *exti_port_sel;
    const volatile uint32_t *exti_pin_sel;

    if (exti_no < BTN_EXTI_PER_REG) {
      exti_port_sel = &GPIO->EXTIPSELL;
      exti_pin_sel = &GPIO->EXTIPINSELL;
    } else {
      exti_port_sel = &GPIO->EXTIPSELH;
      exti_pin_sel = &GPIO->EXTIPINSELH;
    }

    // If the assigned port/pin is not zero (reset value), rise/fall detection is enabled or interrupt is enabled, assume the EXTI is in use
    // Other users might be PRS channels, the detection covers that as well
    if ((*exti_port_sel & exti_mask) || (*exti_pin_sel & exti_mask) || (GPIO->EXTIRISE & exitf_mask)
        || (GPIO->EXTIFALL & exitf_mask) || (GPIO->IEN & exitf_mask) || btn_prs_uses_exti(exti_no)) {
      if (BTN_HAS_FLAG(btn, BTN_FLAGS_FORCE_EXTI)) {
        printf("%s: The forced EXTI %d of the button %p is already in use\n", __func__, exti_no, (const void *)btn);
        goto error;
      }

      exti_no = BTN_CONFIG_EXTI_AUTO_DETECT;
    }
  }

  if (exti_no <= BTN_CONFIG_EXTI_AUTO_DETECT) {
    int base = (int)((unsigned int)btn->gpio.pin & ~(BTN_EXTI_PER_GROUP - 1U));

    for (int i = 0; i < BTN_EXTI_PER_GROUP; i++) {
      int32_t exti_candidate = base + i;

      uint32_t exti_shift = ((unsigned int)exti_candidate & (BTN_EXTI_PER_REG - 1U)) * BTN_BITS_PER_EXTI;
      uint32_t exti_mask = 3U << exti_shift;
      uint32_t exitf_mask = 1U << (unsigned int)exti_candidate;

      const volatile uint32_t *exti_port_sel;
      const volatile uint32_t *exti_pin_sel;

      if (exti_candidate < BTN_EXTI_PER_REG) {
        exti_port_sel = &GPIO->EXTIPSELL;
        exti_pin_sel = &GPIO->EXTIPINSELL;
      } else {
        exti_port_sel = &GPIO->EXTIPSELH;
        exti_pin_sel = &GPIO->EXTIPINSELH;
      }

      // If the assigned port/pin is zero (reset value), rise/fall detection and interrupt is not enabled, assume the EXTI is free
      if (!(*exti_port_sel & exti_mask) && !(*exti_pin_sel & exti_mask) && !(GPIO->EXTIRISE & exitf_mask)
          && !(GPIO->EXTIFALL & exitf_mask) && !(GPIO->IEN & exitf_mask) && !btn_prs_uses_exti(exti_candidate)) {
        exti_no = exti_candidate;

        break;
      }
    }
  }

  if (exti_no > BTN_CONFIG_EXTI_AUTO_DETECT) {
    // Mark the EXTI as in use by pointing to the port/pin and hoping for the best
    uint32_t exti_shift = ((unsigned int)exti_no & (BTN_EXTI_PER_REG - 1U)) * BTN_BITS_PER_EXTI;
    uint32_t pin_offset = (unsigned int)btn->gpio.pin & (BTN_BITS_PER_EXTI - 1U);
    uint32_t port_mask = (unsigned int)btn->gpio.port << exti_shift;
    uint32_t pin_mask = pin_offset << exti_shift;

    if (exti_no < BTN_EXTI_PER_REG) {
      GPIO->EXTIPSELL_SET = port_mask;
      GPIO->EXTIPINSELL_SET = pin_mask;
    } else {
      GPIO->EXTIPSELH_SET = port_mask;
      GPIO->EXTIPINSELH_SET = pin_mask;
    }

    if (!BTN_HAS_FLAG(btn, BTN_FLAGS_SHARED_PIN)) {
      sl_gpio_mode_t mode = BTN_HAS_FLAG(btn, BTN_FLAGS_PULL_TO_IDLE) ? SL_GPIO_MODE_INPUT_PULL_FILTER : SL_GPIO_MODE_INPUT;
      // Configure pull direction or enable filtering
      bool output_value = BTN_HAS_FLAG(btn, BTN_FLAGS_PULL_TO_IDLE) ? BTN_HAS_FLAG(btn, BTN_FLAGS_ACTIVE_LOW) : true;

      sl_hal_gpio_set_pin_mode(&btn->gpio, mode, output_value);
    }

    result = true;
  }

  error:
  if (exti_no < 0) {
    printf("%s: Failed to allocate an EXTI for the button %p\n", __func__, (const void *)btn);
  }

  // The number is not expected to be less than -1 and greater than BTN_CONFIG_EXTI_MAX_NO, so the cast is safe
  *exti = (int16_t)exti_no;

  return result;
}

/***************************************************************************//**
 * @brief Release the GPIO and EXTI resources owned by one button.
 ******************************************************************************/
static bool btn_release_pin_and_exti(const btn_config_t *btn, int32_t *exti)
{
  int exti_no;

  if (!btn || !exti) {
    return false;
  }

  exti_no = *exti;

  if (exti_no <= BTN_CONFIG_EXTI_AUTO_DETECT) {
    return true;
  }

  if (!BTN_HAS_FLAG(btn, BTN_FLAGS_SHARED_PIN)) {
    sl_hal_gpio_set_pin_mode(&btn->gpio, SL_GPIO_MODE_DISABLED, false);
  }

  uint32_t exti_mask = 3U << (((unsigned int)exti_no & (BTN_EXTI_PER_REG - 1U)) * BTN_BITS_PER_EXTI);
  uint32_t exitf_mask = 1U << (unsigned int)exti_no;

  if (exti_no < BTN_EXTI_PER_REG) {
    GPIO->EXTIPSELL_CLR = exti_mask;
    GPIO->EXTIPINSELL_CLR = exti_mask;
  } else {
    GPIO->EXTIPSELH_CLR = exti_mask;
    GPIO->EXTIPINSELH_CLR = exti_mask;
  }

  GPIO->EXTIRISE_CLR = exitf_mask;
  GPIO->EXTIFALL_CLR = exitf_mask;
  GPIO->IEN_CLR = exitf_mask;

  *exti = (int16_t)BTN_CONFIG_EXTI_AUTO_DETECT;

  return true;
}

/***************************************************************************//**
 * @brief Insert one initialized button into the global button list.
 ******************************************************************************/
static void btn_register_button(btn_state_t *state)
{
  btn_state_t *head;

  state->prev = NULL;

  head = __btn_buttons;
  state->next = head;

  if (head) {
    head->prev = state;
  }

  __btn_buttons = state;
}

/***************************************************************************//**
 * @brief Remove one button from the global button list.
 ******************************************************************************/
static void btn_unregister_button(btn_state_t *state)
{
  btn_state_t *prev;
  btn_state_t *next;

  prev = state->prev;
  next = state->next;

  if (prev) {
    prev->next = next;
  }

  if (next) {
    next->prev = prev;
  }

  if (state == __btn_buttons) {
    __btn_buttons = next;
  }
}

/***************************************************************************//**
 * @brief Initialize one button instance.
 *
 * The public contract lives in `btn.h`; this implementation validates the
 * configuration, reserves GPIO and wake resources, snapshots the initial
 * button level, and then enables interrupts.
 ******************************************************************************/
bool btn_init_button(const btn_config_t *btn)
{
  bool result = false;
  btn_state_t *state;
  int32_t exti_no;
  btn_phase_t phase;

  if (!btn_check_context()) {
    return false;
  }

  if (!__btn_initialized) {
    printf("%s: The button module is not initialized\n", __func__);
    return false;
  }

  if (!btn) {
    printf("%s: The button configuration is NULL\n", __func__);
    return false;
  }

  state = btn->state;
  if (!state || !btn->event_cb) {
    printf("%s: The configuration of the button %p is incomplete\n", __func__, (const void *)btn);
    return false;
  }

  phase = __atomic_load(&state->phase, memory_order_acquire);
  if (phase != BTN_PHASE_INVALID) {
    return phase != BTN_PHASE_TERMINATING;
  }

  if (btn->mode > BTN_MODE_MULTICLICK) {
    printf("%s: The mode of the button %p is invalid\n", __func__, (const void *)btn);
    goto error_cleanup;
  }

  if (btn->mode == BTN_MODE_REPEAT && (btn->hold_limit_ms || !btn->mode_config.repeat.min_interval_ms || btn->mode_config.repeat.init_interval_ms < btn->mode_config.repeat.min_interval_ms)) {
    printf("%s: The configuration of the button %p is incomplete\n", __func__, (const void *)btn);
    goto error_cleanup;
  }

  if (btn->mode == BTN_MODE_LONGPRESS && !btn->mode_config.longpress.delta_ms) {
    printf("%s: The configuration of the button %p is incomplete\n", __func__, (const void *)btn);
    goto error_cleanup;
  }

  if (btn->mode == BTN_MODE_MULTICLICK && !btn->mode_config.multiclick.delta_ms) {
    printf("%s: The configuration of the button %p is incomplete\n", __func__, (const void *)btn);
    goto error_cleanup;
  }

  if (!SL_HAL_GPIO_PORT_PIN_IS_VALID(btn->gpio.port, btn->gpio.pin)) {
    printf("%s: The GPIO port %c/pin %d of the button %p is invalid\n", __func__, 'A' + btn->gpio.port, btn->gpio.pin, (const void *)btn);
    goto error_cleanup;
  }

  exti_no = btn->exti_hint;
  if (exti_no > BTN_CONFIG_EXTI_AUTO_DETECT) {
    if (exti_no > BTN_CONFIG_EXTI_MAX_NO) {
      if (BTN_HAS_FLAG(btn, BTN_FLAGS_FORCE_EXTI)) {
        printf("%s: The forced EXTI %" PRId32 " of the button %p is invalid\n", __func__, exti_no, (const void *)btn);
        goto error_cleanup;
      }

      exti_no = BTN_CONFIG_EXTI_AUTO_DETECT;
    } else {
      // The pin must fall into the interrupt group of the EXTI number
      int pin_group = btn->gpio.pin / BTN_EXTI_PER_GROUP;
      int exti_group = exti_no / BTN_EXTI_PER_GROUP;
      if (pin_group != exti_group) {
        if (BTN_HAS_FLAG(btn, BTN_FLAGS_FORCE_EXTI)) {
          printf("%s: The forced EXTI %" PRId32 " of the button %p is invalid for pin %d\n", __func__, exti_no, (const void *)btn, btn->gpio.pin);
          goto error_cleanup;
        }

        exti_no = BTN_CONFIG_EXTI_AUTO_DETECT;
      }
    }
  }

  if (!btn_reserve_pin_and_exti(btn, &exti_no)) {
    printf("%s: Failed to reserve the pin and EXTI for the button %p\n", __func__, (const void *)btn);
    goto error_cleanup;
  }

  __atomic_store(&state->callbacks_in_flight, 0U, memory_order_release);
  __atomic_store(&state->pending_mask, 0U, memory_order_release);
  __atomic_store(&state->pending_serviced, false, memory_order_release);
  state->btn = btn;
  state->hold_event_fired = false;
  state->debounce = sl_sleeptimer_ms_to_tick(btn->debounce_ms);
  state->hold_limit = sl_sleeptimer_ms_to_tick(btn->hold_limit_ms);
  state->em4wu_no = SL_GPIO_INTERRUPT_UNAVAILABLE;

  switch (btn->mode) {
    case BTN_MODE_REPEAT:
      state->runtime.repeat.init_interval = sl_sleeptimer_ms_to_tick(btn->mode_config.repeat.init_interval_ms);
      state->runtime.repeat.min_interval = sl_sleeptimer_ms_to_tick(btn->mode_config.repeat.min_interval_ms);
      state->runtime.repeat.current_interval = state->runtime.repeat.init_interval;
      state->runtime.repeat.repeat_count = 0U;
      break;
    case BTN_MODE_LONGPRESS:
      state->delta = sl_sleeptimer_ms_to_tick(btn->mode_config.longpress.delta_ms);
      break;
    case BTN_MODE_MULTICLICK:
      state->runtime.multiclick.click_count = 0U;
      state->delta = sl_sleeptimer_ms_to_tick(btn->mode_config.multiclick.delta_ms);
      break;
    default:
      ;
  }

  // Although EM4WU **wakeups** are really level-sensitive, in contrary to what the documentation of
  // sl_gpio_configure_wakeup_em4_interrupt() says, EM4WU **interrupts** enabled by EM4WUIEN are
  // edge-sensitive.
  // The section "24.3.10.2 Interrupt Generation on EM4WU Pins" of the reference manual says:

  // In addition to being an EM4 wake source, any of the dedicated EM4WU (EM4 wake-up) signals on
  // PA, PB, PC or PD may be used to generate edge-sensitive interrupts in EM0, EM1, EM2, and EM3.
  // In order to enable an EM4WU pin as an interrupt, set the EM4WUIENn field in the GPIO_IEN
  // register and the EM4WUENn field in the EM4WUEN register. The EM4WUPOLn field in the GPIO_EM4WUPOL
  // register is used to set the desired polarity for the interrupt (0 for a falling edge, and 1
  // for a rising edge).
  // Upon an interrupt occurring, the corresponding EM4WU index in the GPIO_IF register will be set
  // along with the odd or even interrupt line depending on the index inside of GPIO_IF. For example,
  // by setting the. EM4WU8 in GPIO_EM4WUPOL and EM4WU[8] in GPIO_IEN, the interrupt flag EM4WU[8] in
  // GPIO_IF will be triggered by a rising edge on pin EM4WU8 and a interrupt request will be sent on
  // IRQ_GPIO_EVEN.
  // The wake-up granularity of the EM4WU interrupts is based on the settings of the EM4WU field in the
  // GPIO_IEN register and the EM4WUEN field in the GPIO_EM4WUEN register
  // (see Table 24.2 EM4WU Interrupt Energy Mode Wakeup on page 805).

  int32_t em4_int_no = sl_hal_gpio_get_em4_interrupt_number(&btn->gpio);
  uint32_t em4wu_mask = (em4_int_no >= 0) ? (1U << (_GPIO_IEN_EM4WUIEN0_SHIFT + (unsigned int)em4_int_no)) : 0U;
  uint32_t exti_mask = 1U << (_GPIO_IEN_EXTIEN0_SHIFT + (unsigned int)exti_no);
  uint32_t en_mask = exti_mask;

  // Only PA and PB ports are capable of waking up from EM2
  state->use_em4_wake_in_em2 = (BTN_HAS_FLAG(btn, BTN_FLAGS_WAKEUP_EM2) && btn->gpio.port != SL_GPIO_PORT_A && btn->gpio.port != SL_GPIO_PORT_B);
  if (state->use_em4_wake_in_em2) {
    printf("%s: The button %p is configured to use EM4 wakeup in EM2\n", __func__, (const void *)btn);
  }

  // The EM4 reservation is completed only when all of EM4WUEN, EM4WUPOL and EM4WUIEN are configured

  if (BTN_HAS_FLAG(btn, BTN_FLAGS_WAKEUP_EM4) || state->use_em4_wake_in_em2) {
    // If the pin is not EM4-capable or already in use, fail early
    if (!em4wu_mask) {
      printf("%s: The button %p is not EM4-capable\n", __func__, (const void *)btn);
      goto error_free_exti_pin;
    }

    if ((GPIO->EM4WUEN & em4wu_mask) || (GPIO->EM4WUPOL & em4wu_mask) || (GPIO->IEN & em4wu_mask)) {
      printf("%s: The EM4 wakeup is not available for the button %p\n", __func__, (const void *)btn);
      goto error_free_exti_pin;
    }

    // Configure the EM4 polarity
    if (BTN_HAS_FLAG(btn, BTN_FLAGS_ACTIVE_LOW)) {
      GPIO->EM4WUPOL_CLR = em4wu_mask;
    } else {
      GPIO->EM4WUPOL_SET = em4wu_mask;
    }

    // Configure the EM4 wakeup
    GPIO->EM4WUEN_SET = em4wu_mask;
  }

  // If EM4 wakeup is enabled or EM4 wake is used in EM2, use EM4WUEN for the leading edge and EXTIEN for the trailing edge
  // Otherwise use EXTIEN for both edges
  // Configure the trailing edge, which is always EXTI
  if (BTN_HAS_FLAG(btn, BTN_FLAGS_ACTIVE_LOW)) {
    GPIO->EXTIRISE_SET = exti_mask;
  } else {
    GPIO->EXTIFALL_SET = exti_mask;
  }

  if (sl_gpio_configure_external_interrupt(&btn_managed_interrupt, &exti_no, 0, btn_gpio_callback, state) != SL_STATUS_OK) {
    printf("%s: Failed to configure the interrupt for the button %p\n", __func__, (const void *)btn);
    goto error_cleanup_exti_em4wu;
  }

  if (BTN_HAS_FLAG(btn, BTN_FLAGS_WAKEUP_EM4) || state->use_em4_wake_in_em2) {
    // The polarity is already configured, just enable the interrupt
    en_mask |= em4wu_mask;

    if (sl_gpio_configure_wakeup_em4_interrupt(&btn_managed_interrupt, &em4_int_no, false, btn_gpio_callback, state) != SL_STATUS_OK) {
      printf("%s: Failed to configure the EM4 wakeup interrupt for the button %p\n", __func__, (const void *)btn);
      goto error_release_exti_interrupt;
    }

    state->em4wu_no = (int16_t)em4_int_no;
    // Configure the leading edge in case it is EXTIEN
  } else if (BTN_HAS_FLAG(btn, BTN_FLAGS_ACTIVE_LOW)) {
    GPIO->EXTIFALL_SET = exti_mask;
  } else {
    GPIO->EXTIRISE_SET = exti_mask;
  }

  // Final bits of initialization to make the button ready for use
  state->int_mask = en_mask;
  state->exti_no = (int16_t)exti_no;

  btn_register_button(state);

  // Clear any pending interrupts and fetch the initial state
  GPIO->IF_CLR = en_mask;

  uint32_t now = sl_sleeptimer_get_tick_count();
  bool raw_pressed = sl_hal_gpio_get_pin_input(&btn->gpio) != BTN_HAS_FLAG(btn, BTN_FLAGS_ACTIVE_LOW);
  state->raw_pressed = raw_pressed;
  __atomic_store(&state->stable_pressed, raw_pressed, memory_order_release);

  if (!raw_pressed) {
    // If the button state is idle, nothing to do now
    __atomic_store(&state->phase, BTN_PHASE_IDLE, memory_order_release);
  } else if (BTN_HAS_FLAG(btn, BTN_FLAGS_REPORT_INITIAL_PRESSED)) {
    // Behave as if the idle button has just been pressed
    // The helper function will start the hold detection
    __atomic_store(&state->phase, BTN_PHASE_IDLE, memory_order_release);
    state->pressed_at = now;
    btn_handle_pressed_state(now, state);
  } else {
    // Otherwise leave the state as waiting for release, the trailing edge will transition it into idle
    __atomic_store(&state->phase, BTN_PHASE_WAIT_RELEASE, memory_order_release);
  }

  // Enable the interrupts
  sl_hal_gpio_enable_interrupts(en_mask);

  return true;

  error_release_exti_interrupt:
  sl_gpio_deconfigure_external_interrupt(exti_no);

  error_cleanup_exti_em4wu:
  GPIO->EM4WUEN_CLR = em4wu_mask;
  GPIO->EM4WUPOL_CLR = em4wu_mask;
  GPIO->EXTIRISE_CLR = exti_mask;
  GPIO->EXTIFALL_CLR = exti_mask;

  error_free_exti_pin:
  btn_release_pin_and_exti(btn, &exti_no);

  error_cleanup:
  __atomic_store(&state->phase, BTN_PHASE_INVALID, memory_order_release);

  return result;
}

/***************************************************************************//**
 * @brief Deinitialize one button after ownership has been established.
 *
 * This helper transitions the button to the terminating phase, stops new
 * callback launches, waits for callbacks already in flight, and finally
 * releases the GPIO, EXTI, and wakeup resources.
 ******************************************************************************/
static bool btn_deinit_button_internal(btn_state_t *state)
{
  if (!state) {
    return false;
  }

  if (__atomic_load(&state->phase, memory_order_acquire) == BTN_PHASE_INVALID) {
    return true;
  }

  __atomic_store(&state->phase, BTN_PHASE_TERMINATING, memory_order_release);

  btn_unregister_button(state);

  // Disable and clear the interrupts to prevent any further interrupts from firing.
  // However, an interrupt might already be pending.
  sl_hal_gpio_disable_interrupts(state->int_mask);
  sl_hal_gpio_clear_interrupts(state->int_mask);

  // At this point, the phase is BTN_PHASE_TERMINATING, so any future timer callbacks are assumed to return immediately.

  sl_sleeptimer_stop_timer(&state->debounce_timer);
  sl_sleeptimer_stop_timer(&state->deadline_timer);

  // Timers are stopped, so no new timer callbacks can launch from now on.
  // But there might be pending timer callbacks.

  // Wait for all pending callbacks to complete.
  while (__atomic_load(&state->callbacks_in_flight, memory_order_acquire) > 0U) {
    btn_relax();
  }

  if (state->em4wu_no > SL_GPIO_INTERRUPT_UNAVAILABLE) {
    uint32_t em4wu_mask = 1U << (_GPIO_IEN_EM4WUIEN0_SHIFT + (unsigned int)state->em4wu_no);

    sl_gpio_deconfigure_wakeup_em4_interrupt(state->em4wu_no);
    GPIO->EM4WUEN_CLR = em4wu_mask;
    GPIO->EM4WUPOL_CLR = em4wu_mask;
  }

  uint32_t exti_mask = 1U << (_GPIO_IEN_EXTIEN0_SHIFT + (unsigned int)state->exti_no);

  sl_gpio_deconfigure_external_interrupt(state->exti_no);
  GPIO->EXTIRISE_CLR = exti_mask;
  GPIO->EXTIFALL_CLR = exti_mask;

  int32_t exti_no = state->exti_no;
  btn_release_pin_and_exti(state->btn, &exti_no);

  __atomic_store(&state->phase, BTN_PHASE_INVALID, memory_order_release);

  return true;
}

/***************************************************************************//**
 * @brief Deinitialize one button instance.
 ******************************************************************************/
bool btn_deinit_button(const btn_config_t *btn)
{
  if (!btn_check_context()) {
    return false;
  }

  if (!btn || !btn->state) {
    return false;
  }

  if (!__btn_initialized) {
    return false;
  }

  return btn_deinit_button_internal(btn->state);
}

/***************************************************************************//**
 * @brief Query whether a button is currently considered pressed.
 ******************************************************************************/
bool btn_get_pressed(const btn_config_t *btn)
{
  if (!btn) {
    return false;
  }

  btn_state_t *state = btn->state;
  if (!state) {
    return false;
  }

  // The button is considered pressed if:
  // - its phase is BTN_PHASE_PRESSED
  // - its phase is BTN_PHASE_STOP_DEADLINE and stable_pressed is true
  bool pressed = __atomic_load(&state->stable_pressed, memory_order_acquire);
  btn_phase_t phase = __atomic_load(&state->phase, memory_order_acquire);

  return (phase == BTN_PHASE_PRESSED || (phase == BTN_PHASE_STOP_DEADLINE && pressed));
}

/***************************************************************************//**
 * @brief Initialize the global button module.
 ******************************************************************************/
bool btn_init(void)
{
  if (!btn_check_context()) {
    return false;
  }

  if (__btn_initialized) {
    return true;
  }

  sl_clock_manager_enable_bus_clock(SL_BUS_CLOCK_GPIO);
  sl_clock_manager_enable_bus_clock(SL_BUS_CLOCK_PRS);

  __btn_buttons = NULL;
  __btn_initialized = true;

  return true;
}

/***************************************************************************//**
 * @brief Deinitialize the global button module and every registered button.
 ******************************************************************************/
bool btn_deinit(void)
{
  if (!btn_check_context()) {
    return false;
  }

  if (!__btn_initialized) {
    return true;
  }

  btn_state_t *walk = __btn_buttons;

  while (walk) {
    btn_state_t *next = walk->next;

    btn_deinit_button_internal(walk);
    walk = next;
  }

  __btn_initialized = false;

  return true;
}

#endif // BOARD_HAVE_BTN
