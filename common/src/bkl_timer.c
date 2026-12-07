/***************************************************************************//**
 * @file bkl_timer.c
 * @brief (LE)TIMER-based backlight control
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

#if BOARD_HAVE_BKL_TIMER

#include "bkl.h"
#include "disp.h"

#include "system.h"
#include "common_tools.h"

#include <sl_clock_manager.h>
#include <sl_gpio.h>
#include <sl_hal_gpio.h>
#include <sl_hal_prs.h>
#include <sl_hal_prs_enums.h>
#include <sl_hal_timer.h>
#include <sl_hal_letimer.h>
#include <sl_udelay.h>

#include <em_device.h>

#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdarg.h>
#include <inttypes.h>
#include <string.h>

#include "bkl_timer_config.h"
#include "disp_config.h"

#include "pin_config.h"

#if BKL_USE_LETIMER || BKL_USE_LETIMER_FALLBACK
#define BKL_HAS_LETIMER            1U
#else
#define BKL_HAS_LETIMER            0U
#endif

#if !BKL_USE_LETIMER
#define BKL_HAS_TIMER              1U
#else
#define BKL_HAS_TIMER              0U
#endif

#if defined(BKL_LETIMER_IDX)
#define BKL_LETIMERROUTE           LETIMERROUTE[BKL_LETIMER_IDX]
#define BKL_LETIMERROUTE_CLR       LETIMERROUTE_CLR[BKL_LETIMER_IDX]
#define BKL_LETIMERROUTE_SET       LETIMERROUTE_SET[BKL_LETIMER_IDX]
#else
#define BKL_LETIMERROUTE           LETIMERROUTE
#define BKL_LETIMERROUTE_CLR       LETIMERROUTE_CLR
#define BKL_LETIMERROUTE_SET       LETIMERROUTE_SET
#endif

#if BKL_HAS_LETIMER
#if BKL_LETIMER_CHANNEL == 0U
#define BKL_LETIMER_OUT_ROUTE      OUT0ROUTE
#define BKL_LETIMER_OUT_ROUTEEN    GPIO_LETIMER_ROUTEEN_OUT0PEN
#define BKL_LETIMER_CLEAR_CMD      LETIMER_CMD_CTO0
#elif BKL_LETIMER_CHANNEL == 1U
#define BKL_LETIMER_OUT_ROUTE      OUT1ROUTE
#define BKL_LETIMER_OUT_ROUTEEN    GPIO_LETIMER_ROUTEEN_OUT1PEN
#define BKL_LETIMER_CLEAR_CMD      LETIMER_CMD_CTO1
#endif
#endif

// As the frequency goes lower, the timer resolution goes up,
// so the minimum achievable brightness is lower, but the
// flickering gets more noticeable. However The audio
// recording/playback path might be affected by this, and
// the frequency should be as high as possible to minimize
// the impact.
// The 32 kHz root frequency is rather too low for the audio
// path to not be affected. Leveraging the flickering and the
// minimum brightness, a PWM frequency of 1 kHz gives a good
// compromise.
#define BKL_LETIMER_PRESCALER      SL_HAL_LETIMER_PRESCALER_DIV32
#define BKL_LETIMER_PERIOD_TICKS   (1U << BKL_LETIMER_PRESCALER)

// Higher frequencies provide more brightness steps, less or zero
// impact on the audio path, less or zero flickering and lower
// minimum brightness.
// Use a common frequency which can be divided down from all common
// HF clocks (73.728 MHz, 98.304 MHz).
// 24.576 MHz equals the I2S MCLK frequency.
#define BKL_TIMER_FREQUENCY        24576000U

// PWM frequency = BKL_TIMER_FREQUENCY / BKL_TIMER_PERIOD_TICKS
// With 24.576 MHz a value of 768 gives 32 kHz, and a value of
// 1024 gives 24 kHz, both high enough to fall above the audio
// spectrum.
#define BKL_TIMER_PERIOD_TICKS     768U

static const sl_gpio_t gpio_disp_backlight = {
  .port = DISP_BACKLIGHT_PORT,
  .pin = DISP_BACKLIGHT_PIN,
};

#if defined(BKL_TIMER_PRS)
static const sl_hal_prs_async_channel_init_t prs_disp_backlight = {
  .channel = BKL_TIMER_PRS,
#if DISP_BACKLIGHT_ACTIVE_LEVEL
  .logic = SL_HAL_PRS_LOGIC_ZERO,
#else
  .logic = SL_HAL_PRS_LOGIC_ONE,
#endif
  .producer_signal = SL_HAL_PRS_ASYNC_NONE,
  .consumer_event = SL_HAL_PRS_CONSUMER_NONE,
};
#endif

#if BKL_HAS_LETIMER
static LETIMER_TypeDef *bkl_letimer = NULL;
#endif

#if BKL_HAS_TIMER
static TIMER_TypeDef *bkl_timer = NULL;
#endif

static bool bkl_initialized = false;

static unsigned int display_brightness = 0U;
static bool timer_running = true;

static void bkl_force_output(bool active)
{
  sl_hal_prs_logic_t prs_output;

  if (active == DISP_BACKLIGHT_ACTIVE_LEVEL) {
    // Configure the GPIO output directly - effective if there is no PRS
    sl_hal_gpio_set_pin(&gpio_disp_backlight);
    prs_output = SL_HAL_PRS_LOGIC_ONE;
  } else {
    // Configure the GPIO output directly - effective if there is no PRS
    sl_hal_gpio_clear_pin(&gpio_disp_backlight);
    prs_output = SL_HAL_PRS_LOGIC_ZERO;
  }

#if defined(BKL_TIMER_PRS)
  // Configure the PRS output directly
  sl_hal_prs_async_combine_signals(BKL_TIMER_PRS, 0U, prs_output);
#endif

  if (timer_running) {
#if BKL_USE_LETIMER
#if !defined(BKL_TIMER_PRS)
    GPIO->BKL_LETIMERROUTE_CLR.ROUTEEN = BKL_LETIMER_OUT_ROUTEEN;
#endif
    sl_hal_letimer_stop(bkl_letimer);
    sl_device_peripheral_enable_bus_clock(BKL_LETIMER);
#else
#if !defined(BKL_TIMER_PRS)
    GPIO->TIMERROUTE_CLR[BKL_TIMER_IDX].ROUTEEN = GPIO_TIMER_ROUTEEN_CC0PEN;
#endif
    sl_hal_timer_stop(bkl_timer);
    sl_device_peripheral_enable_bus_clock(BKL_TIMER);
#endif

    timer_running = false;
  }
}

#if BKL_USE_LETIMER
static void bkl_apply_letimer(void)
{
  if (!timer_running) {
    sl_device_peripheral_enable_bus_clock(BKL_LETIMER);
  }

  unsigned int value = (display_brightness * BKL_LETIMER_PERIOD_TICKS) / DISP_MAX_BRIGHTNESS;
  sl_hal_letimer_set_compare(bkl_letimer, BKL_LETIMER_CHANNEL, value);

  if (!timer_running) {
    sl_hal_letimer_start(bkl_letimer);

#if defined(BKL_TIMER_PRS)
    // Configure the PRS output directly
    sl_hal_prs_async_combine_signals(BKL_TIMER_PRS, 0U, SL_HAL_PRS_LOGIC_A);
#else
    GPIO->BKL_LETIMERROUTE_SET.ROUTEEN = BKL_LETIMER_OUT_ROUTEEN;
#endif

    timer_running = true;
  }
}
#endif

#if !BKL_USE_LETIMER
static void bkl_apply_timer(void)
{
  if (!timer_running) {
    sl_device_peripheral_enable_bus_clock(BKL_TIMER);
  }

  unsigned int value = (display_brightness * BKL_TIMER_PERIOD_TICKS) / DISP_MAX_BRIGHTNESS;
  sl_hal_timer_channel_set_compare_buffer(bkl_timer, 0U, value);

  if (!timer_running) {
    sl_hal_timer_start(bkl_timer);

#if defined(BKL_TIMER_PRS)
    // Configure the PRS output directly
    sl_hal_prs_async_combine_signals(BKL_TIMER_PRS, 0U, SL_HAL_PRS_LOGIC_A);
#else
    GPIO->TIMERROUTE_SET[BKL_TIMER_IDX].ROUTEEN = GPIO_TIMER_ROUTEEN_CC0PEN;
#endif

    timer_running = true;
  }
}
#endif

bool bkl_init(void)
{
  if (bkl_initialized) {
    return true;
  }

  display_brightness = 0U;

  sl_clock_manager_enable_bus_clock(SL_BUS_CLOCK_GPIO);
  sl_clock_manager_enable_bus_clock(SL_BUS_CLOCK_PRS);

#if BKL_HAS_TIMER
  uint32_t bkl_timer_root_freq;

  sl_device_peripheral_get_clock_frequency(BKL_TIMER, &bkl_timer_root_freq);

  uint32_t prescaler = bkl_timer_root_freq / BKL_TIMER_FREQUENCY;
  uint32_t remainder = bkl_timer_root_freq % BKL_TIMER_FREQUENCY;

  if (remainder || prescaler < 1U || prescaler > 1024U) {
    return false;
  }

  sl_hal_timer_init_t timer_init = SL_HAL_TIMER_INIT_DEFAULT;
  sl_hal_timer_channel_init_t timer_cc = SL_HAL_TIMER_CHANNEL_INIT_DEFAULT;

  // Mimic the same functionality as the LETIMER does in PWM mode.
  timer_init.count_mode = SL_HAL_TIMER_MODE_DOWN;
  timer_init.prescaler = prescaler - 1U;
  timer_init.output_disable_sync = true;
  // XXX: the CC output is idle by default, the timer starts counting down
  // from the TOP. An underflow event reloads TOP to the counter register
  // and sets the output to inactive. As the counter is reduced from TOP
  // and reaches the compare value, the compare match sets the output
  // to active. When this is enabled, a Reload-Start event drives the output
  // to idle state besides loading the TOP value, providing a clean state.
  timer_init.reload_start_default = true;

  // Mimic the same functionality as the LETIMER does in PWM mode,
  // so use Compare mode instead of PWM.
  timer_cc.channel_mode = SL_HAL_TIMER_CHANNEL_MODE_COMPARE;
  timer_cc.compare_match_output_action = SL_HAL_TIMER_CHANNEL_OUTPUT_ACTION_SET;
  timer_cc.compare_underflow_output_action = SL_HAL_TIMER_CHANNEL_OUTPUT_ACTION_CLEAR;
  timer_cc.output_initial_state = false;
  timer_cc.prs_output = true;
  timer_cc.output_invert = (DISP_BACKLIGHT_ACTIVE_LEVEL == 0U);

  sl_device_peripheral_enable_bus_clock(BKL_TIMER);
  bkl_timer = sl_device_peripheral_timer_get_base_addr(BKL_TIMER);

  sl_hal_timer_reset(bkl_timer);
  sl_hal_timer_init(bkl_timer, &timer_init);
  sl_hal_timer_enable(bkl_timer);
  sl_hal_timer_set_top(bkl_timer, BKL_TIMER_PERIOD_TICKS - 1U);
  sl_hal_timer_set_counter(bkl_timer, BKL_TIMER_PERIOD_TICKS - 1U);
  sl_hal_timer_channel_init(bkl_timer, 0U, &timer_cc);
  // The compare register defines the width of the active duty - 1.
  // The value 0 means the minimum unit of 1 ticks.
  sl_hal_timer_channel_set_compare(bkl_timer, 0U, 0U);

  sl_hal_timer_disable_interrupts(bkl_timer, _TIMER_IEN_MASK);
  sl_hal_timer_clear_interrupts(bkl_timer, _TIMER_IF_MASK);

  GPIO->TIMERROUTE[BKL_TIMER_IDX].ROUTEEN = 0;

  GPIO->TIMERROUTE[BKL_TIMER_IDX].CC0ROUTE = (DISP_BACKLIGHT_PORT << _GPIO_TIMER_CC0ROUTE_PORT_SHIFT)
                                             | (DISP_BACKLIGHT_PIN << _GPIO_TIMER_CC0ROUTE_PIN_SHIFT);
#endif

#if BKL_HAS_LETIMER
  sl_hal_letimer_init_t letimer_init = SL_HAL_LETIMER_INIT_DEFAULT;

  letimer_init.prescaler = BKL_LETIMER_PRESCALER;
  letimer_init.enable_top = true;
#if BKL_LETIMER_CHANNEL == 0U
  letimer_init.underflow_output0_action = SL_HAL_LETIMER_UNDERFLOW_OUTPUT_ACTION_PWM;
  letimer_init.output0_polarity = DISP_BACKLIGHT_ACTIVE_LEVEL == 0U;
#elif BKL_LETIMER_CHANNEL == 1U
  letimer_init.underflow_output1_action = SL_HAL_LETIMER_UNDERFLOW_OUTPUT_ACTION_PWM;
  letimer_init.output1_polarity = DISP_BACKLIGHT_ACTIVE_LEVEL == 0U;
#endif

  sl_device_peripheral_enable_bus_clock(BKL_LETIMER);
  bkl_letimer = sl_device_peripheral_letimer_get_base_addr(BKL_LETIMER);

  // sl_hal_letimer_reset(bkl_letimer); <-- THIS IS COMPLETE CRAP!
  sl_hal_letimer_init(bkl_letimer, &letimer_init);
  sl_hal_letimer_enable(bkl_letimer);
  sl_hal_letimer_set_top(bkl_letimer, BKL_LETIMER_PERIOD_TICKS - 1U);
  sl_hal_letimer_set_counter(bkl_letimer, BKL_LETIMER_PERIOD_TICKS - 1U);
  // The compare register defines the width of the active duty - 1.
  // The value 0 means the minimum unit of 1 ticks.
  sl_hal_letimer_set_compare(bkl_letimer, BKL_LETIMER_CHANNEL, 0U);

  sl_hal_letimer_disable_interrupts(bkl_letimer, _LETIMER_IEN_MASK);
  sl_hal_letimer_clear_interrupts(bkl_letimer, _LETIMER_IF_MASK);

  sl_hal_letimer_wait_sync(bkl_letimer);

  GPIO->BKL_LETIMERROUTE_CLR.ROUTEEN = BKL_LETIMER_OUT_ROUTEEN;

  GPIO->BKL_LETIMERROUTE.BKL_LETIMER_OUT_ROUTE = (DISP_BACKLIGHT_PORT << _GPIO_LETIMER_OUT0ROUTE_PORT_SHIFT)
                                                 | (DISP_BACKLIGHT_PIN << _GPIO_LETIMER_OUT0ROUTE_PIN_SHIFT);

  bkl_letimer->CMD_SET = LETIMER_CMD_CLEAR | BKL_LETIMER_CLEAR_CMD;
#endif

#if defined(BKL_TIMER_PRS)
  sl_hal_prs_async_init_channel(&prs_disp_backlight);
#if BKL_USE_LETIMER
  sl_hal_prs_async_connect_channel_producer(BKL_TIMER_PRS, BKL_LETIMER_SIGNAL);
#else
  sl_hal_prs_async_connect_channel_producer(BKL_TIMER_PRS, BKL_TIMER_SIGNAL);
#endif
  sl_hal_prs_pin_output(BKL_TIMER_PRS, SL_HAL_PRS_TYPE_ASYNC, DISP_BACKLIGHT_PORT, DISP_BACKLIGHT_PIN);
#endif

  // Pretend that the timer is running for bkl_force_output() to enforce a clean state
  timer_running = true;
  bkl_force_output(false);

  sl_hal_gpio_set_pin_mode(&gpio_disp_backlight, SL_GPIO_MODE_PUSH_PULL, DISP_BACKLIGHT_ACTIVE_LEVEL == 0U);

  bkl_initialized = true;

  return true;
}

bool bkl_deinit(void)
{
  if (!bkl_initialized) {
    return true;
  }

  sl_hal_gpio_set_pin_mode(&gpio_disp_backlight, SL_GPIO_MODE_DISABLED, DISP_BACKLIGHT_ACTIVE_LEVEL == 0U);

#if BKL_HAS_LETIMER
  sl_hal_letimer_stop(bkl_letimer);
  sl_hal_letimer_disable(bkl_letimer);
  bkl_letimer = NULL;
  sl_device_peripheral_disable_bus_clock(BKL_LETIMER);
#endif

#if BKL_HAS_TIMER
  sl_hal_timer_stop(bkl_timer);
  sl_hal_timer_disable(bkl_timer);
  bkl_timer = NULL;
  sl_device_peripheral_disable_bus_clock(BKL_TIMER);
#endif

#if defined(BKL_TIMER_PRS)
  GPIO->PRSROUTE_CLR[0].ROUTEEN = 1U << BKL_TIMER_PRS;
  sl_hal_prs_async_connect_channel_producer(BKL_TIMER_PRS, SL_HAL_PRS_ASYNC_NONE);
#endif

  bkl_initialized = false;

  return true;
}

bool disp_get_brightness(unsigned int *brightness)
{
  if (!bkl_initialized) {
    return false;
  }

  *brightness = display_brightness;

  return true;
}

bool disp_set_brightness(unsigned int brightness)
{
  unsigned int clamped_brightness;

  if (!bkl_initialized) {
    return false;
  }

  clamped_brightness = brightness > DISP_MAX_BRIGHTNESS ? DISP_MAX_BRIGHTNESS : (uint16_t)brightness;

  if (clamped_brightness == display_brightness) {
    return true;
  }

  display_brightness = clamped_brightness;

  if (clamped_brightness == 0U) {
    bkl_force_output(false);
    display_brightness = 0U;
  } else if (clamped_brightness == DISP_MAX_BRIGHTNESS) {
    bkl_force_output(true);
  } else {
#if BKL_USE_LETIMER
    bkl_apply_letimer();
#else
    bkl_apply_timer();
#endif
  }

  return true;
}

#endif // BOARD_HAVE_BKL_TIMER
