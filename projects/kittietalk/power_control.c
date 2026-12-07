/***************************************************************************//**
 * @file power_control.c
 * @brief Power control implementation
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

#include "power_control.h"
#include "board_config.h"

#if defined(SL_COMPONENT_CATALOG_PRESENT)
#include <sl_component_catalog.h>
#endif

#include "btn.h"
#include "system.h"
#include "disp.h"

#if defined(SL_CATALOG_CLI_PRESENT) && BOARD_MODE_CLI
#include <sl_cli_handles.h>
#include <sl_cli_config.h>
#endif

#include <sl_clock_manager.h>
#include <sl_interrupt_manager.h>
#include <sl_gpio.h>
#include <sl_hal_gpio.h>

#include <stdio.h>

#include "pin_config.h"

/***************************************************************************//**
 * @addtogroup power_control Power control interface
 * @{
 ******************************************************************************/

// If this is enabled, the power control is prepared to handle on-off cycles
// from the superloop itself, to be compatible with configurations where the
// power is never turned off (the always-on witch is flipped w/o running from
// external power).
#define POWER_CONTROL_HANDLE_ALWAYS_ON         1U

typedef enum power_state {
  POWER_STATE_IDLE,
  POWER_STATE_SWITCHING,
} power_state_t;

static const sl_gpio_t gpio_power_hold = {
  .port = POWER_PWR_PORT,
  .pin = POWER_PWR_PIN,
};

static volatile bool power_hold = false;
static atomic_uint __power_state = POWER_STATE_IDLE;

static void power_button_cb(void *ctx, uint32_t when, btn_event_t event);

static BTN_DECLARE_LONGPRESS(btn_power, POWER_BUTTON_PORT, POWER_BUTTON_PIN, 7, BTN_FLAGS_ACTIVE_LOW | BTN_FLAGS_REPORT_INITIAL_PRESSED | BTN_FLAGS_FORCE_EXTI | BTN_FLAGS_WAKEUP_EM2 | BTN_FLAGS_WAKEUP_EM4, 50U, 5000U, 250U, power_button_cb, NULL);

static bool power_control_initialized = false;

static void power_button_cb(void *ctx, uint32_t when, btn_event_t event)
{
  (void)ctx;
  (void)when;
  (void)event;

  if (event == BTN_EVENT_HOLD) {
    __atomic_store(&__power_state, POWER_STATE_SWITCHING, memory_order_release);
  }
}

void power_state_wait_power_on(void)
{
  if (!power_control_initialized) {
    return;
  }

  for (;; ) {
    unsigned int power_state;

    power_state = __atomic_exchange(&__power_state, POWER_STATE_IDLE, memory_order_acq_rel);

    if (power_state == POWER_STATE_SWITCHING) {
      printf("Powering ON...\n");

      power_hold = true;
      sl_hal_gpio_set_pin(&gpio_power_hold);

      printf("Ready.\n");

      break;
    }
  }
}

void power_state_check(void)
{
  if (!power_control_initialized) {
    return;
  }

  do {
    unsigned int power_state;

    power_state = __atomic_exchange(&__power_state, POWER_STATE_IDLE, memory_order_acq_rel);

#if POWER_CONTROL_HANDLE_ALWAYS_ON
    if (power_hold) {
      if (power_state == POWER_STATE_SWITCHING) {
        printf("Powering OFF...\n");
        disp_set_brightness(0U);
        while (btn_get_pressed(&btn_power)) {
          // polling
        }

        power_hold = false;
        sl_hal_gpio_clear_pin(&gpio_power_hold);

        // The board shall power off immediately if battery powered.
        printf("Bye.\n");
      }

      // Accept a powered-on state as valid.
      // Superloop polling continues to monitor power-off events.
      break;
    }
#endif

    if (power_state == POWER_STATE_SWITCHING) {
      printf("Powering ON...\n");

      power_hold = true;
      sl_hal_gpio_set_pin(&gpio_power_hold);

      disp_set_brightness(DISP_DEFAULT_BRIGHTNESS);
      printf("Ready.\n");

      break;
    }
  } while (POWER_CONTROL_HANDLE_ALWAYS_ON);
}

#if defined(SL_CATALOG_CLI_PRESENT) && BOARD_MODE_CLI

static void cmd_reset(sl_cli_command_arg_t *arguments)
{
  (void)arguments;

  printf("Resetting...\n");
  sl_interrupt_manager_reset_system();

  for (;; ) {
    __WFI();
  }
}

static const sl_cli_command_info_t sli_cmd_reset =
  SL_CLI_COMMAND(cmd_reset,
                 "Reset the device",
                 "",
                 { SL_CLI_ARG_END, });

static const sl_cli_command_entry_t cmdtable[] = {
  { "reset", &sli_cmd_reset, false, },
  { NULL, NULL, false, },
};

// NOLINTNEXTLINE(cppcoreguidelines-avoid-non-const-global-variables)
static sl_cli_command_group_t cmdgroup = {
  { NULL },
  false,
  cmdtable,
};

#endif

bool power_control_init(void)
{
  if (power_control_initialized) {
    return true;
  }

  sl_clock_manager_enable_bus_clock(SL_BUS_CLOCK_GPIO);
  sl_clock_manager_enable_bus_clock(SL_BUS_CLOCK_PRS);

  sl_hal_gpio_set_pin_mode(&gpio_power_hold, SL_GPIO_MODE_PUSH_PULL, 0U);

  if (!btn_init_button(&btn_power)) {
    printf("%s: Failed to initialize power button\n", __func__);

    goto error;
  }

#if defined(SL_CATALOG_CLI_PRESENT) && BOARD_MODE_CLI
  sl_cli_command_add_command_group(sl_cli_inst_handle, &cmdgroup);
#endif

  power_control_initialized = true;

  return true;

  error:
  sl_hal_gpio_set_pin_mode(&gpio_power_hold, SL_GPIO_MODE_DISABLED, 0U);

  return false;
}

bool power_control_deinit(void)
{
  if (!power_control_initialized) {
    return true;
  }

#if defined(SL_CATALOG_CLI_PRESENT) && BOARD_MODE_CLI
  sl_cli_command_remove_command_group(sl_cli_inst_handle, &cmdgroup);
#endif

  btn_deinit_button(&btn_power);

  power_control_initialized = false;

  return true;
}

/** @} (end addtogroup power_control) */
