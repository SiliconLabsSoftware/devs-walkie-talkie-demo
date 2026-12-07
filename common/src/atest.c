/***************************************************************************//**
 * @file atest.c
 * @brief Audio test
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

#include "atest.h"

#include "system.h"
#include "common_tools.h"
#include "audiobuf.h"

#include "i2s.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "i2s_common_config.h"

#if defined(SL_CATALOG_CLI_PRESENT) && BOARD_MODE_CLI
#include <sl_cli_handles.h>
#include <sl_cli_config.h>
#endif

static bool atest_started = false;

static volatile bool player_stopping = false;
extern volatile unsigned int refills;

static void refill_cb(unsigned int ch, void *param)
{
  (void)ch;
  int16_t *buf = (int16_t *)param;

  if (player_stopping) {
    audiobuf_release(buf);
    return;
  }

  refills++;

  if (!i2s_playback(buf, I2S_DEFAULT_BUFFER_SIZE_SPC, refill_cb, buf, false, false)) {
    audiobuf_release(buf);
    player_stopping = true;
    common_stop = true;
  }
}

void atest_start(void)
{
  if (atest_started) {
    return;
  }

  player_stopping = false;
  refills = 0;

  for (unsigned int i = 0; i < I2S_TX_QUEUE_LENGTH; i++) {
    int16_t *buf = audiobuf_alloc();

    if (!buf) {
      goto stop_playback;
    }

    for (unsigned int j = 0; j < I2S_DEFAULT_BUFFER_SIZE_SPC; j++) {
      buf[j * 2] = (int16_t)0xB3C3U;
      buf[j * 2 + 1] = (int16_t)0x4C3CU;
    }

    if (!i2s_playback(buf, I2S_DEFAULT_BUFFER_SIZE_SPC, refill_cb, buf, false, false)) {
      audiobuf_release(buf);
      goto stop_playback;
    }
  }

  if (i2s_playback_start()) {
    atest_started = true;
    return;
  }

  stop_playback:
  player_stopping = true;
  i2s_playback_stop();

  common_stop = true;
}

void atest_stop(void)
{
  if (!atest_started) {
    return;
  }

  player_stopping = true;

  i2s_playback_stop();

  atest_started = false;
}

#if defined(SL_CATALOG_CLI_PRESENT) && BOARD_MODE_CLI

static bool atest_cli_inited = false;

static void atest_mainloop(void)
{
  common_stop = false;

  common_pause_console();

  atest_start();

  while (common_console_inactive()) {
    // nothing to do
  }

  atest_stop();

  common_resume_console();

  common_stop = true;
}

static void cmd_atest(sl_cli_command_arg_t *arguments)
{
  (void)arguments;

  printf("Playing audio test...\n");
  atest_mainloop();
  printf("Stopped.\n");
}

static const sl_cli_command_info_t sli_cmd_atest =
  SL_CLI_COMMAND(cmd_atest,
                 "Play an audio test",
                 "",
                 { SL_CLI_ARG_END, });

static const sl_cli_command_entry_t cmdtable[] = {
  { "atest", &sli_cmd_atest, false, },
  { NULL, NULL, false, },
};

static sl_cli_command_group_t cmdgroup = {
  { NULL },
  false,
  cmdtable,
};

void atest_cli_init(void)
{
  if (atest_cli_inited) {
    return;
  }

  sl_cli_command_add_command_group(sl_cli_inst_handle, &cmdgroup);

  atest_cli_inited = true;
}

void atest_cli_deinit(void)
{
  if (!atest_cli_inited) {
    return;
  }

  sl_cli_command_remove_command_group(sl_cli_inst_handle, &cmdgroup);

  atest_cli_inited = false;
}

#endif
