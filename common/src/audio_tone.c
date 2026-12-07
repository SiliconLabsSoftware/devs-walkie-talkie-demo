/***************************************************************************//**
 * @file audio_tone.c
 * @brief Simple audio tone player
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

#include "audio_tone.h"

#include "system.h"
#include "common_tools.h"
#include "audiobuf.h"
#include "i2s.h"
#include "i2s_common_config.h"
#include "volume_control.h"

#if defined(SL_CATALOG_CLI_PRESENT) && BOARD_MODE_CLI
#include <sl_cli_handles.h>
#include <sl_cli_config.h>
#endif

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include <math.h>

#include "sine_table.h"

static bool audio_tone_started = false;

static volatile bool tone_stopping = false;
extern volatile unsigned int refills;
static unsigned int sample_ptr = 0;

void tone_reset(void)
{
  refills = 0;
  sample_ptr = 0;
}

void tone_fill_buffer(int16_t *buf, size_t len)
{
  while (len > 0U) {
    unsigned int frag = SINE_TABLE_SIZE - sample_ptr;

    if (frag > len) {
      frag = len;
    }

    for (unsigned int i = 0; i < frag; i++) {
      int16_t sample = sine_table[sample_ptr + i];
      *buf++ = sample;
      *buf++ = sample;
    }

    sample_ptr = (sample_ptr + frag) % SINE_TABLE_SIZE;
    len -= frag;
  }
}

static void refill_cb(unsigned int ch, void *param)
{
  (void)ch;
  int16_t *buf = (int16_t *)param;

  if (tone_stopping) {
    audiobuf_release(buf);
    return;
  }

  refills++;

  tone_fill_buffer(buf, I2S_DEFAULT_BUFFER_SIZE_SPC);

  if (!i2s_playback(buf, I2S_DEFAULT_BUFFER_SIZE_SPC, refill_cb, buf, false, false)) {
    audiobuf_release(buf);
    tone_stopping = true;
    common_stop = true;
  }
}

void tone_start(void)
{
  if (audio_tone_started) {
    return;
  }

  tone_stopping = false;
  tone_reset();

  for (unsigned int i = 0; i < I2S_TX_QUEUE_LENGTH; i++) {
    int16_t *buf = audiobuf_alloc();

    if (!buf) {
      goto stop_playback;
    }

    tone_fill_buffer(buf, I2S_DEFAULT_BUFFER_SIZE_SPC);

    if (!i2s_playback(buf, I2S_DEFAULT_BUFFER_SIZE_SPC, refill_cb, buf, false, false)) {
      audiobuf_release(buf);
      goto stop_playback;
    }
  }

  if (i2s_playback_start()) {
    audio_tone_started = true;
    return;
  }

  stop_playback:
  tone_stopping = true;
  i2s_playback_stop();

  common_stop = true;
}

void tone_stop(void)
{
  if (!audio_tone_started) {
    return;
  }

  tone_stopping = true;

  i2s_playback_stop();

  audio_tone_started = false;
}

#if defined(SL_CATALOG_CLI_PRESENT) && BOARD_MODE_CLI

static bool audio_tone_cli_inited = false;

static void tone_mainloop(void)
{
  common_stop = false;

  common_pause_console();

  tone_start();

  while (common_console_inactive()) {
    volume_control_check_adjustment();
  }

  tone_stop();

  common_resume_console();

  common_stop = true;
}

static void cmd_tone(sl_cli_command_arg_t *arguments)
{
  (void)arguments;

  printf("Playing audio tone...\n");
  tone_mainloop();
  printf("Stopped.\n");
}

static const sl_cli_command_info_t sli_cmd_tone =
  SL_CLI_COMMAND(cmd_tone,
                 "Play an audio tone",
                 "",
                 { SL_CLI_ARG_END, });

static const sl_cli_command_entry_t cmdtable[] = {
  { "tone", &sli_cmd_tone, false, },
  { NULL, NULL, false, },
};

static sl_cli_command_group_t cmdgroup = {
  { NULL },
  false,
  cmdtable,
};

void tone_cli_init(void)
{
  if (audio_tone_cli_inited) {
    return;
  }

  sl_cli_command_add_command_group(sl_cli_inst_handle, &cmdgroup);

  audio_tone_cli_inited = true;
}

void tone_cli_deinit(void)
{
  if (!audio_tone_cli_inited) {
    return;
  }

  sl_cli_command_remove_command_group(sl_cli_inst_handle, &cmdgroup);

  audio_tone_cli_inited = false;
}

#endif
