/***************************************************************************//**
 * @file loopback.c
 * @brief Loopback test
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

#include "loopback.h"

#include "system.h"
#include "common_tools.h"
#include "audiobuf.h"
#include "i2s.h"
#include "volume_control.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "i2s_common_config.h"

#if defined(SL_CATALOG_CLI_PRESENT) && BOARD_MODE_CLI
#include <sl_cli_handles.h>
#include <sl_cli_config.h>
#endif

static bool loopback_started = false;

static volatile bool player_stopping = false;
extern volatile unsigned int records;
extern volatile unsigned int refills;

static void refill_cb(unsigned int ch, void *param);

static void record_cb(unsigned int ch, void *param)
{
  (void)ch;
  int16_t *buf = (int16_t *)param;

  if (player_stopping) {
    audiobuf_release(buf);
    return;
  }

  records++;

  if (!i2s_playback(buf, I2S_DEFAULT_BUFFER_SIZE_SPC, refill_cb, buf, false, false)) {
    audiobuf_release(buf);
    player_stopping = true;
    common_stop = true;
    return;
  }

  if (records == 2) {
    i2s_playback_start();
  }
}

static void refill_cb(unsigned int ch, void *param)
{
  (void)ch;
  int16_t *buf = (int16_t *)param;

  if (player_stopping) {
    audiobuf_release(buf);
    return;
  }

  refills++;

  if (!i2s_record(buf, I2S_DEFAULT_BUFFER_SIZE_SPC, record_cb, buf, false, false)) {
    audiobuf_release(buf);
    player_stopping = true;
    common_stop = true;
  }
}

void loopback_start(void)
{
  if (loopback_started) {
    return;
  }

  player_stopping = false;
  refills = 0;
  records = 0;

  for (unsigned int i = 0; i < I2S_RX_QUEUE_LENGTH; i++) {
    int16_t *buf = audiobuf_alloc();

    if (!buf) {
      goto stop_record;
    }

    if (!i2s_record(buf, I2S_DEFAULT_BUFFER_SIZE_SPC, record_cb, buf, false, false)) {
      audiobuf_release(buf);
      goto stop_record;
    }
  }

  if (i2s_record_start()) {
    loopback_started = true;
    return;
  }

  stop_record:
  player_stopping = true;

  i2s_record_stop();

  common_stop = true;
}

void loopback_stop(void)
{
  if (!loopback_started) {
    return;
  }

  player_stopping = true;

  i2s_playback_stop();
  i2s_record_stop();

  loopback_started = false;
}

#if defined(SL_CATALOG_CLI_PRESENT) && BOARD_MODE_CLI

static bool loopback_cli_inited = false;

static void loopback_mainloop(void)
{
  common_stop = false;

  common_pause_console();

  loopback_start();

  while (common_console_inactive()) {
    volume_control_check_adjustment();
  }

  loopback_stop();

  common_resume_console();

  common_stop = true;
}

static void cmd_loopback(sl_cli_command_arg_t *arguments)
{
  (void)arguments;

  printf("Running audio loopback test...\n");
  loopback_mainloop();
  printf("Stopped.\n");
}

static const sl_cli_command_info_t sli_cmd_loopback =
  SL_CLI_COMMAND(cmd_loopback,
                 "Run audio loopback test",
                 "",
                 { SL_CLI_ARG_END, });

static const sl_cli_command_entry_t cmdtable[] = {
  { "loopback", &sli_cmd_loopback, false, },
  { NULL, NULL, false, },
};

static sl_cli_command_group_t cmdgroup = {
  { NULL },
  false,
  cmdtable,
};

void loopback_cli_init(void)
{
  if (loopback_cli_inited) {
    return;
  }

  sl_cli_command_add_command_group(sl_cli_inst_handle, &cmdgroup);

  loopback_cli_inited = true;
}

void loopback_cli_deinit(void)
{
  if (!loopback_cli_inited) {
    return;
  }

  sl_cli_command_remove_command_group(sl_cli_inst_handle, &cmdgroup);

  loopback_cli_inited = false;
}

#endif
