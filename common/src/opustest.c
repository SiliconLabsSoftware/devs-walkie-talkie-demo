/***************************************************************************//**
 * @file opustest.c
 * @brief Opus encoder test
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

#include "opustest.h"

#include "system.h"
#include "common_tools.h"
#include "audiobuf.h"
#include "i2s.h"
#include "volume_control.h"
#include "opuscustomcodec.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "i2s_common_config.h"

#define CHANNELS 2

#if defined(SL_CATALOG_CLI_PRESENT) && BOARD_MODE_CLI
#include <sl_cli_handles.h>
#include <sl_cli_config.h>

static bool opustest_cli_inited = false;

static uint32_t prng_state = 0x12345678u;

static opus_int16 clamp16(int sample)
{
  if (sample > 32767) {
    return 32767;
  }
  if (sample < -32768) {
    return -32768;
  }
  return (opus_int16)sample;
}

static uint32_t prng_next(uint32_t *state)
{
  *state = *state * 1664525u + 1013904223u;
  return *state;
}

static int prng_symmetric(uint32_t *state, int amplitude)
{
  uint32_t value = prng_next(state);
  int range = amplitude * 2 + 1;
  return (int)(value % (uint32_t)range) - amplitude;
}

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

static void fill_quiet_noise(opus_int16 *pcm, size_t start, size_t end)
{
  int32_t common = 0;
  int32_t left = 0;
  int32_t right = 0;
  size_t i;

  for (i = start; i < end; ++i) {
    common = (15 * common + prng_symmetric(&prng_state, 192)) / 16;
    left = (7 * left + common + prng_symmetric(&prng_state, 96)) / 8;
    right = (7 * right + common + prng_symmetric(&prng_state, 96)) / 8;
    pcm[CHANNELS * i + 0] = clamp16((int)left);
    pcm[CHANNELS * i + 1] = clamp16((int)right);
  }
}

static void cmd_opustest(sl_cli_command_arg_t *arguments)
{
  (void)arguments;
  unsigned int i;
  int16_t *pcm;
  int16_t *encoded_buf;

  printf("Running Opus encoder test...\n");

  prng_state = 0x12345678u;
  opuscustomcodec_init(&default_opuscustom_config);

  pcm = audiobuf_alloc();
  if (!pcm) {
    printf("%s: Failed to allocate an audio buffer\n", __func__);
    goto destroy_codec;
  }

  encoded_buf = audiobuf_alloc();
  if (!encoded_buf) {
    printf("%s: Failed to allocate an audio buffer\n", __func__);
    goto free_pcm;
  }

  for (i = 0; i < 250; i++) {
    int encoded;

    fill_quiet_noise(pcm, 0, I2S_DEFAULT_BUFFER_SIZE_SPC);
    encoded = opuscustomcodec_encode(pcm, I2S_DEFAULT_BUFFER_SIZE_SPC,
                                     (unsigned char *)encoded_buf,
                                     I2S_DEFAULT_BUFFER_SIZE_SPC * I2S_CHANNELS);
    if (encoded < 0) {
      printf("Encoding error: %s\n", opus_strerror(encoded));
    } else {
      hexdump((unsigned char *)encoded_buf, encoded);
    }
  }

  audiobuf_release(encoded_buf);

  free_pcm:
  audiobuf_release(pcm);

  destroy_codec:
  opuscustomcodec_destroy();

  printf("Done.\n");
}

static const sl_cli_command_info_t sli_cmd_opustest =
  SL_CLI_COMMAND(cmd_opustest,
                 "Run Opus encoder test",
                 "",
                 { SL_CLI_ARG_END, });

static const sl_cli_command_entry_t cmdtable[] = {
  { "opustest", &sli_cmd_opustest, false, },
  { NULL, NULL, false, },
};

static sl_cli_command_group_t cmdgroup = {
  { NULL },
  false,
  cmdtable,
};

void opustest_cli_init(void)
{
  if (opustest_cli_inited) {
    return;
  }

  sl_cli_command_add_command_group(sl_cli_inst_handle, &cmdgroup);

  opustest_cli_inited = true;
}

void opustest_cli_deinit(void)
{
  if (!opustest_cli_inited) {
    return;
  }

  sl_cli_command_remove_command_group(sl_cli_inst_handle, &cmdgroup);

  opustest_cli_inited = false;
}

#endif
