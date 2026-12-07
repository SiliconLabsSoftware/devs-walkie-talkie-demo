/***************************************************************************//**
 * @file btn.h
 * @brief Button interface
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

#ifndef BTN__H
#define BTN__H

#include "btn_config.h"

#include <sl_gpio.h>
#include <sl_hal_gpio.h>
#include <sl_sleeptimer.h>

#include <stdbool.h>
#include <stdint.h>
#include <stdatomic.h>

#ifdef __cplusplus
extern "C" {
#endif

/***************************************************************************//**
 * @addtogroup btn Button interface
 *
 * Edge-driven GPIO button driver with optional debounce, hold detection,
 * repeat generation, long-press classification, and multiclick aggregation.
 *
 * Call `btn_init()` once during startup before using `btn_init_button()`.
 * Depending on the backend and the configuration, button events are either
 * called synchronously from btn_init_button(), at task level, or dispatched
 * directly from GPIO interrupt handlers and sleeptimer callbacks,
 * so every `btn_event_callback_t` implementation shall be lightweight and
 * ISR-safe, shall not block or sleep, and shall not call API functions
 * except for btn_get_pressed().
 *
 * @section btn_contract Common contract
 * - `btn_init_button()` consumes one immutable `btn_config_t` and one
 *   dedicated `btn_state_t`.
 * - `btn_config_t`, `btn_state_t`, and the callback context shall remain
 *   valid until `btn_deinit_button()` returns.
 * - `btn_deinit_button()` does not return until callback delivery for that
 *   button has quiesced and every callback already in flight has returned.
 * - `debounce_ms == 0` accepts GPIO transitions immediately.
 * - `hold_limit_ms == 0` disables `BTN_EVENT_HOLD`.
 * - `when` is always reported in the `sl_sleeptimer_get_tick_count()` time
 *   base.
 *
 * @section btn_modes Modes
 *
 * @subsection btn_mode_simple Simple mode
 * Parameters:
 * - `debounce_ms`
 * - `hold_limit_ms`
 *
 * Reported events:
 * - `BTN_EVENT_PRESS` when a stable press is accepted.
 * - Optional `BTN_EVENT_HOLD` once `hold_limit_ms` expires while still
 *   pressed.
 * - `BTN_EVENT_RELEASE` on the stable release.
 *
 * @verbatim
 * idle --press--> PRESS
 *                  |
 *                  +-- hold_limit_ms while still pressed --> HOLD
 *                  |
 *                  '-- release --> RELEASE
 * @endverbatim
 *
 * @subsection btn_mode_repeat Repeat mode
 * Parameters:
 * - `debounce_ms`
 * - `mode_config.repeat.init_interval_ms`
 * - `mode_config.repeat.min_interval_ms`
 * - `mode_config.repeat.accel_start`
 * - `mode_config.repeat.accel_factor`
 *
 * Additional contract:
 * - `hold_limit_ms` shall be `0`.
 *
 * Reported events:
 * - `BTN_EVENT_PRESS` when a stable press is accepted.
 * - Repeat counts `1` .. `BTN_EVENT_LIMIT` while the button remains pressed.
 * - Releasing before the first repeat deadline reports one repeat count.
 * - Releasing the button reports one additional count when the next repeat
 *   deadline is already due while the release path tears the timer down.
 *
 * @verbatim
 * idle --press--> PRESS --init_interval_ms--> 1 --next interval--> 2 --...
 *                        |                       |
 *                        |                       +-- release before next due --> no event
 *                        |                       |
 *                        |                       '-- release after next due --> emit that due count once
 *                        |
 *                        '-- release before init_interval_ms --> 1 (same as BTN_EVENT_RELEASE)
 * @endverbatim
 *
 * @subsection btn_mode_longpress Longpress mode
 * Parameters:
 * - `debounce_ms`
 * - `hold_limit_ms`
 * - `mode_config.longpress.delta_ms`
 *
 * Reported events:
 * - `BTN_EVENT_PRESS` when a stable press is accepted.
 * - Optional `BTN_EVENT_HOLD` once `hold_limit_ms` expires while still
 *   pressed.
 * - Release bucket `1` for presses shorter than `delta_ms`.
 * - Release bucket `2` for presses in `[delta_ms, 3 * delta_ms)`.
 * - Release bucket `3` for presses in `[3 * delta_ms, 5 * delta_ms)`, and so
 *   on.
 *
 * @verbatim
 * idle --press--> PRESS --release < delta_ms------------------> 1
 *                  |
 *                  +-- hold_limit_ms while still pressed ------> HOLD
 *                  |
 *                  '-- release >= delta_ms --> 2, 3, 4, ... by 2*delta_ms buckets
 * @endverbatim
 *
 * @subsection btn_mode_multiclick Multiclick mode
 * Parameters:
 * - `debounce_ms`
 * - `hold_limit_ms`
 * - `mode_config.multiclick.delta_ms`
 *
 * Reported events:
 * - `BTN_EVENT_PRESS` on the first stable press of a click sequence.
 * - Optional `BTN_EVENT_HOLD` if the current press remains active for
 *   `hold_limit_ms`.
 * - Click counts `1` .. `BTN_EVENT_LIMIT` once the sequence remains idle for
 *   `delta_ms`.
 *
 * @verbatim
 * idle --press--> PRESS --release--> wait(delta_ms) --no new press--> click count
 *                        ^
 *                        |
 *             new press before delta_ms extends the sequence
 * @endverbatim
 * @{
 ******************************************************************************/

/***************************************************************************//**
 * @brief Supported backends.
 *
 * @details Values used by @ref BTN_BACKEND in @c btn_config.h.
 ******************************************************************************/
#define BTN_BACKEND_INVALID                 0U
#define BTN_BACKEND_BAREMETAL               1U
#define BTN_BACKEND_FREERTOS                2U

/***************************************************************************//**
 * @brief Backend interface visibility.
 *
 * @details
 * Backend-specific headers selected below are private implementation details of
 * the btn module. Application code shall include only btn.h and shall
 * never include backend headers directly.
 ******************************************************************************/
#if BTN_BACKEND == BTN_BACKEND_BAREMETAL
#include "btn_baremetal.h"
#elif BTN_BACKEND == BTN_BACKEND_FREERTOS
#include "btn_freertos.h"
#endif

/***************************************************************************//**
 * @brief Button behavior mode.
 ******************************************************************************/
typedef enum btn_mode {
  BTN_MODE_SIMPLE,     /**< Emit `BTN_EVENT_PRESS`, optional `BTN_EVENT_HOLD`, and `BTN_EVENT_RELEASE`. */
  BTN_MODE_REPEAT,     /**< Emit `BTN_EVENT_PRESS` and repeat counts while held; release may emit one due catch-up count. */
  BTN_MODE_LONGPRESS,  /**< Emit `BTN_EVENT_PRESS`, optional `BTN_EVENT_HOLD`, and a release bucket. */
  BTN_MODE_MULTICLICK, /**< Emit the first `BTN_EVENT_PRESS`, optional `BTN_EVENT_HOLD`, and a click count when the sequence closes. */
} btn_mode_t;

/** @name Button configuration flags */
/** @{ */
/** Ignore a button that is already pressed during `btn_init_button()` until it is released. */
#define BTN_FLAGS_IGNORE_INITIAL_PRESSED       (0U << 1U)
/** Treat a button that is already pressed during `btn_init_button()` as an immediate press. */
#define BTN_FLAGS_REPORT_INITIAL_PRESSED       (1U << 1U)
/** Leave the GPIO floating unless driven externally or another owner configures it. */
#define BTN_FLAGS_PULL_NONE                    (0U << 2U)
/** Drive the idle level with the internal pull resistor when the pin is not shared. */
#define BTN_FLAGS_PULL_TO_IDLE                 (1U << 2U)
/** Treat a low GPIO level as pressed. */
#define BTN_FLAGS_ACTIVE_LOW                   (1U << 3U)
/** Treat a high GPIO level as pressed. */
#define BTN_FLAGS_ACTIVE_HIGH                  (0U << 3U)
/** Fail initialization instead of falling back from `exti_hint` to auto-detect. */
#define BTN_FLAGS_FORCE_EXTI                   (1U << 4U)
/** Do not reconfigure the GPIO mode; another component owns the pin setup. */
#define BTN_FLAGS_SHARED_PIN                   (1U << 5U)
/** Request wake capability from EM2; the driver may consume EM4 wake hardware as a fallback on unsupported ports. */
#define BTN_FLAGS_WAKEUP_EM2                   (1U << 6U)
/** Request wake capability from EM4; initialization fails if no compatible EM4 wake route is available. */
#define BTN_FLAGS_WAKEUP_EM4                   (1U << 7U)
/** @} */

/** Bitwise OR of `BTN_FLAGS_*` values. */
typedef uint16_t btn_flags_t;

/** Flags indicating pending operations at the ISR level. */
#define BTN_PENDING_GPIO_EDGE                  (1U << 0U)
#define BTN_PENDING_DEBOUNCE                   (1U << 1U)
#define BTN_PENDING_DEADLINE                   (1U << 2U)

/** Button event code delivered to `btn_event_callback_t`. */
enum btn_event {
  BTN_EVENT_PRESS = 0U,          /**< Stable transition to the pressed state. */
  BTN_EVENT_RELEASE = 1U,        /**< Release event used only by `BTN_MODE_SIMPLE`. */
  /** Intermediate values including 1 represent repeat counts, click counts, or release buckets. */
  BTN_EVENT_LIMIT = UINT16_MAX - 1U, /**< Largest count or bucket reported by the driver. */
  BTN_EVENT_HOLD = UINT16_MAX,   /**< Hold-limit event emitted while still pressed. */
};
typedef uint16_t btn_event_t;

/***************************************************************************//**
 * @brief Button event callback.
 *
 * @param[in] ctx User context copied from `btn_config_t.context`.
 * @param[in] when Timestamp in the `sl_sleeptimer_get_tick_count()` time base.
 *   The driver supplies the tick associated with the accepted edge or the
 *   relevant timeout deadline.
 * @param[in] event Event code interpreted according to `btn_config_t.mode`:
 *   - `BTN_MODE_SIMPLE`: `BTN_EVENT_PRESS`, optional `BTN_EVENT_HOLD`, then
 *     `BTN_EVENT_RELEASE`.
 *   - `BTN_MODE_REPEAT`: `BTN_EVENT_PRESS`, then repeat counts in the range
 *     `1` .. `BTN_EVENT_LIMIT` while held. Release reports one more count
 *     when the next repeat deadline is already due as the timer is stopped;
 *     or reports one count when the button is released before the first
 *     repeat deadline.
 *   - `BTN_MODE_LONGPRESS`: `BTN_EVENT_PRESS`, optional `BTN_EVENT_HOLD`,
 *     then a release bucket where `1` means "released before `delta_ms`" and
 *     each additional bucket covers another `2 * delta_ms`.
 *   - `BTN_MODE_MULTICLICK`: `BTN_EVENT_PRESS`, optional `BTN_EVENT_HOLD`,
 *     then a click count in the range `1` .. `BTN_EVENT_LIMIT` after the
 *     sequence has remained idle for `delta_ms`.
 *
 * @warning The callback might run in interrupt context. It shall be ISR-safe,
 *   shall not block or sleep, and shall not call API functions except for
 *   btn_get_pressed().
 ******************************************************************************/
typedef void (*btn_event_callback_t)(void *ctx, uint32_t when, btn_event_t event);

/** Repeat-mode timing parameters. */
typedef struct btn_repeat_config {
  /** Delay from the accepted press to the first repeat deadline, in milliseconds. A release before this deadline reports one count. */
  uint16_t init_interval_ms;
  /** Smallest repeat interval the acceleration may reach, in milliseconds. */
  uint16_t min_interval_ms;
  /** Start accelerating once the emitted repeat count exceeds this threshold. */
  uint16_t accel_start;
  /**
   * Q0.8 fractional reduction `f` applied as
   * `next_interval = current_interval - ceil(current_interval * f / 256)`.
   */
  uint8_t accel_factor;
} btn_repeat_config_t;

/** Long-press release bucket parameters. */
typedef struct btn_longpress_config {
  /**
   * Release bucket `1` covers presses shorter than `delta_ms`; each later
   * bucket spans another `2 * delta_ms`.
   */
  uint16_t delta_ms;
} btn_longpress_config_t;

/** Multiclick aggregation parameters. */
typedef struct btn_multiclick_config {
  /**
   * Maximum idle gap after a release before the current click sequence is
   * reported, in milliseconds.
   */
  uint16_t delta_ms;
} btn_multiclick_config_t;

/** Auto-select an available EXTI line from the button pin's EXTI group. */
#define BTN_CONFIG_EXTI_AUTO_DETECT            SL_GPIO_INTERRUPT_UNAVAILABLE

/**
 * @brief Internal button state machine phase.
 *
 * Applications may inspect this enum for diagnostics, but shall not write it.
 */
typedef enum btn_phase {
  BTN_PHASE_INVALID,          /**< Not initialized; the state object is available for initialization. */
  BTN_PHASE_IDLE,             /**< Initialized and stably released. */
  BTN_PHASE_PRESSED,          /**< A stable press has been accepted and is currently active. */
  BTN_PHASE_MULTICLICK_WAIT,  /**< Multiclick mode is waiting for the next press window to close. */
  BTN_PHASE_MULTICLICK_PRESS_DEBOUNCE, /**< Multiclick mode saw a raw follow-up press before timeout and is debouncing it. */
  BTN_PHASE_WAIT_RELEASE,     /**< Initialization observed an already-pressed button and is waiting for its first release. */
  BTN_PHASE_STOP_DEADLINE,    /**< Transient barrier while stopping the shared deadline timer. */
  BTN_PHASE_TERMINATING,      /**< `btn_deinit_button()` is quiescing callback delivery and draining callbacks already in flight. */
} btn_phase_t;

/***************************************************************************//**
 * @brief Per-button runtime storage.
 *
 * Provide one dedicated instance per button and keep it valid until after
 * `btn_deinit_button()` returns, including any teardown-time wait for
 * callbacks already in flight to finish. Apart from zero or static
 * initialization and the initial `BTN_PHASE_INVALID` phase, applications shall
 * not mutate these fields directly. They are documented so the generated API
 * reference can describe the driver's state machine and storage contract. The
 * `BTN_DECLARE_*` macros initialize this storage correctly when used at file
 * scope.
 ******************************************************************************/
typedef struct btn_state {
  struct btn_state *prev; /**< Previous state in the linked list. */
  struct btn_state *next; /**< Next state in the linked list. */
  atomic_uint pending_mask; /**< Bitmask of pending operations. */
  atomic_bool pending_serviced; /**< `true` while the pending operations are being serviced. */
  atomic_uint callbacks_in_flight; /**< Number of callbacks currently in flight. */
  const struct btn_config *btn; /**< Owning configuration back-reference. */
  uint32_t pressed_at; /**< Tick of the most recent accepted press. */
  uint32_t debounce; /**< `debounce_ms` converted to sleeptimer ticks. */
  uint32_t deadline; /**< Absolute tick of the currently armed deadline timer. */
  atomic_uint debounce_deadline; /**< Absolute tick of the debounce timer expiration. */
  uint32_t hold_limit; /**< `hold_limit_ms` converted to sleeptimer ticks. */
  uint32_t delta; /**< Per-mode `delta_ms` converted to sleeptimer ticks. */
  uint32_t int_mask; /**< Interrupt mask currently owned by this button. */
  int16_t em4wu_no; /**< Reserved EM4 wakeup interrupt number, or a negative value when unused. */
  int16_t exti_no; /**< Reserved EXTI number while the button is initialized. */
  sl_sleeptimer_timer_handle_t debounce_timer; /**< Sleeptimer handle used for debouncing. */
  sl_sleeptimer_timer_handle_t deadline_timer; /**< Sleeptimer handle used for hold, repeat, and multiclick deadlines. */

  _Atomic(btn_phase_t) phase; /**< Cross-context state machine phase. */

  bool raw_pressed; /**< Most recently sampled logical button level before debounce filtering. */
  atomic_bool stable_pressed; /**< Last debounced logical button level. */
  bool hold_event_fired; /**< `true` once the current press has emitted `BTN_EVENT_HOLD`. */
  bool use_em4_wake_in_em2; /**< `true` when EM4 wake hardware is reused to wake from EM2. */

  union {
    struct {
      uint32_t init_interval; /**< `init_interval_ms` converted to sleeptimer ticks. */
      uint32_t min_interval; /**< `min_interval_ms` converted to sleeptimer ticks. */
      uint32_t current_interval; /**< Next repeat interval in sleeptimer ticks. */
      btn_event_t repeat_count; /**< Last emitted repeat count, saturating at `BTN_EVENT_LIMIT`. */
    } repeat;
    struct {
      uint32_t last_release_at; /**< Tick of the most recent release in the current click sequence. */
      btn_event_t click_count; /**< Current click count, saturating at `BTN_EVENT_LIMIT`. */
    } multiclick;
  } runtime; /**< Mode-specific runtime state. */
} btn_state_t;

/***************************************************************************//**
 * @brief Immutable button configuration.
 *
 * The configuration object, its `state`, and the callback context shall remain
 * valid for the entire time between successful `btn_init_button()` and
 * the completed return of `btn_deinit_button()`, including its callback
 * quiescence wait.
 ******************************************************************************/
typedef struct btn_config {
  btn_event_callback_t event_cb; /**< Mandatory ISR-safe callback. */
  void *context;                 /**< User pointer forwarded to `event_cb`. */
  struct btn_state * const state; /**< Mandatory dedicated runtime storage. */
  int32_t exti_hint;             /**< Requested EXTI number or `BTN_CONFIG_EXTI_AUTO_DETECT`. */
  sl_gpio_t gpio;                /**< GPIO port/pin to sample. */
  uint16_t debounce_ms;          /**< Debounce interval in milliseconds. Zero disables debounce. */
  uint16_t hold_limit_ms;        /**< Hold timeout in milliseconds. Zero disables hold detection; repeat mode requires `0`. */
  btn_mode_t mode;               /**< Behavior mode selecting the active `mode_config` member. */
  btn_flags_t flags;             /**< Bitwise OR of `BTN_FLAGS_*` values. */
  union {
    btn_repeat_config_t repeat;           /**< Used when `mode == BTN_MODE_REPEAT`. */
    btn_longpress_config_t longpress;     /**< Used when `mode == BTN_MODE_LONGPRESS`. */
    btn_multiclick_config_t multiclick;   /**< Used when `mode == BTN_MODE_MULTICLICK`. */
  } mode_config;                          /**< Per-mode configuration. */
} btn_config_t;

/** @name Button declaration helpers
 *
 * These macros define both a `btn_config_t` object and its dedicated
 * `btn_state_t` storage.
 *
 * @warning Use these macros strictly at file scope, typically in exactly one
 *   `.c` file and optionally prefixed with `static`. Do not place them inside
 *   a function, block, or header intended for multiple translation units.
 */
/** @{ */
/***************************************************************************//**
 * @brief Declare a `BTN_MODE_SIMPLE` button and its dedicated state storage.
 *
 * @param _name Name of the `btn_config_t` object to define.
 * @param _port GPIO port containing the button input.
 * @param _pin GPIO pin containing the button input.
 * @param _exti_hint Requested EXTI number or `BTN_CONFIG_EXTI_AUTO_DETECT`.
 * @param _flags Bitwise OR of `BTN_FLAGS_*`.
 * @param _debounce_ms Debounce interval in milliseconds. Use `0` to disable
 *   debounce.
 * @param _hold_limit_ms Hold timeout in milliseconds. Use `0` to disable hold
 *   detection.
 * @param _callback ISR-safe `btn_event_callback_t`.
 * @param _context User pointer passed back to `_callback`.
 ******************************************************************************/
#define BTN_DECLARE_SIMPLE(_name, _port, _pin, _exti_hint, _flags, _debounce_ms, _hold_limit_ms, _callback, _context) \
  const btn_config_t _name = {                                                                                        \
    .event_cb = (_callback),                                                                                          \
    .context = (_context),                                                                                            \
    .gpio = {                                                                                                         \
      .port = (_port),                                                                                                \
      .pin = (_pin),                                                                                                  \
    },                                                                                                                \
    .exti_hint = (_exti_hint),                                                                                        \
    .debounce_ms = (_debounce_ms),                                                                                    \
    .hold_limit_ms = (_hold_limit_ms),                                                                                \
    .flags = (_flags),                                                                                                \
    .mode = BTN_MODE_SIMPLE,                                                                                          \
    .state = &(btn_state_t){                                                                                          \
      .btn = &(_name),                                                                                                \
      .phase = BTN_PHASE_INVALID,                                                                                     \
    },                                                                                                                \
  }

/***************************************************************************//**
 * @brief Declare a `BTN_MODE_REPEAT` button and its dedicated state storage.
 *
 * @param _name Name of the `btn_config_t` object to define.
 * @param _port GPIO port containing the button input.
 * @param _pin GPIO pin containing the button input.
 * @param _exti_hint Requested EXTI number or `BTN_CONFIG_EXTI_AUTO_DETECT`.
 * @param _flags Bitwise OR of `BTN_FLAGS_*`.
 * @param _debounce_ms Debounce interval in milliseconds. Use `0` to disable
 *   debounce.
 * @param _init_interval_ms Delay from the accepted press to the first repeat
 *   deadline, in milliseconds.
 * @param _min_interval_ms Minimum repeat interval after acceleration, in
 *   milliseconds.
 * @param _accel_start Start accelerating once the emitted repeat count exceeds
 *   this threshold.
 * @param _accel_factor Q0.8 fractional reduction applied to each subsequent
 *   repeat interval once acceleration is active.
 * @param _callback ISR-safe `btn_event_callback_t`.
 * @param _context User pointer passed back to `_callback`.
 ******************************************************************************/
#define BTN_DECLARE_REPEAT(_name, _port, _pin, _exti_hint, _flags, _debounce_ms, _init_interval_ms, _min_interval_ms, _accel_start, _accel_factor, _callback, _context) \
  const btn_config_t _name = {                                                                                                                                          \
    .event_cb = (_callback),                                                                                                                                            \
    .context = (_context),                                                                                                                                              \
    .gpio = {                                                                                                                                                           \
      .port = (_port),                                                                                                                                                  \
      .pin = (_pin),                                                                                                                                                    \
    },                                                                                                                                                                  \
    .exti_hint = (_exti_hint),                                                                                                                                          \
    .debounce_ms = (_debounce_ms),                                                                                                                                      \
    .hold_limit_ms = 0U,                                                                                                                                                \
    .flags = (_flags),                                                                                                                                                  \
    .mode = BTN_MODE_REPEAT,                                                                                                                                            \
    .mode_config.repeat = {                                                                                                                                             \
      .init_interval_ms = (_init_interval_ms),                                                                                                                          \
      .min_interval_ms = (_min_interval_ms),                                                                                                                            \
      .accel_start = (_accel_start),                                                                                                                                    \
      .accel_factor = (_accel_factor),                                                                                                                                  \
    },                                                                                                                                                                  \
    .state = &(btn_state_t){                                                                                                                                            \
      .btn = &(_name),                                                                                                                                                  \
      .phase = BTN_PHASE_INVALID,                                                                                                                                       \
    },                                                                                                                                                                  \
  }

/***************************************************************************//**
 * @brief Declare a `BTN_MODE_LONGPRESS` button and its dedicated state
 *   storage.
 *
 * @param _name Name of the `btn_config_t` object to define.
 * @param _port GPIO port containing the button input.
 * @param _pin GPIO pin containing the button input.
 * @param _exti_hint Requested EXTI number or `BTN_CONFIG_EXTI_AUTO_DETECT`.
 * @param _flags Bitwise OR of `BTN_FLAGS_*`.
 * @param _debounce_ms Debounce interval in milliseconds. Use `0` to disable
 *   debounce.
 * @param _hold_limit_ms Hold timeout in milliseconds. Use `0` to disable hold
 *   detection.
 * @param _delta_ms Longpress classification delta in milliseconds.
 * @param _callback ISR-safe `btn_event_callback_t`.
 * @param _context User pointer passed back to `_callback`.
 ******************************************************************************/
#define BTN_DECLARE_LONGPRESS(_name, _port, _pin, _exti_hint, _flags, _debounce_ms, _hold_limit_ms, _delta_ms, _callback, _context) \
  const btn_config_t _name = {                                                                                                      \
    .event_cb = (_callback),                                                                                                        \
    .context = (_context),                                                                                                          \
    .gpio = {                                                                                                                       \
      .port = (_port),                                                                                                              \
      .pin = (_pin),                                                                                                                \
    },                                                                                                                              \
    .exti_hint = (_exti_hint),                                                                                                      \
    .debounce_ms = (_debounce_ms),                                                                                                  \
    .hold_limit_ms = (_hold_limit_ms),                                                                                              \
    .flags = (_flags),                                                                                                              \
    .mode = BTN_MODE_LONGPRESS,                                                                                                     \
    .mode_config.longpress = {                                                                                                      \
      .delta_ms = (_delta_ms),                                                                                                      \
    },                                                                                                                              \
    .state = &(btn_state_t){                                                                                                        \
      .btn = &(_name),                                                                                                              \
      .phase = BTN_PHASE_INVALID,                                                                                                   \
    },                                                                                                                              \
  }

/***************************************************************************//**
 * @brief Declare a `BTN_MODE_MULTICLICK` button and its dedicated state
 *   storage.
 *
 * @param _name Name of the `btn_config_t` object to define.
 * @param _port GPIO port containing the button input.
 * @param _pin GPIO pin containing the button input.
 * @param _exti_hint Requested EXTI number or `BTN_CONFIG_EXTI_AUTO_DETECT`.
 * @param _flags Bitwise OR of `BTN_FLAGS_*`.
 * @param _debounce_ms Debounce interval in milliseconds. Use `0` to disable
 *   debounce.
 * @param _hold_limit_ms Hold timeout in milliseconds. Use `0` to disable hold
 *   detection.
 * @param _delta_ms Multiclick inter-click timeout in milliseconds.
 * @param _callback ISR-safe `btn_event_callback_t`.
 * @param _context User pointer passed back to `_callback`.
 ******************************************************************************/
#define BTN_DECLARE_MULTICLICK(_name, _port, _pin, _exti_hint, _flags, _debounce_ms, _hold_limit_ms, _delta_ms, _callback, _context) \
  const btn_config_t _name = {                                                                                                       \
    .event_cb = (_callback),                                                                                                         \
    .context = (_context),                                                                                                           \
    .gpio = {                                                                                                                        \
      .port = (_port),                                                                                                               \
      .pin = (_pin),                                                                                                                 \
    },                                                                                                                               \
    .exti_hint = (_exti_hint),                                                                                                       \
    .debounce_ms = (_debounce_ms),                                                                                                   \
    .hold_limit_ms = (_hold_limit_ms),                                                                                               \
    .flags = (_flags),                                                                                                               \
    .mode = BTN_MODE_MULTICLICK,                                                                                                     \
    .mode_config.multiclick = {                                                                                                      \
      .delta_ms = (_delta_ms),                                                                                                       \
    },                                                                                                                               \
    .state = &(btn_state_t){                                                                                                         \
      .btn = &(_name),                                                                                                               \
      .phase = BTN_PHASE_INVALID,                                                                                                    \
    },                                                                                                                               \
  }
/** @} */

/***************************************************************************//**
 * @brief Initialize the button module.
 *
 * Enables the peripheral resources used by the driver. This function is
 * idempotent.
 *
 * @return `true` on success.
 *
 * @note This function is not ISR-safe.
 * @note This function shall not be called when an RTOS backend is used and
 *   the scheduler is suspended.
 ******************************************************************************/
bool btn_init(void);

/***************************************************************************//**
 * @brief Initialize one button instance.
 *
 * @param[in] btn Button configuration to initialize.
 *
 * @return `true` if the button is ready for use or was already initialized;
 *   `false` if `btn_init()` has not been called, the configuration is invalid,
 *   or the required GPIO, EXTI, or EM4 wake resources are unavailable.
 *
 * @pre `btn_init()` has completed successfully.
 * @pre `btn` is not `NULL`, `btn->state` is not `NULL`, and `btn->event_cb`
 *   is not `NULL`.
 * @pre `btn`, `btn->state`, and the callback context remain valid until
 *   `btn_deinit_button()` returns.
 * @pre `btn->state` is dedicated to this button and starts in the
 *   `BTN_PHASE_INVALID` state. Zero or static initialization and every
 *   `BTN_DECLARE_*` macro satisfy this requirement.
 * @pre `BTN_MODE_REPEAT` requires `hold_limit_ms == 0`,
 *   `init_interval_ms >= min_interval_ms`, and `min_interval_ms != 0`.
 * @pre `BTN_MODE_LONGPRESS` and `BTN_MODE_MULTICLICK` require non-zero
 *   `delta_ms`.
 * @pre When `BTN_FLAGS_SHARED_PIN` is not set, the GPIO pin is owned by this
 *   driver and is not already configured by another component.
 * @pre When `BTN_FLAGS_FORCE_EXTI` is set, `exti_hint` names a valid free EXTI
 *   line within the button pin's EXTI group.
 *
 * @note A button that is already pressed during initialization is either
 *   reported immediately with `BTN_FLAGS_REPORT_INITIAL_PRESSED` or ignored
 *   until the first release with `BTN_FLAGS_IGNORE_INITIAL_PRESSED`.
 * @note This function is not ISR-safe.
 * @note This function shall not be called when an RTOS backend is used and
 *   the scheduler is suspended.
 ******************************************************************************/
bool btn_init_button(const btn_config_t *btn);

/***************************************************************************//**
 * @brief Deinitialize one button instance.
 *
 * @param[in] btn Button configuration to deinitialize.
 *
 * @return `true` if the button is now deinitialized or was never initialized;
 *   `false` if global driver initialization has not been performed or `btn` /
 *   `btn->state` is `NULL`.
 *
 * @note This function transitions the button to `BTN_PHASE_TERMINATING`,
 *   blocks further callback delivery for that button, and waits until every
 *   callback already in flight has returned.
 * @note Once this function returns, the driver no longer accesses `btn`, its
 *   `state`, or the callback context unless the button is initialized again.
 * @note This function is not ISR-safe.
 * @note This function shall not be called when an RTOS backend is used and
 *   the scheduler is suspended.
 ******************************************************************************/
bool btn_deinit_button(const btn_config_t *btn);

/***************************************************************************//**
 * @brief Get the pressed state of a button.
 *
 * @param[in] btn Button configuration to get the pressed state of.
 *
 * @return `true` if the button is pressed, `false` otherwise.
 *
 * @note This function could be used to implement the detection of multi-button
 *   combinations.
 ******************************************************************************/
bool btn_get_pressed(const btn_config_t *btn);

/***************************************************************************//**
 * @brief Deinitialize the button module.
 *
 * This function deinitializes every registered button and then marks the
 * module as not initialized.
 *
 * It does not release the global clocks that `btn_init()` enabled.
 *
 * @return `true`.
 * @note This function is not ISR-safe.
 * @note This function shall not be called when an RTOS backend is used and
 *   the scheduler is suspended.
 ******************************************************************************/
bool btn_deinit(void);

/** @} (end addtogroup btn) */

#ifdef __cplusplus
}
#endif

#endif
