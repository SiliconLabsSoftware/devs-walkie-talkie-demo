/***************************************************************************//**
 * @file rec.c
 * @brief Simple recorder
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

#include "rec.h"

#include "system.h"
#include "common_tools.h"
#include "audiobuf.h"
#include "i2s.h"
#include "lqueue.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "i2s_common_config.h"

#if defined(SL_CATALOG_CLI_PRESENT) && BOARD_MODE_CLI
#include <sl_cli_handles.h>
#include <sl_cli_config.h>
#endif

static bool rec_started = false;

static volatile bool rec_stopping = false;
extern volatile unsigned int records;

static DECLARE_LQUEUE(completed_buffers, I2S_RX_QUEUE_LENGTH);

static void record_cb(unsigned int ch, void *param)
{
  (void)ch;
  int16_t *buf = (int16_t *)param;

  if (rec_stopping) {
    audiobuf_release(buf);
    return;
  }

  records++;

  if (!lqueue_push(&completed_buffers, buf, false)) {
    audiobuf_release(buf);
    rec_stopping = true;
    common_stop = true;
  }
}

void rec_start(void)
{
  if (rec_started) {
    return;
  }

  rec_stopping = false;
  records = 0;

  lqueue_init(&completed_buffers);

  for (unsigned int i = 0; i < I2S_RX_QUEUE_LENGTH; i++) {
    int16_t *buf = audiobuf_alloc();

    if (!buf) {
      goto stop_recording;
    }

    if (!i2s_record(buf, I2S_DEFAULT_BUFFER_SIZE_SPC, record_cb, buf, false, false)) {
      audiobuf_release(buf);
      goto stop_recording;
    }
  }

  if (i2s_record_start()) {
    rec_started = true;
    return;
  }

  stop_recording:
  rec_stopping = true;
  i2s_record_stop();

  common_stop = true;
}

void rec_stop(void)
{
  if (!rec_started) {
    return;
  }

  rec_stopping = true;

  i2s_record_stop();

  int16_t *buf;

  while ((buf = lqueue_pop(&completed_buffers, false))) {
    audiobuf_release(buf);
  }

  rec_started = false;
}

void rec_process(void)
{
  int16_t *buf;

  if (rec_stopping || !rec_started) {
    return;
  }

  while ((buf = lqueue_pop(&completed_buffers, false))) {
    for (unsigned int i = 0; i < I2S_DEFAULT_BUFFER_SIZE_SPC * I2S_CHANNELS; i++) {
      printf(" %04x", (unsigned int)(uint16_t)buf[i]);

      if ((i & 15U) == 15U) {
        printf("\n");
      }
    }
    printf("\n");

    audiobuf_release(buf);
  }
}

#if defined(SL_CATALOG_CLI_PRESENT) && BOARD_MODE_CLI

static bool rec_cli_inited = false;

static void rec_mainloop(void)
{
  common_stop = false;

  common_pause_console();

  rec_start();

  while (common_console_inactive()) {
    rec_process();
  }

  rec_stop();

  common_resume_console();

  common_stop = true;
}

static void cmd_rec(sl_cli_command_arg_t *arguments)
{
  (void)arguments;

  printf("Running audio recorder...\n");
  rec_mainloop();
  printf("Stopped.\n");
}

static const sl_cli_command_info_t sli_cmd_rec =
  SL_CLI_COMMAND(cmd_rec,
                 "Run audio recorder",
                 "",
                 { SL_CLI_ARG_END, });

static const sl_cli_command_entry_t cmdtable[] = {
  { "rec", &sli_cmd_rec, false, },
  { NULL, NULL, false, },
};

static sl_cli_command_group_t cmdgroup = {
  { NULL },
  false,
  cmdtable,
};

void rec_cli_init(void)
{
  if (rec_cli_inited) {
    return;
  }

  sl_cli_command_add_command_group(sl_cli_inst_handle, &cmdgroup);

  rec_cli_inited = true;
}

void rec_cli_deinit(void)
{
  if (!rec_cli_inited) {
    return;
  }

  sl_cli_command_remove_command_group(sl_cli_inst_handle, &cmdgroup);

  rec_cli_inited = false;
}

#endif
