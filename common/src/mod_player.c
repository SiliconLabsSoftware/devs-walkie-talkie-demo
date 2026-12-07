/***************************************************************************//**
 * @file mod_player.c
 * @brief Mod player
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

#include "mod_player.h"

#include "system.h"
#include "common_tools.h"

#include "hxcmod.h"
#include "audiobuf.h"
#include "i2s.h"
#include "volume_control.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "i2s_common_config.h"

#include "embedded_resources.h"

#if defined(SL_CATALOG_CLI_PRESENT) && BOARD_MODE_CLI
#include <sl_cli_handles.h>
#include <sl_cli_config.h>
#endif

static bool mod_player_started = false;

static hxc_modcontext_t modctx;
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

  hxcmod_fillbuffer(&modctx, buf, I2S_DEFAULT_BUFFER_SIZE_SPC, NULL);

  if (!i2s_playback(buf, I2S_DEFAULT_BUFFER_SIZE_SPC, refill_cb, buf, false, false)) {
    audiobuf_release(buf);
    player_stopping = true;
    common_stop = true;
  }
}

void mod_player_start(void)
{
  if (mod_player_started) {
    return;
  }

  player_stopping = false;
  refills = 0;

  hxcmod_init(&modctx);
  hxcmod_setcfg(&modctx, I2S_SAMPLE_RATE, 1, 1);
  hxcmod_load(&modctx, (void *)(uintptr_t)RESOURCE_PTR(mod_file), (int)RESOURCE_SIZE(mod_file));

  for (unsigned int i = 0; i < I2S_TX_QUEUE_LENGTH; i++) {
    int16_t *buf = audiobuf_alloc();
    if (!buf) {
      goto stop_playback;
    }

    hxcmod_fillbuffer(&modctx, buf, I2S_DEFAULT_BUFFER_SIZE_SPC, NULL);

    if (!i2s_playback(buf, I2S_DEFAULT_BUFFER_SIZE_SPC, refill_cb, buf, false, false)) {
      audiobuf_release(buf);
      goto stop_playback;
    }
  }

  if (i2s_playback_start()) {
    mod_player_started = true;
    return;
  }

  stop_playback:
  player_stopping = true;
  i2s_playback_stop();

  hxcmod_unload(&modctx);

  common_stop = true;
}

void mod_player_stop(void)
{
  if (!mod_player_started) {
    return;
  }

  player_stopping = true;

  i2s_playback_stop();

  hxcmod_unload(&modctx);

  mod_player_started = false;
}

#if defined(SL_CATALOG_CLI_PRESENT) && BOARD_MODE_CLI

static bool mod_player_cli_inited = false;

static void mod_player_mainloop(void)
{
  common_stop = false;

  common_pause_console();

  mod_player_start();

  while (common_console_inactive()) {
    volume_control_check_adjustment();
  }

  mod_player_stop();

  common_resume_console();

  common_stop = true;
}

static void cmd_mod_play(sl_cli_command_arg_t *arguments)
{
  (void)arguments;

  printf("Playing mod file...\n");
  mod_player_mainloop();
  printf("Stopped.\n");
}

static const sl_cli_command_info_t sli_cmd_mod_play =
  SL_CLI_COMMAND(cmd_mod_play,
                 "Play a mod file",
                 "",
                 { SL_CLI_ARG_END, });

static const sl_cli_command_entry_t cmdtable[] = {
  { "mod", &sli_cmd_mod_play, false, },
  { NULL, NULL, false, },
};

static sl_cli_command_group_t cmdgroup = {
  { NULL },
  false,
  cmdtable,
};

void mod_player_cli_init(void)
{
  if (mod_player_cli_inited) {
    return;
  }

  sl_cli_command_add_command_group(sl_cli_inst_handle, &cmdgroup);

  mod_player_cli_inited = true;
}

void mod_player_cli_deinit(void)
{
  if (!mod_player_cli_inited) {
    return;
  }

  sl_cli_command_remove_command_group(sl_cli_inst_handle, &cmdgroup);

  mod_player_cli_inited = false;
}

#endif
