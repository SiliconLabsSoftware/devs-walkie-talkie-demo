/***************************************************************************//**
 * @file pushtotalk.c
 * @brief PTT button driver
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

#include "pushtotalk.h"
#include "board_config.h"

#if defined(SL_COMPONENT_CATALOG_PRESENT)
#include <sl_component_catalog.h>
#endif

#include "system.h"
#include "common_tools.h"
#include "transmitter.h"
#include "receiver.h"
#include "opuscustomcodec.h"

#include <sl_gpio.h>
#include <sl_hal_gpio.h>
#include <sl_simple_button_instances.h>

#if defined(SL_CATALOG_CLI_PRESENT) && BOARD_MODE_CLI
#include <sl_cli_handles.h>
#include <sl_cli_config.h>
#endif

#include "pin_config.h"

#define PUSHTOTALK_MODE_IDLE                0x00U
#define PUSHTOTALK_MODE_TRANSMIT            0x01U
#define PUSHTOTALK_MODE_RECEIVE             0x02U

static const sl_gpio_t gpio_led0 = {
  .port = LED0_PORT,
  .pin = LED0_PIN,
};

static const sl_gpio_t gpio_led1 = {
  .port = LED1_PORT,
  .pin = LED1_PIN,
};

static atomic_uint pushtotalk_state = PUSHTOTALK_MODE_IDLE;

void sl_button_on_change(const sl_button_t *handle)
{
  if (handle == &sl_button_btn0) {
    if (sl_button_get_state(handle)) {
      // just pressed: start transmission
      __atomic_store(&pushtotalk_state, PUSHTOTALK_MODE_TRANSMIT, memory_order_release);
    } else {
      // just released: start reception
      __atomic_store(&pushtotalk_state, PUSHTOTALK_MODE_RECEIVE, memory_order_release);
    }
  }
}

bool pushtotalk_transmitter_started(void)
{
  unsigned int expected_state = PUSHTOTALK_MODE_TRANSMIT;

  return __atomic_compare_exchange(&pushtotalk_state, &expected_state, PUSHTOTALK_MODE_IDLE, false,
                                   memory_order_acq_rel, memory_order_acquire);
}

bool pushtotalk_receiver_started(void)
{
  unsigned int expected_state = PUSHTOTALK_MODE_RECEIVE;

  return __atomic_compare_exchange(&pushtotalk_state, &expected_state, PUSHTOTALK_MODE_IDLE, false,
                                   memory_order_acq_rel, memory_order_acquire);
}

void pushtotalk_toggle_led0(void)
{
  sl_hal_gpio_toggle_pin(&gpio_led0);
}

void pushtotalk_toggle_led1(void)
{
  sl_hal_gpio_toggle_pin(&gpio_led1);
}

void pushtotalk_process(void)
{
  slsr_radio_process();
  transmitter_process();
  receiver_process();
}

#if defined(SL_CATALOG_CLI_PRESENT) && BOARD_MODE_CLI

static void pushtotalk_mainloop(void)
{
  opuscustomcodec_init(&default_opuscustom_config);

  sl_simple_button_init(&sl_button_btn0);
  sl_button_on_change(&sl_button_btn0);

  common_stop = false;

  common_pause_console();
  while (common_console_inactive()) {
    pushtotalk_process();
  }
  common_resume_console();

  sl_simple_button_disable(&sl_button_btn0);

  __atomic_store(&pushtotalk_state, PUSHTOTALK_MODE_IDLE, memory_order_release);

  transmitter_stop();
  receiver_stop();

  slsr_radio_reset();

  real_radio_packet_sent = &dummy_radio_packet_sent;
  real_radio_packet_received = &dummy_radio_packet_received;

  opuscustomcodec_destroy();

  common_stop = true;
}

static void cmd_ptt(sl_cli_command_arg_t *arguments)
{
  (void)arguments;

  printf("Running PTT...\n");
  pushtotalk_mainloop();
  printf("PTT stopped.\n");
}

static const sl_cli_command_info_t sli_cmd_ptt =
  SL_CLI_COMMAND(cmd_ptt,
                 "Run the PTT mainloop",
                 "",
                 { SL_CLI_ARG_END, });

static const sl_cli_command_entry_t cmdtable[] = {
  { "ptt", &sli_cmd_ptt, false, },
  { NULL, NULL, false, },
};

// NOLINTNEXTLINE(cppcoreguidelines-avoid-non-const-global-variables)
static sl_cli_command_group_t cmdgroup = {
  { NULL },
  false,
  cmdtable,
};

#endif

void pushtotalk_init(void)
{
  sl_hal_gpio_set_pin_mode(&gpio_led0, SL_GPIO_MODE_PUSH_PULL, false);
  sl_hal_gpio_set_pin_mode(&gpio_led1, SL_GPIO_MODE_PUSH_PULL, false);

#if defined(SL_CATALOG_CLI_PRESENT) && BOARD_MODE_CLI
  sl_cli_command_add_command_group(sl_cli_inst_handle, &cmdgroup);
#endif
}
