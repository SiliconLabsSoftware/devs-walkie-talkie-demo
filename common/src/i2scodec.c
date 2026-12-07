/***************************************************************************//**
 * @file i2scodec.c
 * @brief Shared I2S codec tables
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

 #include "i2scodec.h"
 #include "board_config.h"

#if BOARD_HAVE_TAS2505 || BOARD_HAVE_MAX9867

const char * const i2scodec_mixer_source_names[CODEC_SOURCE__COUNT] = {
  [CODEC_SOURCE_DISABLED] = "Off",
  [CODEC_SOURCE_LINE_IN] = "Line",
  [CODEC_SOURCE_ANALOG_MIC] = "Analog Mic",
  [CODEC_SOURCE_LINE_IN_ANALOG_MIC] = "Line + Analog Mic",
  [CODEC_SOURCE_DIGITAL_MIC] = "Digital Mic",
};

#else

bool i2scodec_init(unsigned int mclk_freq, unsigned int bclk_freq, unsigned int lrclk_freq,
                   bool leader)
{
  (void)mclk_freq;
  (void)bclk_freq;
  (void)lrclk_freq;
  (void)leader;

  return true;
}

bool i2scodec_deinit(void)
{
  return true;
}

#endif
