/***************************************************************************//**
 * @file codec_loopback.c
 * @brief Codec Loopback test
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

#include "codec_loopback.h"

#include "system.h"
#include "common_tools.h"
#include "audiobuf.h"
#include "i2s.h"
#include "volume_control.h"
#include "opuscustomcodec.h"
#include "lqueue.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "i2s_common_config.h"

#if defined(SL_CATALOG_CLI_PRESENT) && BOARD_MODE_CLI
#include <sl_cli_handles.h>
#include <sl_cli_config.h>
#endif

#define PAYLOAD_FRAME_COUNT                 2000
#define PAYLOAD_FRAME_SIZE                  40

#define PLAYBACK_KEEP_AHEAD                 1
#define PLAY_COUNT_COMPLETED                1000

static bool codec_loopback_started = false;

static volatile bool player_stopping = false;
extern volatile unsigned int records;
extern volatile unsigned int refills;

static DECLARE_LQUEUE(rec_queue, I2S_RX_QUEUE_LENGTH);

static uint8_t encoded_payload[2000][PAYLOAD_FRAME_SIZE];
static uint8_t *data_ptr = encoded_payload[0];
static uint8_t *data_end_ptr;
static unsigned int play_count = 0;

static void hexdump(const uint8_t *buf, int count)
{
  int i;

  for (i = 0; i < count; i++) {
    printf(" %02x", *buf++);

#if 0
    if ((i & 15) == 15 && i < (count - 1)) {
      putchar('\n');
    }
#endif
  }

  putchar('\n');
}

static void record_cb(unsigned int ch, void *param)
{
  (void)ch;
  int16_t *buf = (int16_t *)param;

  if (player_stopping) {
    audiobuf_release(buf);
    return;
  }

  records++;

  if (!lqueue_push(&rec_queue, buf, false)) {
    audiobuf_release(buf);
    player_stopping = true;
    common_stop = true;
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

void codec_loopback_start(void)
{
  if (codec_loopback_started) {
    return;
  }

  player_stopping = false;
  refills = 0;
  records = 0;
  play_count = 0;

  data_ptr = encoded_payload[0];
  data_end_ptr = data_ptr + PAYLOAD_FRAME_COUNT * PAYLOAD_FRAME_SIZE;

  opuscustomcodec_init(&default_opuscustom_config);
  lqueue_init(&rec_queue);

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
    codec_loopback_started = true;
    return;
  }

  stop_record:
  player_stopping = true;

  i2s_record_stop();

  opuscustomcodec_destroy();

  common_stop = true;
}

void codec_loopback_stop(void)
{
  if (!codec_loopback_started) {
    return;
  }

  player_stopping = true;

  i2s_playback_stop();
  i2s_record_stop();

  int16_t *buf;
  while ((buf = lqueue_pop(&rec_queue, false))) {
    audiobuf_release(buf);
  }

  opuscustomcodec_destroy();

  data_end_ptr = data_ptr;
  data_ptr = encoded_payload[0];
  while (data_ptr < data_end_ptr) {
    hexdump(data_ptr, PAYLOAD_FRAME_SIZE);
    data_ptr += PAYLOAD_FRAME_SIZE;
  }

  codec_loopback_started = false;
}

void codec_loopback_process(void)
{
  int16_t *buf;

  if (!codec_loopback_started) {
    return;
  }

  if ((buf = lqueue_pop(&rec_queue, false))) {
    int encoded;

    encoded = opuscustomcodec_encode(buf, I2S_DEFAULT_BUFFER_SIZE_SPC,
                                     data_ptr, PAYLOAD_FRAME_SIZE);
    if (encoded == PAYLOAD_FRAME_SIZE) {
      int decoded;

      decoded = opuscustomcodec_decode(data_ptr, PAYLOAD_FRAME_SIZE, buf, I2S_DEFAULT_BUFFER_SIZE_SPC,
                                       NULL, false, false);
      if (decoded == 1) {
        if (i2s_playback(buf, I2S_DEFAULT_BUFFER_SIZE_SPC, refill_cb, buf, false, false)) {
          if (likely(play_count == PLAY_COUNT_COMPLETED)) {
            if (unlikely(!i2s_is_playing())) {
              // trigger a forced start
              play_count--;
            }
          }

          if (unlikely(play_count < PLAYBACK_KEEP_AHEAD)) {
            play_count++;
          } else if (likely(play_count < PLAY_COUNT_COMPLETED)) {
            i2s_playback_start();

            play_count = PLAY_COUNT_COMPLETED;
          }
        } else {
          audiobuf_release(buf);
          common_stop = true;
        }
      } else {
        printf("The decoder returned %d\n", decoded);

        audiobuf_release(buf);
        common_stop = true;
      }

      data_ptr += PAYLOAD_FRAME_SIZE;
      if (data_ptr >= data_end_ptr) {
        printf("Buffer full.\n");

        common_stop = true;
      }
    } else {
      printf("The encoder returned %d\n", encoded);

      audiobuf_release(buf);
      common_stop = true;
    }
  }
}

#if defined(SL_CATALOG_CLI_PRESENT) && BOARD_MODE_CLI

static bool codec_loopback_cli_inited = false;

static void codec_loopback_mainloop(void)
{
  common_stop = false;

  common_pause_console();

  codec_loopback_start();

  while (common_console_inactive()) {
    codec_loopback_process();
    volume_control_check_adjustment();
  }

  codec_loopback_stop();

  common_resume_console();

  common_stop = true;
}

static void cmd_cloopbk(sl_cli_command_arg_t *arguments)
{
  (void)arguments;

  printf("Running audio loopback test...\n");
  codec_loopback_mainloop();
  printf("Stopped.\n");
}

static const sl_cli_command_info_t sli_cmd_cloopbk =
  SL_CLI_COMMAND(cmd_cloopbk,
                 "Run codec loopback test",
                 "",
                 { SL_CLI_ARG_END, });

static const sl_cli_command_entry_t cmdtable[] = {
  { "cloopbk", &sli_cmd_cloopbk, false, },
  { NULL, NULL, false, },
};

static sl_cli_command_group_t cmdgroup = {
  { NULL },
  false,
  cmdtable,
};

void codec_loopback_cli_init(void)
{
  if (codec_loopback_cli_inited) {
    return;
  }

  sl_cli_command_add_command_group(sl_cli_inst_handle, &cmdgroup);

  codec_loopback_cli_inited = true;
}

void codec_loopback_cli_deinit(void)
{
  if (!codec_loopback_cli_inited) {
    return;
  }

  sl_cli_command_remove_command_group(sl_cli_inst_handle, &cmdgroup);

  codec_loopback_cli_inited = false;
}

#endif
