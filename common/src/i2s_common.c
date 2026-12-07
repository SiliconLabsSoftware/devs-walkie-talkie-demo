/***************************************************************************//**
 * @file i2s_common.c
 * @brief Generic I2S-related functions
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

#include "i2s_common.h"
#include "i2s.h"

#include "i2s_common_config.h"

static int16_t i2s_test_sbuf[I2S_DEFAULT_BUFFER_SIZE_SPC * I2S_CHANNELS];

static void i2s_submit_sbuf(unsigned int ch, void *param);

static void i2s_submit_sbuf(unsigned int ch, void *param)
{
  (void)ch;
  (void)param;

  i2s_playback(i2s_test_sbuf, I2S_DEFAULT_BUFFER_SIZE_SPC, i2s_submit_sbuf, NULL, false, false);
}

void i2s_test_playback(void)
{
  unsigned int i;

  for (i = 0; i < I2S_DEFAULT_BUFFER_SIZE_SPC; i++) {
#if I2S_CHANNELS == 1
    i2s_test_sbuf[i] = 0xBFFB; // mono
#elif I2S_CHANNELS == 2
    i2s_test_sbuf[i * 2 + 0] = 0xB273; // left
    i2s_test_sbuf[i * 2 + 1] = 0x4D8C; // right
#endif
  }

  for (i = 0; i < I2S_TX_QUEUE_LENGTH; i++) {
    i2s_playback(i2s_test_sbuf, I2S_DEFAULT_BUFFER_SIZE_SPC, i2s_submit_sbuf, NULL, false, false);
  }

  i2s_playback_start();
}
