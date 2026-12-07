/***************************************************************************//**
 * @file bcast_cli.c
 * @brief Command-line interface for broadcast transmitter and receiver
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

#include "bcast_cli.h"

#if defined(SL_CATALOG_CLI_PRESENT) && BOARD_MODE_CLI

#include "common_tools.h"
#include "bcast_transmitter.h"
#include "bcast_receiver.h"

#include <sl_cli_handles.h>
#include <sl_cli_config.h>

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <inttypes.h>

static bool bcast_cli_inited = false;

static void cmd_bcast_tone(sl_cli_command_arg_t *arguments)
{
  (void)arguments;

  printf("Transmitting audio tone...\n");
  tone_transmitter_mainloop();
  printf("Stopped.\n");
}

static void cmd_bcast_tx(sl_cli_command_arg_t *arguments)
{
  (void)arguments;

  printf("Transmitting audio broadcast...\n");
  bcast_transmitter_mainloop();
  printf("Stopped.\n");
}

static void cmd_bcast_rx(sl_cli_command_arg_t *arguments)
{
  (void)arguments;

  printf("Receiving audio broadcast...\n");
  bcast_receiver_mainloop();
  printf("Stopped.\n");
}

static const sl_cli_command_info_t sli_cmd_bcast_tone =
  SL_CLI_COMMAND(cmd_bcast_tone,
                 "Start a tone transmission",
                 "",
                 { SL_CLI_ARG_END, });

static const sl_cli_command_info_t sli_cmd_bcast_tx =
  SL_CLI_COMMAND(cmd_bcast_tx,
                 "Start a broadcast transmission",
                 "",
                 { SL_CLI_ARG_END, });

static const sl_cli_command_info_t sli_cmd_bcast_rx =
  SL_CLI_COMMAND(cmd_bcast_rx,
                 "Start a broadcast reception",
                 "",
                 { SL_CLI_ARG_END, });

static const sl_cli_command_entry_t cmdtable_bcast[] = {
  { "tone", &sli_cmd_bcast_tone, false, },
  { "tx", &sli_cmd_bcast_tx, false, },
  { "rx", &sli_cmd_bcast_rx, false, },
  { NULL, NULL, false, },
};

static const sl_cli_command_info_t sli_cmd_bcast =
  SL_CLI_COMMAND_GROUP(&cmdtable_bcast,
                       "Audio broadcast-related commands");

static const sl_cli_command_entry_t cmdtable[] = {
  { "bcast", &sli_cmd_bcast, false, },
  { NULL, NULL, false, },
};

// NOLINTNEXTLINE(cppcoreguidelines-avoid-non-const-global-variables)
static sl_cli_command_group_t cmdgroup = {
  { NULL },
  false,
  cmdtable,
};

void bcast_cli_init(void)
{
  if (bcast_cli_inited) {
    return;
  }

  sl_cli_command_add_command_group(sl_cli_inst_handle, &cmdgroup);

  bcast_cli_inited = true;
}

void bcast_cli_deinit(void)
{
  if (!bcast_cli_inited) {
    return;
  }

  sl_cli_command_remove_command_group(sl_cli_inst_handle, &cmdgroup);

  bcast_cli_inited = false;
}

#endif
