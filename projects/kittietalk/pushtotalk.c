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
#include "btn.h"
#include "volume_control.h"

#include <sl_gpio.h>
#include <sl_hal_gpio.h>

#if defined(SL_CATALOG_CLI_PRESENT) && BOARD_MODE_CLI
#include <sl_cli_handles.h>
#include <sl_cli_config.h>
#endif

#include <stdio.h>

#include "pin_config.h"

#define PUSHTOTALK_MODE_IDLE                0x00U
#define PUSHTOTALK_MODE_TRANSMIT            0x01U
#define PUSHTOTALK_MODE_RECEIVE             0x02U

static atomic_uint pushtotalk_state = PUSHTOTALK_MODE_RECEIVE;

static void ptt_cb(void *ctx, uint32_t when, btn_event_t event)
{
  (void)ctx;
  (void)when;

  if (event == BTN_EVENT_PRESS) {
    __atomic_store(&pushtotalk_state, PUSHTOTALK_MODE_TRANSMIT, memory_order_release);
  } else {
    __atomic_store(&pushtotalk_state, PUSHTOTALK_MODE_RECEIVE, memory_order_release);
  }
}

BTN_DECLARE_SIMPLE(btn_ptt, PUSH_TALK_PORT, PUSH_TALK_PIN, 3, BTN_FLAGS_REPORT_INITIAL_PRESSED | BTN_FLAGS_PULL_TO_IDLE | BTN_FLAGS_ACTIVE_LOW | BTN_FLAGS_FORCE_EXTI | BTN_FLAGS_WAKEUP_EM2 | BTN_FLAGS_WAKEUP_EM4, 50U, 0U, ptt_cb, NULL);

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
}

void pushtotalk_toggle_led1(void)
{
}

void pushtotalk_process(void)
{
  slsr_radio_process();
  transmitter_process();
  receiver_process();
}

static bool pushtotalk_inited = false;

#if defined(SL_CATALOG_CLI_PRESENT) && BOARD_MODE_CLI

static void pushtotalk_mainloop(void)
{
  opuscustomcodec_init(&default_opuscustom_config);

  // INIT

  common_stop = false;

  __atomic_store(&pushtotalk_state, PUSHTOTALK_MODE_RECEIVE, memory_order_release);

  common_pause_console();
  while (common_console_inactive()) {
    pushtotalk_process();
    // This is not part of pushtotalk_process() as it presents in the superloop unconditionally.
    volume_control_check_adjustment();
  }
  common_resume_console();

  // DISABLE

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
  if (pushtotalk_inited) {
    return;
  }

  __atomic_store(&pushtotalk_state, PUSHTOTALK_MODE_RECEIVE, memory_order_release);

  if (!btn_init_button(&btn_ptt)) {
    printf("Failed to initialize PTT button\n");
  }

#if !BOARD_MODE_CLI
  opuscustomcodec_init(&default_opuscustom_config);
#endif

#if defined(SL_CATALOG_CLI_PRESENT) && BOARD_MODE_CLI
  sl_cli_command_add_command_group(sl_cli_inst_handle, &cmdgroup);
#endif

  pushtotalk_inited = true;
}

void pushtotalk_deinit(void)
{
  if (!pushtotalk_inited) {
    return;
  }

#if defined(SL_CATALOG_CLI_PRESENT) && BOARD_MODE_CLI
  sl_cli_command_remove_command_group(sl_cli_inst_handle, &cmdgroup);
#endif

#if !BOARD_MODE_CLI
  opuscustomcodec_destroy();
#endif

  btn_deinit_button(&btn_ptt);

  __atomic_store(&pushtotalk_state, PUSHTOTALK_MODE_IDLE, memory_order_release);

  pushtotalk_inited = false;
}
