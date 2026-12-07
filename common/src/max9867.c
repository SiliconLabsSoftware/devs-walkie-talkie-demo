/***************************************************************************//**
 * @file max9867.c
 * @brief Driver for MAX9867 external I2S codec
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

#include "board_config.h"

#if BOARD_HAVE_MAX9867

#include "i2scodec.h"
#include "max9867.h"

#include "system.h"

#include <sl_i2cspm.h>

#include <sl_i2cspm_instances.h>

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <inttypes.h>

#include "i2scodec_config.h"

#ifndef BITS_PER_BYTE
#define BITS_PER_BYTE                       8U
#endif

#define PDM_CLK_LIMIT                       2048000U
#define NI_DIVIDER_MAX                      32767U

#define MAX9867_dB_to_cB                    10

static const char * const max9867_reg_names[MAX9867_REG_POWER + 1] = {
  /* 0x00 */ "STATUS",
  /* 0x01 */ "JACKSENSE",
  /* 0x02 */ "AUXH",
  /* 0x03 */ "AUXL",
  /* 0x04 */ "INTREN",
  /* 0x05 */ "SYSCLK",
  /* 0x06 */ "AUDIOCLKH",
  /* 0x07 */ "AUDIOCLKL",
  /* 0x08 */ "INTF0",
  /* 0x09 */ "INTF1",
  /* 0x0A */ "FILT",
  /* 0x0B */ "LEVEL0",
  /* 0x0C */ "LEVEL1",
  /* 0x0D */ "LEVEL2",
  /* 0x0E */ "LEVEL3",
  /* 0x0F */ "LEVEL4",
  /* 0x10 */ "LEVEL5",
  /* 0x11 */ "LEVEL6",
  /* 0x12 */ "LEVEL7",
  /* 0x13 */ "LEVEL8",
  /* 0x14 */ "CFG0",
  /* 0x15 */ "CFG1",
  /* 0x16 */ "CFG2",
  /* 0x17 */ "POWER",
};

// The position already includes MAX9867_MASTER_VOLUME_OFFSET_cB
#define MAX9867_MASTER_VOLUME_0dB_POS       37U

static const int16_t max9867_master_volume_table[MAX9867_MASTER_VOLUME_LOWEST_CODE + 1] = {
  -840, -820, -780, -740, -700, -660, -620, -580, -540, -500, -460, -420, -380, -340, -300,
  -260, -220, -200, -180, -160, -140, -120, -100, -80, -60, -50, -40, -30, -20, -10,
  0, 10, 20, 30, 35, 40, 45, 50, 55, 60,
};

static const int16_t max9867_line_volume_table[MAX9867_LINE_INPUT_VOLUME_LOWEST_CODE + 1] = {
  -60, -40, -20, 0, 20, 40, 60, 80, 100, 120, 140, 160, 180, 200, 220, 240,
};

static const int8_t max9867_adc_volume_table[MAX9867_ADC_VOLUME_LOWEST_CODE + 1] = {
  -120, -110, -100, -90, -80, -70, -60, -50, -40, -30, -20, -10, 0, 10, 20, 30,
};

static bool i2scodec_inited = false;

static uint8_t left_mic_reg;
static uint8_t right_mic_reg;
static uint8_t left_volume_index = MAX9867_MASTER_VOLUME_0dB_POS;
static uint8_t right_volume_index = MAX9867_MASTER_VOLUME_0dB_POS;
static bool left_volume_muted = true;
static bool right_volume_muted = true;

static bool max9867_write_reg(uint8_t reg, uint8_t value)
{
  I2C_TransferReturn_TypeDef ret;
  I2C_TransferSeq_TypeDef seq = {
    .addr = MAX9867_DEV_ADDR << 1U,
      .flags = I2C_FLAG_WRITE_WRITE,
      .buf = {
      { .data = &reg, .len = sizeof(uint8_t), },
      { .data = &value, .len = sizeof(uint8_t), },
      },
  };

  if (reg > MAX9867_REG_POWER && reg != MAX9867_REG_REV) {
    printf("%s: Register 0x%02x is out of bounds.\n", __func__, reg);

    return false;
  }

  ret = I2CSPM_Transfer(sl_i2cspm_inst, &seq);
  if (unlikely(ret != i2cTransferDone)) {
    printf("%s: Failed to write 0x%02x to the %s register [0x%02x] (%d)\n",
           __func__, value, (reg == MAX9867_REG_REV) ? "REV" : max9867_reg_names[reg], reg, ret);

    return false;
  }

  return true;
}

static bool max9867_read_reg(uint8_t reg, uint8_t *value)
{
  I2C_TransferReturn_TypeDef ret;
  I2C_TransferSeq_TypeDef seq = {
    .addr = MAX9867_DEV_ADDR << 1U,
      .flags = I2C_FLAG_WRITE_READ,
      .buf = {
      { .data = &reg, .len = sizeof(reg), },
      { .data = value, .len = sizeof(*value), },
      },
  };

  if (reg > MAX9867_REG_POWER && reg != MAX9867_REG_REV) {
    printf("%s: Register 0x%02x is out of bounds.\n", __func__, reg);

    return false;
  }

  ret = I2CSPM_Transfer(sl_i2cspm_inst, &seq);
  if (unlikely(ret != i2cTransferDone)) {
    printf("%s: Failed to read from the %s register [0x%02x] (%d)\n",
           __func__, (reg == MAX9867_REG_REV) ? "REV" : max9867_reg_names[reg], reg, ret);

    return false;
  }

  return true;
}

bool i2scodec_get_codec_type(i2scodec_type_t *type)
{
  if (!type) {
    printf("%s: Called with invalid parameters.\n", __func__);

    return false;
  }

  *type = I2SCODEC_TYPE_MAX9867;

  return true;
}

bool i2scodec_get_capabilities(uint32_t *capabilities)
{
  if (!capabilities) {
    printf("%s: Called with invalid parameters.\n", __func__);

    return false;
  }

  *capabilities = I2SCODEC_CAP_HAS_ADC_INPUT
                  | I2SCODEC_CAP_HAS_SOURCE_MIXER
                  | I2SCODEC_CAP_HAS_SOURCE_LINE_IN
                  | I2SCODEC_CAP_HAS_SOURCE_ANALOG_MIC
                  | I2SCODEC_CAP_HAS_SOURCE_DIGITAL_MIC
                  | I2SCODEC_CAP_IS_STEREO;

  return true;
}

// NOLINTBEGIN(cppcoreguidelines-avoid-magic-numbers,readability-magic-numbers)
bool i2scodec_init(unsigned int mclk_freq, unsigned int bclk_freq, unsigned int lrclk_freq,
                   bool leader)
{
  unsigned int pclk_freq, micclk_freq;
  uint64_t ni_num, ni_divider;
  uint8_t data;

  if (i2scodec_inited) {
    return true;
  }

  if (mclk_freq < MAX9867_MCLK_FREQ_MIN || mclk_freq > MAX9867_MCLK_FREQ_MAX || !bclk_freq
      || lrclk_freq < MAX9867_LRCLK_FREQ_MIN || lrclk_freq > MAX9867_LRCLK_FREQ_MAX) {
    printf("%s: Called with invalid parameters.\n", __func__);

    return false;
  }

  left_volume_index = MAX9867_MASTER_VOLUME_0dB_POS;
  right_volume_index = MAX9867_MASTER_VOLUME_0dB_POS;
  left_volume_muted = true;
  right_volume_muted = true;

  // read the revision
  if (!max9867_read_reg(MAX9867_REG_REV, &data)) {
    return false;
  }

  if (unlikely(data != MAX9867_REV_REV)) {
    printf("%s: MAX9867 codec has not been detected, the returned revision ID is 0x%02x",
           __func__, data);

    goto error;
  } else {
    printf("%s: MAX9867 codec has been detected.\n", __func__);
  }

  // shut down for a clean start
  if (!max9867_write_reg(MAX9867_REG_POWER, 0x00)) {
    goto error;
  }

  // Configure the clocks.

  // Determine the PSCLK divider.
  if (mclk_freq > MAX9867_SYSCLK_PSCLK_DIV4_LIMIT) {
    printf("%s: The MCLK frequency of %u Hz is too large.\n", __func__, mclk_freq);

    goto error;
  } else if (mclk_freq > MAX9867_SYSCLK_PSCLK_DIV2_LIMIT) {
    data = MAX9867_SYSCLK_PSCLK(MAX9867_SYSCLK_PSCLK_DIV4);
    pclk_freq = mclk_freq / 4U;
  } else if (mclk_freq > MAX9867_SYSCLK_PSCLK_DIV1_LIMIT) {
    data = MAX9867_SYSCLK_PSCLK(MAX9867_SYSCLK_PSCLK_DIV2);
    pclk_freq = mclk_freq / 2U;
  } else {
    data = MAX9867_SYSCLK_PSCLK(MAX9867_SYSCLK_PSCLK_DIV1);
    pclk_freq = mclk_freq;
  }

  // Not using the fixed freq mode by default.
  unsigned int freq_mode = MAX9867_SYSCLK_FREQ_NORMAL;

#if MAX9867_ALLOW_FIXED_FREQ_MODE
  switch (pclk_freq) {
    case MAX9867_PCLK_FREQ_12MHz:
      switch (lrclk_freq) {
        case MAX9867_LRCLK_FREQ_8kHz:
          freq_mode = MAX9867_SYSCLK_FREQ_12MHz_8kHz_1500;
          break;
        case MAX9867_LRCLK_FREQ_16kHz:
          freq_mode = MAX9867_SYSCLK_FREQ_12MHz_16kHz_750;
          break;
        default:;
      }
      break;

    case MAX9867_PCLK_FREQ_13MHz:
      switch (lrclk_freq) {
        case MAX9867_LRCLK_FREQ_8kHz:
          freq_mode = MAX9867_SYSCLK_FREQ_13MHz_8kHz_1625;
          break;
        // Assuming that the host is going to generate a multiple of 13 MHz which is then divided down.
        // In that case, the host's divisor is going to be integer, given that the multiplier is even.
        case MAX9867_LRCLK_FREQ_16kHz:
          freq_mode = MAX9867_SYSCLK_FREQ_13MHz_16kHz_812p5;
          break;
        default:;
      }
      break;

    case MAX9867_PCLK_FREQ_16MHz:
      switch (lrclk_freq) {
        case MAX9867_LRCLK_FREQ_8kHz:
          freq_mode = MAX9867_SYSCLK_FREQ_16MHz_8kHz_2000;
          break;
        case MAX9867_LRCLK_FREQ_16kHz:
          freq_mode = MAX9867_SYSCLK_FREQ_16MHz_16kHz_1000;
          break;
        default:;
      }
      break;

    case MAX9867_PCLK_FREQ_19p2MHz:
      switch (lrclk_freq) {
        case MAX9867_LRCLK_FREQ_8kHz:
          freq_mode = MAX9867_SYSCLK_FREQ_19p2MHz_8kHz_2400;
          break;
        case MAX9867_LRCLK_FREQ_16kHz:
          freq_mode = MAX9867_SYSCLK_FREQ_19p2MHz_16kHz_1200;
          break;
        default:;
      }
      break;

    default:;
  }
#endif

  data |= MAX9867_SYSCLK_FREQ(freq_mode);

  if (!max9867_write_reg(MAX9867_REG_SYSCLK, data)) {
    goto error;
  }

// cppcheck-suppress knownConditionTrueFalse
  if (freq_mode == MAX9867_SYSCLK_FREQ_NORMAL) {
    // determine the nearest integer divider
    ni_num = (65536ULL * 96ULL * lrclk_freq);
    ni_divider = (ni_num + (pclk_freq / 2U)) / pclk_freq;
    if (ni_divider > NI_DIVIDER_MAX) {
      printf("%s: The NI divider %" PRIu64 " is too large.\n", __func__, ni_divider);

      goto error;
    }

    printf("%s: Working with a NI divider %u for %u Hz PCLK and %u Hz LRCLK.\n",
           __func__, (unsigned int)ni_divider, pclk_freq, lrclk_freq);

    if (!leader && (unsigned int)(ni_num % pclk_freq) != 0U) {
      printf("%s: The NI divider is not exact, enabling PLL for follower mode.\n", __func__);

      // ni_divider shall be odd to enable the rapid lock feature
      if ((ni_divider & 1U) == 0U) {
        uint64_t ni_floor = ni_num / pclk_freq;

        if (ni_divider > ni_floor) {
          ni_divider--;
        } else {
          ni_divider++;
        }
      }

      ni_divider |= MAX9867_AUDIOCLKH_PLL << BITS_PER_BYTE;
    }

    data = (unsigned int)ni_divider & 0xFFU;
    if (!max9867_write_reg(MAX9867_REG_AUDIOCLKL, data)) {
      goto error;
    }

    // the top bit is PLL, 0 by default, forced above to 1 for non-exact dividers
    data = (uint8_t)((unsigned int)ni_divider >> BITS_PER_BYTE);
    if (!max9867_write_reg(MAX9867_REG_AUDIOCLKH, data)) {
      goto error;
    }
  }

  if (leader) {
    data = 0x00U;
    // determine the bit clock, try in order from the highest frequency match to the lowest
    // leave multiplier options at the end
    // Assuming 12.288 MHz MCLK:
    // stereo 8000 Hz at 16-bit wide slots would require 256 KHz BCLK = PCLK / 48 = 32 * LRCLK - impossible even by underclocking
    // stereo 16000 Hz at 16-bit wide slots would require 512 KHz BCLK = PCLK / 24 = 32 * LRCLK - impossible even by underclocking
    // stereo 32000 Hz at 16-bit wide slots would require 1024 KHz BCLK = PCLK / 12 = 32 * LRCLK - impossible even by underclocking
    // stereo 48000 Hz at 16-bit wide slots would require 1536 KHz BCLK = PCLK / 8 = 32 * LRCLK - OK

    // stereo 8000 Hz at 24-bit wide slots would require 384 KHz BCLK = PCLK / 32 = 48 * LRCLK - OK
    // stereo 16000 Hz at 24-bit wide slots would require 768 KHz BCLK = PCLK / 16 = 48 * LRCLK - OK
    // stereo 32000 Hz at 24-bit wide slots would require 1536 KHz BCLK = PCLK / 8 = 48 * LRCLK - OK
    // stereo 48000 Hz at 24-bit wide slots would require 2304 KHz BCLK = PCLK / 5.333 = 48 * LRCLK - OK

    // stereo 8000 Hz at 32-bit wide slots would require 512 KHz BCLK = PCLK / 24 = 64 * LRCLK - OK
    // stereo 16000 Hz at 32-bit wide slots would require 1024 KHz BCLK = PCLK / 12 = 64 * LRCLK - OK
    // stereo 32000 Hz at 32-bit wide slots would require 2048 KHz BCLK = PCLK / 6 = 64 * LRCLK - OK
    // stereo 48000 Hz at 32-bit wide slots would require 3072 KHz BCLK = PCLK / 4 = 64 * LRCLK - OK

    // Assuming 16.384 MHz MCLK:
    // stereo 8000 Hz at 16-bit wide slots would require 256 KHz BCLK = PCLK / 64 = 32 * LRCLK - possible when PCLK=4.096 MHz
    // stereo 16000 Hz at 16-bit wide slots would require 512 KHz BCLK = PCLK / 32 = 32 * LRCLK - possible when PCLK=8.192 MHz
    // stereo 32000 Hz at 16-bit wide slots would require 1024 KHz BCLK = PCLK / 16 = 32 * LRCLK - OK
    // stereo 48000 Hz at 16-bit wide slots would require 1536 KHz BCLK = PCLK / 10.666 = 32 * LRCLK - impossible

    // TODO: how should non-exact values be treated?
    if (bclk_freq == (pclk_freq / 2U)) {
      // 6.144 MHz
      // 192 kHZ 16-bit stereo? (not supported by DAC/ADC)
      // 128 kHz 24-bit stereo? (not supported by DAC/ADC)
      // 96 kHz 32-bit stereo?  (not supported by DAC/ADC)
      data |= MAX9867_INTF1_BSEL(MAX9867_INTF1_BSEL_PCLK_DIV2);
    } else if (bclk_freq == (pclk_freq / 4U)) {
      // 3.072 MHz
      // 96 kHz 16-bit stereo? (not supported by DAC/ADC)
      // 64 kHz 24-bit stereo? (not supported by DAC/ADC)
      // 48 kHz 32-bit stereo?
      data |= MAX9867_INTF1_BSEL(MAX9867_INTF1_BSEL_PCLK_DIV4);
    } else if (bclk_freq == (pclk_freq / 8U)) {
      // 1.536 MHz
      // 48 kHz 16-bit stereo?
      // 32 kHz 24-bit stereo?
      // 24 kHz 32-bit stereo?
      data |= MAX9867_INTF1_BSEL(MAX9867_INTF1_BSEL_PCLK_DIV8);
    } else if (bclk_freq == (pclk_freq / 16U)) {
      // 768 kHz
      // 24 kHz 16-bit stereo?
      // 16 kHz 24-bit stereo?
      // 12 kHz 32-bit stereo?
      data |= MAX9867_INTF1_BSEL(MAX9867_INTF1_BSEL_PCLK_DIV16);
    } else if (bclk_freq == (lrclk_freq * 64U)) {
      // 32-bit stereo bus?
      data |= MAX9867_INTF1_BSEL(MAX9867_INTF1_BSEL_64x_LRCLK);
    } else if (bclk_freq == (lrclk_freq * 48U)) {
      // 24-bit stereo bus?
      data |= MAX9867_INTF1_BSEL(MAX9867_INTF1_BSEL_48x_LRCLK);
    } else {
      printf("%s: Cannot set BCLK frequency for leader mode.\n", __func__);

      goto error;
    }

    if (!max9867_write_reg(MAX9867_REG_INTF1, data)) {
      goto error;
    }
  }

  // request I2S mode, always drive the bus
  data = MAX9867_INTF0_DLY | MAX9867_INTF0_HIZOFF;
  // set leader mode if requested
  if (leader) {
    data |= MAX9867_INTF0_MAS;
  }

  if (!max9867_write_reg(MAX9867_REG_INTF0, data)) {
    goto error;
  }

  uint8_t filt_reg;

  if (!MAX9867_VOICE_MODE || lrclk_freq > 24000U) {
    filt_reg = MAX9867_FILT_MODE_FIR | MAX9867_FILT_AVFLT(MAX9867_FILTERS_ENABLED) | MAX9867_FILT_DVFLT(MAX9867_FILTERS_ENABLED);
  } else {
    uint8_t filt_mode = MAX9867_FILT_DISABLED;

#if MAX9867_FILTERS_ENABLED
    if (lrclk_freq == 16000U) {
      filt_mode = MAX9867_FILT_16kHz;
    } else if (lrclk_freq == 8000U) {
      filt_mode = MAX9867_FILT_8kHz;
    } else {
      filt_mode = MAX9867_FILT_8_24kHz;
    }
#endif

    filt_reg = (uint8_t)(MAX9867_FILT_MODE_IIR | MAX9867_FILT_AVFLT(filt_mode) | MAX9867_FILT_DVFLT(filt_mode));
  }

  if (!max9867_write_reg(MAX9867_REG_FILT, filt_reg)) {
    goto error;
  }

  // configure zero gain for side tone, monitor mode off
  data = MAX9867_LEVEL0_DSTS(MAX9867_LEVEL0_DSTS_NONE);

  if (!max9867_write_reg(MAX9867_REG_LEVEL0, data)) {
    goto error;
  }

  // configure zero gain for DAC, full volume, muted
  data = MAX9867_LEVEL1_DACM;

  if (!max9867_write_reg(MAX9867_REG_LEVEL1, data)) {
    goto error;
  }

  // configure zero gain for ADC
  data = MAX9867_LEVEL2_AVL(0x03U) | MAX9867_LEVEL2_AVR(0x03U);

  if (!max9867_write_reg(MAX9867_REG_LEVEL2, data)) {
    goto error;
  }

  // mute left line input, set 0 dB gain
  data = MAX9867_LEVEL3_LILM | MAX9867_LEVEL3_LIGL(0x0CU);

  if (!max9867_write_reg(MAX9867_REG_LEVEL3, data)) {
    goto error;
  }

  // mute right line input, set 0 dB gain
  data = MAX9867_LEVEL4_LIRM | MAX9867_LEVEL4_LIGR(0x0CU);

  if (!max9867_write_reg(MAX9867_REG_LEVEL4, data)) {
    goto error;
  }

  // mute left master volume, set default gain
  // (assume single-ended mode)
  data = MAX9867_LEVEL5_VOLLM | MAX9867_LEVEL5_VOLL(MAX9867_MASTER_VOLUME_INDEX_TO_CODE(left_volume_index));

  if (!max9867_write_reg(MAX9867_REG_LEVEL5, data)) {
    goto error;
  }

  // mute right master volume, set default gain
  // (assume single-ended mode)
  data = MAX9867_LEVEL6_VOLRM | MAX9867_LEVEL6_VOLR(MAX9867_MASTER_VOLUME_INDEX_TO_CODE(right_volume_index));

  if (!max9867_write_reg(MAX9867_REG_LEVEL6, data)) {
    goto error;
  }

  // disable left microphone, set 0 dB gain
  data = MAX9867_LEVEL7_PALEN(MAX9867_LEVEL7_PALEN_DISABLED) | MAX9867_LEVEL7_PGAML(0x14U);

  if (!max9867_write_reg(MAX9867_REG_LEVEL7, data)) {
    goto error;
  }

  // disable right microphone, set 0 dB gain
  data = MAX9867_LEVEL8_PAREN(MAX9867_LEVEL8_PAREN_DISABLED) | MAX9867_LEVEL8_PGAMR(0x14U);

  if (!max9867_write_reg(MAX9867_REG_LEVEL8, data)) {
    goto error;
  }

  // The microphones are initially turned off.
  // These values specify the default preamp code and PGA code, to be set on a power-on call.
  left_mic_reg = MAX9867_LEVEL7_PALEN(MAX9867_LEVEL7_PALEN_0dB) | MAX9867_LEVEL7_PGAML(0x14U);
  right_mic_reg = MAX9867_LEVEL8_PAREN(MAX9867_LEVEL8_PAREN_0dB) | MAX9867_LEVEL8_PGAMR(0x14U);

  // disable left and right mixers (using digital mic as left, none on the right)
  data = MAX9867_CFG0_MXINL(MAX9867_CFG0_MXINL_NONE) | MAX9867_CFG0_MXINR(MAX9867_CFG0_MXINR_NONE);

  if (!max9867_write_reg(MAX9867_REG_CFG0, data)) {
    goto error;
  }

  // disable left and right digital microphones, set the digital microphone clock rate
  data = 0;
  if (PDM_CLK_LIMIT < (pclk_freq / 6U)) {
    data |= MAX9867_CFG1_MICCLK(MAX9867_CFG1_MICCLK_PCLK_DIV8);
    micclk_freq = pclk_freq / 8U;
  } else {
    data |= MAX9867_CFG1_MICCLK(MAX9867_CFG1_MICCLK_PCLK_DIV6);
    micclk_freq = pclk_freq / 6U;
  }

  printf("%s: Configuring MICCLK to %u Hz.\n", __func__, micclk_freq);

  if (!max9867_write_reg(MAX9867_REG_CFG1, data)) {
    goto error;
  }

  // configure single-ended mode, enable fade, click & pop avoidance
  data = MAX9867_CFG2_DSLEW_10ms | MAX9867_CFG2_nVSEN_SLEW | MAX9867_CFG2_nZDEN_ZEROCROSS
         | MAX9867_CFG2_HPMODE(MAX9867_CFG2_HPMODE_STEREO_SINGLEENDED);

  if (!max9867_write_reg(MAX9867_REG_CFG2, data)) {
    goto error;
  }

  // disable the interrupts, do not enable SDO delay
  data = 0x00U;

  if (!max9867_write_reg(MAX9867_REG_INTREN, data)) {
    goto error;
  }

  // keep line inputs and ADCs disabled, enable both DACs
  data = MAX9867_POWER_DALEN | MAX9867_POWER_DAREN;

  if (!max9867_write_reg(MAX9867_REG_POWER, data)) {
    goto error;
  }

  // take the device out of low-power shutdown
  data |= MAX9867_POWER_nSHDN;

  if (!max9867_write_reg(MAX9867_REG_POWER, data)) {
    goto error;
  }

  // read the status register
  if (!max9867_read_reg(MAX9867_REG_STATUS, &data)) {
    goto error;
  }

  printf("%s: The value of the status register is 0x%02x.\n", __func__, (unsigned int)data);

  // read the jack sense register
  if (!max9867_read_reg(MAX9867_REG_JACKSENSE, &data)) {
    goto error;
  }

  printf("%s: The value of the Jack sense register is 0x%02x.\n", __func__, (unsigned int)data);

  i2scodec_inited = true;

  return true;

  error:
  // put the device into low-power shutdown and disable all components
  // nSHDN=0, all enable bits are 0
  max9867_write_reg(MAX9867_REG_POWER, 0x00);

  return false;
}
// NOLINTEND(cppcoreguidelines-avoid-magic-numbers,readability-magic-numbers)

bool i2scodec_deinit(void)
{
  bool ret = true;

  if (!i2scodec_inited) {
    return true;
  }

  // put the device into low-power shutdown and disable all components
  // nSHDN=0, all enable bits are 0
  if (!max9867_write_reg(MAX9867_REG_POWER, 0x00)) {
    ret = false;
  }

  i2scodec_inited = false;

  return ret;
}

bool i2scodec_set_mixer_source(i2scodec_mixer_source_t left_source, i2scodec_mixer_source_t right_source)
{
  uint8_t cfg0, cfg1;
  unsigned int mxinl, mxinr;
  uint8_t power;
  bool digmicl;
  bool digmicr;

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  if (!max9867_read_reg(MAX9867_REG_CFG0, &cfg0)) {
    return false;
  }

  if (!max9867_read_reg(MAX9867_REG_CFG1, &cfg1)) {
    return false;
  }

  if (!max9867_read_reg(MAX9867_REG_POWER, &power)) {
    return false;
  }

  mxinl = MAX9867_CFG0_MXINL_VAL((unsigned int)cfg0);
  mxinr = MAX9867_CFG0_MXINR_VAL((unsigned int)cfg0);
  digmicl = (cfg1 & MAX9867_CFG1_DIGMICL) == MAX9867_CFG1_DIGMICL;
  digmicr = (cfg1 & MAX9867_CFG1_DIGMICR) == MAX9867_CFG1_DIGMICR;

  if ((left_source == CODEC_SOURCE_ANALOG_MIC
       || left_source == CODEC_SOURCE_LINE_IN_ANALOG_MIC)
      && (right_source == CODEC_SOURCE_DIGITAL_MIC)) {
    printf("%s: The right digital source would disable the left analog microphone.\n", __func__);

    return false;
  }

  switch (left_source) {
    case CODEC_SOURCE_DISABLED:
      digmicl = false;
      mxinl = MAX9867_CFG0_MXINL_NONE;
      break;

    case CODEC_SOURCE_LINE_IN:
      digmicl = false;
      mxinl = MAX9867_CFG0_MXINL_LINE;
      break;

    case CODEC_SOURCE_ANALOG_MIC:
      digmicl = false;
      mxinl = MAX9867_CFG0_MXINL_MIC;
      break;

    case CODEC_SOURCE_LINE_IN_ANALOG_MIC:
      digmicl = false;
      mxinl = MAX9867_CFG0_MXINL_BOTH;
      break;

    case CODEC_SOURCE_DIGITAL_MIC:
      digmicl = true;
      mxinl = MAX9867_CFG0_MXINL_NONE;
      break;

    default:
      printf("%s: Called with invalid left source parameter (%d).\n", __func__, (int)left_source);

      return false;
  }

  switch (right_source) {
    case CODEC_SOURCE_DISABLED:
      digmicr = false;
      mxinr = MAX9867_CFG0_MXINR_NONE;
      break;

    case CODEC_SOURCE_LINE_IN:
      digmicr = false;
      mxinr = MAX9867_CFG0_MXINR_LINE;
      break;

    case CODEC_SOURCE_ANALOG_MIC:
      digmicr = false;
      mxinr = MAX9867_CFG0_MXINR_MIC;
      break;

    case CODEC_SOURCE_LINE_IN_ANALOG_MIC:
      digmicr = false;
      mxinr = MAX9867_CFG0_MXINR_BOTH;
      break;

    case CODEC_SOURCE_DIGITAL_MIC:
      digmicr = true;
      mxinr = MAX9867_CFG0_MXINR_NONE;
      break;

    default:
      printf("%s: Called with invalid right source parameter (%d).\n", __func__, (int)right_source);

      return false;
  }

  cfg0 = (uint8_t)(cfg0 & ~(MAX9867_CFG0_MXINL(MAX9867_CFG0_MXINL_MASK)
                            | MAX9867_CFG0_MXINR(MAX9867_CFG0_MXINR_MASK)));

  cfg0 = (uint8_t)(cfg0 | MAX9867_CFG0_MXINL(mxinl) | MAX9867_CFG0_MXINR(mxinr));

  cfg1 = (uint8_t)(cfg1 & ~(MAX9867_CFG1_DIGMICL | MAX9867_CFG1_DIGMICR));

  if (digmicl) {
    cfg1 = (uint8_t)(cfg1 | MAX9867_CFG1_DIGMICL);
  }
  if (digmicr) {
    cfg1 = (uint8_t)(cfg1 | MAX9867_CFG1_DIGMICR);
  }

  // put the device into low-power shutdown
  power = (uint8_t)(power & ~MAX9867_POWER_nSHDN);

  if (!max9867_write_reg(MAX9867_REG_POWER, power)) {
    return false;
  }

  power = (uint8_t)(power & ~(MAX9867_POWER_LNLEN | MAX9867_POWER_ADLEN | MAX9867_POWER_LNREN | MAX9867_POWER_ADREN));

  switch (mxinl) {
    case MAX9867_CFG0_MXINL_LINE:
    case MAX9867_CFG0_MXINL_BOTH:
      power = (uint8_t)(power | MAX9867_POWER_LNLEN);
    // fall-through
    case MAX9867_CFG0_MXINL_MIC:
      power = (uint8_t)(power | MAX9867_POWER_ADLEN);
    // fall-through
    default:;
  }

  if (digmicl) {
    power = (uint8_t)(power | MAX9867_POWER_ADLEN);
  }

  switch (mxinr) {
    case MAX9867_CFG0_MXINR_LINE:
    case MAX9867_CFG0_MXINR_BOTH:
      power = (uint8_t)(power | MAX9867_POWER_LNREN);
    // fall-through
    case MAX9867_CFG0_MXINR_MIC:
      power = (uint8_t)(power | MAX9867_POWER_ADREN);
    // fall-through
    default:;
  }

  if (digmicr) {
    power = (uint8_t)(power | MAX9867_POWER_ADREN);
  }

  if (power & MAX9867_POWER_ADREN) {
    power = (uint8_t)(power | MAX9867_POWER_ADLEN);
  }

  // if any of these fails, it is pointless to leave the low-power mode

  if (!max9867_write_reg(MAX9867_REG_POWER, power)) {
    return false;
  }

  if (!max9867_write_reg(MAX9867_REG_CFG0, cfg0)) {
    return false;
  }

  if (!max9867_write_reg(MAX9867_REG_CFG1, cfg1)) {
    return false;
  }

  // wake up the device from low-power shutdown
  power = (uint8_t)(power | MAX9867_POWER_nSHDN);

  if (!max9867_write_reg(MAX9867_REG_POWER, power)) {
    return false;
  }

  return true;
}

bool i2scodec_get_mixer_source(i2scodec_mixer_source_t *left_source, i2scodec_mixer_source_t *right_source)
{
  uint8_t cfg0, cfg1;
  unsigned int mxinl, mxinr;
  bool digmicl;
  bool digmicr;

  if (!left_source || !right_source) {
    printf("%s: Called with invalid parameters.\n", __func__);

    return false;
  }

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  if (!max9867_read_reg(MAX9867_REG_CFG0, &cfg0)) {
    return false;
  }

  if (!max9867_read_reg(MAX9867_REG_CFG1, &cfg1)) {
    return false;
  }

  mxinl = MAX9867_CFG0_MXINL_VAL((unsigned int)cfg0);
  mxinr = MAX9867_CFG0_MXINR_VAL((unsigned int)cfg0);
  digmicl = (cfg1 & MAX9867_CFG1_DIGMICL) == MAX9867_CFG1_DIGMICL;
  digmicr = (cfg1 & MAX9867_CFG1_DIGMICR) == MAX9867_CFG1_DIGMICR;

  if (digmicl) {
    *left_source = CODEC_SOURCE_DIGITAL_MIC;
  } else {
    switch (mxinl) {
      case MAX9867_CFG0_MXINL_NONE:
        *left_source = CODEC_SOURCE_DISABLED;
        break;

      case MAX9867_CFG0_MXINL_MIC:
        *left_source = CODEC_SOURCE_ANALOG_MIC;
        break;

      case MAX9867_CFG0_MXINL_LINE:
        *left_source = CODEC_SOURCE_LINE_IN;
        break;

      case MAX9867_CFG0_MXINL_BOTH:
        *left_source = CODEC_SOURCE_LINE_IN_ANALOG_MIC;
        break;

      default:;
    }
  }

  if (digmicr) {
    *right_source = CODEC_SOURCE_DIGITAL_MIC;
  } else {
    switch (mxinr) {
      case MAX9867_CFG0_MXINR_NONE:
        *right_source = CODEC_SOURCE_DISABLED;
        break;

      case MAX9867_CFG0_MXINR_MIC:
        *right_source = CODEC_SOURCE_ANALOG_MIC;
        break;

      case MAX9867_CFG0_MXINR_LINE:
        *right_source = CODEC_SOURCE_LINE_IN;
        break;

      case MAX9867_CFG0_MXINR_BOTH:
        *right_source = CODEC_SOURCE_LINE_IN_ANALOG_MIC;
        break;

      default:;
    }
  }

  return true;
}

static unsigned int max9867_master_volume_index_from_request(int16_t volume_cB)
{
  unsigned int volume_index = 0U;
  int32_t adjusted_volume_cB = volume_cB;

  // in non-differential output modes (as configured), there is a 5 dB volume offset
  if (adjusted_volume_cB <= (INT16_MAX - MAX9867_MASTER_VOLUME_OFFSET_cB)) {
    adjusted_volume_cB += MAX9867_MASTER_VOLUME_OFFSET_cB;
  } else {
    adjusted_volume_cB = INT16_MAX;
  }

  while ((volume_index < MAX9867_MASTER_VOLUME_LOWEST_CODE) && (adjusted_volume_cB > ((max9867_master_volume_table[volume_index] + max9867_master_volume_table[volume_index + 1U]) / 2))) {
    volume_index++;
  }

  return volume_index;
}

static int16_t max9867_master_volume_index_to_public(unsigned int volume_index)
{
  return (int16_t)(max9867_master_volume_table[volume_index] - MAX9867_MASTER_VOLUME_OFFSET_cB);
}

static unsigned int max9867_step_master_volume_index(unsigned int start_index, int16_t amount_cB)
{
  unsigned int volume_index = start_index;
  int32_t required_delta = (amount_cB >= 0) ? (int32_t)amount_cB : -(int32_t)amount_cB;
  int32_t start_volume_cB = (int32_t)max9867_master_volume_index_to_public(start_index);

  if (amount_cB > 0) {
    while (volume_index < MAX9867_MASTER_VOLUME_LOWEST_CODE) {
      volume_index++;

      if (((int32_t)max9867_master_volume_index_to_public(volume_index) - start_volume_cB) >= required_delta) {
        break;
      }
    }
  } else if (amount_cB < 0) {
    while (volume_index > 0U) {
      volume_index--;

      if ((start_volume_cB - (int32_t)max9867_master_volume_index_to_public(volume_index)) >= required_delta) {
        break;
      }
    }
  }

  return volume_index;
}

static bool max9867_apply_master_volume_indices(unsigned int left_index, unsigned int right_index)
{
  uint8_t left_reg;
  uint8_t right_reg;

  left_reg = (uint8_t)MAX9867_LEVEL5_VOLL(MAX9867_MASTER_VOLUME_INDEX_TO_CODE(left_index));
  if (left_volume_muted) {
    left_reg = (uint8_t)(left_reg | MAX9867_LEVEL5_VOLLM);
  }

  right_reg = (uint8_t)MAX9867_LEVEL6_VOLR(MAX9867_MASTER_VOLUME_INDEX_TO_CODE(right_index));
  if (right_volume_muted) {
    right_reg = (uint8_t)(right_reg | MAX9867_LEVEL6_VOLRM);
  }

  if (!max9867_write_reg(MAX9867_REG_LEVEL5, left_reg)) {
    return false;
  }

  left_volume_index = (uint8_t)left_index;

  if (!max9867_write_reg(MAX9867_REG_LEVEL6, right_reg)) {
    return false;
  }

  right_volume_index = (uint8_t)right_index;

  return true;
}

bool i2scodec_quantize_master_volume(int16_t *left_cB, int16_t *right_cB)
{
  if (!left_cB || !right_cB) {
    printf("%s: Called with invalid parameters.\n", __func__);

    return false;
  }

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  *left_cB = max9867_master_volume_index_to_public(max9867_master_volume_index_from_request(*left_cB));
  *right_cB = max9867_master_volume_index_to_public(max9867_master_volume_index_from_request(*right_cB));

  return true;
}

bool i2scodec_step_master_volume(int16_t amount_cB, int16_t *left_cB, int16_t *right_cB)
{
  unsigned int left_index;
  unsigned int right_index;
  unsigned int stepped_left_index;
  unsigned int stepped_right_index;

  if (!left_cB || !right_cB) {
    printf("%s: Called with invalid parameters.\n", __func__);

    return false;
  }

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  left_index = max9867_master_volume_index_from_request(*left_cB);
  right_index = max9867_master_volume_index_from_request(*right_cB);

  stepped_left_index = max9867_step_master_volume_index(left_index, amount_cB);
  stepped_right_index = max9867_step_master_volume_index(right_index, amount_cB);

  if ((stepped_left_index != left_index) && (stepped_right_index != right_index)) {
    *left_cB = max9867_master_volume_index_to_public(stepped_left_index);
    *right_cB = max9867_master_volume_index_to_public(stepped_right_index);
  }

  return true;
}

bool i2scodec_apply_master_volume(int16_t left_cB, int16_t right_cB)
{
  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  return max9867_apply_master_volume_indices(max9867_master_volume_index_from_request(left_cB),
                                             max9867_master_volume_index_from_request(right_cB));
}

bool i2scodec_set_master_volume(int16_t left_cB, int16_t right_cB)
{
  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  if (!i2scodec_quantize_master_volume(&left_cB, &right_cB)) {
    return false;
  }

  return i2scodec_apply_master_volume(left_cB, right_cB);
}

bool i2scodec_get_master_volume(int16_t *left_cB, int16_t *right_cB)
{
  if (!left_cB || !right_cB) {
    printf("%s: Called with invalid parameters.\n", __func__);

    return false;
  }

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  *left_cB = max9867_master_volume_index_to_public(left_volume_index);
  *right_cB = max9867_master_volume_index_to_public(right_volume_index);

  return true;
}

bool i2scodec_get_master_volume_range(int16_t *min_cB, int16_t *max_cB)
{
  if (!min_cB || !max_cB) {
    printf("%s: Called with invalid parameters.\n", __func__);

    return false;
  }

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  *min_cB = max9867_master_volume_index_to_public(0U);
  *max_cB = max9867_master_volume_index_to_public(MAX9867_MASTER_VOLUME_LOWEST_CODE);

  return true;
}

bool i2scodec_set_master_mute(bool mute_left, bool mute_right)
{
  uint8_t left_reg;
  uint8_t right_reg;

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  left_reg = MAX9867_LEVEL5_VOLL(MAX9867_MASTER_VOLUME_INDEX_TO_CODE(left_volume_index));
  if (mute_left) {
    left_reg = (uint8_t)(left_reg | MAX9867_LEVEL5_VOLLM);
  }

  right_reg = MAX9867_LEVEL6_VOLR(MAX9867_MASTER_VOLUME_INDEX_TO_CODE(right_volume_index));
  if (mute_right) {
    right_reg = (uint8_t)(right_reg | MAX9867_LEVEL6_VOLRM);
  }

  if (!max9867_write_reg(MAX9867_REG_LEVEL5, left_reg)) {
    return false;
  }

  left_volume_muted = mute_left;

  if (!max9867_write_reg(MAX9867_REG_LEVEL6, right_reg)) {
    return false;
  }

  right_volume_muted = mute_right;

  return true;
}

bool i2scodec_get_master_mute(bool *mute_left, bool *mute_right)
{
  if (!mute_left || !mute_right) {
    printf("%s: Called with invalid parameters.\n", __func__);

    return false;
  }

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  *mute_left = left_volume_muted;
  *mute_right = right_volume_muted;

  return true;
}

bool i2scodec_set_secondary_volume(int16_t left_cB, int16_t right_cB)
{
  (void)left_cB;
  (void)right_cB;

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  return true;
}

bool i2scodec_get_secondary_volume(int16_t *left_cB, int16_t *right_cB)
{
  if (!left_cB || !right_cB) {
    printf("%s: Called with invalid parameters.\n", __func__);
    return false;
  }

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  *left_cB = 0;
  *right_cB = 0;

  return true;
}

bool i2scodec_set_secondary_mute(bool mute_left, bool mute_right)
{
  (void)mute_left;
  (void)mute_right;

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  return true;
}

bool i2scodec_get_secondary_mute(bool *mute_left, bool *mute_right)
{
  if (!mute_left || !mute_right) {
    printf("%s: Called with invalid parameters.\n", __func__);
    return false;
  }

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  *mute_left = true;
  *mute_right = true;

  return true;
}

bool i2scodec_set_line_volume(int16_t left_cB, int16_t right_cB)
{
  unsigned int left_index = 0;
  unsigned int right_index = 0;
  uint8_t left_code;
  uint8_t right_code;
  uint8_t left_reg;
  uint8_t right_reg;

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  while ((left_index < MAX9867_LINE_INPUT_VOLUME_LOWEST_CODE) && (left_cB > ((max9867_line_volume_table[left_index] + max9867_line_volume_table[left_index + 1U]) / 2))) {
    left_index++;
  }

  while ((right_index < MAX9867_LINE_INPUT_VOLUME_LOWEST_CODE) && (right_cB > ((max9867_line_volume_table[right_index] + max9867_line_volume_table[right_index + 1U]) / 2))) {
    right_index++;
  }

  left_code = MAX9867_LINE_INPUT_VOLUME_INDEX_TO_CODE(left_index);
  right_code = MAX9867_LINE_INPUT_VOLUME_INDEX_TO_CODE(right_index);

  if (!max9867_read_reg(MAX9867_REG_LEVEL3, &left_reg)) {
    return false;
  }

  if (!max9867_read_reg(MAX9867_REG_LEVEL4, &right_reg)) {
    return false;
  }

  // keep mute state unchanged
  left_reg = (uint8_t)((left_reg & MAX9867_LEVEL3_LILM) | MAX9867_LEVEL3_LIGL(left_code));
  right_reg = (uint8_t)((right_reg & MAX9867_LEVEL4_LIRM) | MAX9867_LEVEL4_LIGR(right_code));

  if (!max9867_write_reg(MAX9867_REG_LEVEL3, left_reg)) {
    return false;
  }

  if (!max9867_write_reg(MAX9867_REG_LEVEL4, right_reg)) {
    return false;
  }

  return true;
}

bool i2scodec_get_line_volume(int16_t *left_cB, int16_t *right_cB)
{
  uint8_t left_reg;
  uint8_t right_reg;
  uint8_t left_code;
  uint8_t right_code;
  unsigned int left_index;
  unsigned int right_index;

  if (!left_cB || !right_cB) {
    printf("%s: Called with invalid parameters.\n", __func__);

    return false;
  }

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  if (!max9867_read_reg(MAX9867_REG_LEVEL3, &left_reg)) {
    return false;
  }

  if (!max9867_read_reg(MAX9867_REG_LEVEL4, &right_reg)) {
    return false;
  }

  left_code = MAX9867_LEVEL3_LIGL_VAL((unsigned int)left_reg);
  right_code = MAX9867_LEVEL4_LIGR_VAL((unsigned int)right_reg);

  if (left_code > MAX9867_LINE_INPUT_VOLUME_LOWEST_CODE) {
    left_code = MAX9867_LINE_INPUT_VOLUME_LOWEST_CODE;
  }
  if (right_code > MAX9867_LINE_INPUT_VOLUME_LOWEST_CODE) {
    right_code = MAX9867_LINE_INPUT_VOLUME_LOWEST_CODE;
  }

  left_index = MAX9867_LINE_INPUT_VOLUME_CODE_TO_INDEX(left_code);
  right_index = MAX9867_LINE_INPUT_VOLUME_CODE_TO_INDEX(right_code);

  *left_cB = max9867_line_volume_table[left_index];
  *right_cB = max9867_line_volume_table[right_index];

  return true;
}

bool i2scodec_set_line_mute(bool mute_left, bool mute_right)
{
  uint8_t reg;
  uint8_t left_reg;
  uint8_t right_reg;

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  if (!max9867_read_reg(MAX9867_REG_POWER, &reg)) {
    return false;
  }

  if (reg & MAX9867_POWER_LNLEN) {
    if (!max9867_read_reg(MAX9867_REG_LEVEL3, &left_reg)) {
      return false;
    }

    if (mute_left) {
      left_reg = (uint8_t)(left_reg | MAX9867_LEVEL3_LILM);
    } else {
      left_reg = (uint8_t)(left_reg & ~MAX9867_LEVEL3_LILM);
    }

    if (!max9867_write_reg(MAX9867_REG_LEVEL3, left_reg)) {
      return false;
    }
  }

  if (reg & MAX9867_POWER_LNREN) {
    if (!max9867_read_reg(MAX9867_REG_LEVEL4, &right_reg)) {
      return false;
    }

    if (mute_right) {
      right_reg = (uint8_t)(right_reg | MAX9867_LEVEL4_LIRM);
    } else {
      right_reg = (uint8_t)(right_reg & ~MAX9867_LEVEL4_LIRM);
    }

    if (!max9867_write_reg(MAX9867_REG_LEVEL4, right_reg)) {
      return false;
    }
  }

  return true;
}

bool i2scodec_get_line_mute(bool *mute_left, bool *mute_right)
{
  uint8_t left_reg;
  uint8_t right_reg;

  if (!mute_left || !mute_right) {
    printf("%s: Called with invalid parameters.\n", __func__);

    return false;
  }

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  if (!max9867_read_reg(MAX9867_REG_LEVEL3, &left_reg)) {
    return false;
  }

  if (!max9867_read_reg(MAX9867_REG_LEVEL4, &right_reg)) {
    return false;
  }

  *mute_left = !!(left_reg & MAX9867_LEVEL3_LILM);
  *mute_right = !!(right_reg & MAX9867_LEVEL4_LIRM);

  return true;
}

bool i2scodec_set_left_mic_volume(int16_t left_cB)
{
  uint8_t reg;
  uint8_t preamp_code;
  unsigned int gain_steps;
  bool power;

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  if (left_cB < MAX9867_MIC_VOLUME_MIN_cB) {
    left_cB = MAX9867_MIC_VOLUME_MIN_cB;
  } else if (left_cB > MAX9867_MIC_VOLUME_MAX_cB) {
    left_cB = MAX9867_MIC_VOLUME_MAX_cB;
  }

  gain_steps = ((unsigned int)left_cB + (SI_DECI_TO_CENTI / 2U)) / SI_DECI_TO_CENTI;

  if (gain_steps > MAX9867_MIC_PREAMP_30dB_MIN) {
    preamp_code = MAX9867_LEVEL7_PALEN_30dB;
    gain_steps -= MAX9867_MIC_PREAMP_30dB_MIN;
  } else if (gain_steps > MAX9867_MIC_PREAMP_20dB_MIN) {
    preamp_code = MAX9867_LEVEL7_PALEN_20dB;
    gain_steps -= MAX9867_MIC_PREAMP_20dB_MIN;
  } else {
    preamp_code = MAX9867_LEVEL7_PALEN_0dB;
  }

  if (!max9867_read_reg(MAX9867_REG_LEVEL7, &reg)) {
    return false;
  }

  power = MAX9867_LEVEL7_PALEN_VAL((unsigned int)reg) > MAX9867_LEVEL7_PALEN_DISABLED;

  reg = (uint8_t)(MAX9867_LEVEL7_PALEN(preamp_code)
                  | MAX9867_LEVEL7_PGAML(MAX9867_MIC_PGA_0dB_CODE - gain_steps));

  if (power && !max9867_write_reg(MAX9867_REG_LEVEL7, reg)) {
    return false;
  }

  left_mic_reg = reg;

  return true;
}

bool i2scodec_set_right_mic_volume(int16_t right_cB)
{
  uint8_t reg;
  uint8_t preamp_code;
  unsigned int gain_steps;
  bool power;

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  if (right_cB < MAX9867_MIC_VOLUME_MIN_cB) {
    right_cB = MAX9867_MIC_VOLUME_MIN_cB;
  } else if (right_cB > MAX9867_MIC_VOLUME_MAX_cB) {
    right_cB = MAX9867_MIC_VOLUME_MAX_cB;
  }

  gain_steps = ((unsigned int)right_cB + (SI_DECI_TO_CENTI / 2U)) / SI_DECI_TO_CENTI;

  if (gain_steps > MAX9867_MIC_PREAMP_30dB_MIN) {
    preamp_code = MAX9867_LEVEL8_PAREN_30dB;
    gain_steps -= MAX9867_MIC_PREAMP_30dB_MIN;
  } else if (gain_steps > MAX9867_MIC_PREAMP_20dB_MIN) {
    preamp_code = MAX9867_LEVEL8_PAREN_20dB;
    gain_steps -= MAX9867_MIC_PREAMP_20dB_MIN;
  } else {
    preamp_code = MAX9867_LEVEL8_PAREN_0dB;
  }

  if (!max9867_read_reg(MAX9867_REG_LEVEL8, &reg)) {
    return false;
  }

  power = MAX9867_LEVEL8_PAREN_VAL((unsigned int)reg) > MAX9867_LEVEL8_PAREN_DISABLED;

  reg = (uint8_t)(MAX9867_LEVEL8_PAREN(preamp_code)
                  | MAX9867_LEVEL8_PGAMR(MAX9867_MIC_PGA_0dB_CODE - gain_steps));

  if (power && !max9867_write_reg(MAX9867_REG_LEVEL8, reg)) {
    return false;
  }

  right_mic_reg = reg;

  return true;
}

bool i2scodec_get_left_mic_volume(int16_t *left_cB)
{
  uint8_t preamp_code;
  uint8_t pga_code;
  int volume_dB;

  if (!left_cB) {
    printf("%s: Called with invalid parameters.\n", __func__);

    return false;
  }

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  preamp_code = MAX9867_LEVEL7_PALEN_VAL((unsigned int)left_mic_reg);
  pga_code = MAX9867_LEVEL7_PGAML_VAL((unsigned int)left_mic_reg);
  volume_dB = (pga_code <= MAX9867_MIC_PGA_0dB_CODE)
              ? (MAX9867_MIC_PGA_0dB_CODE - pga_code)
              : 0;

  if (preamp_code == MAX9867_LEVEL7_PALEN_30dB) {
    volume_dB += MAX9867_MIC_PREAMP_30dB_MIN;
  } else if (preamp_code == MAX9867_LEVEL7_PALEN_20dB) {
    volume_dB += MAX9867_MIC_PREAMP_20dB_MIN;
  } else if (preamp_code == MAX9867_LEVEL7_PALEN_DISABLED) {
    volume_dB = 0;
  }

  *left_cB = (int16_t)(volume_dB * SI_DECI_TO_CENTI);

  return true;
}

bool i2scodec_get_right_mic_volume(int16_t *right_cB)
{
  uint8_t preamp_code;
  uint8_t pga_code;
  int volume_dB;

  if (!right_cB) {
    printf("%s: Called with invalid parameters.\n", __func__);

    return false;
  }

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  preamp_code = MAX9867_LEVEL8_PAREN_VAL((unsigned int)right_mic_reg);
  pga_code = MAX9867_LEVEL8_PGAMR_VAL((unsigned int)right_mic_reg);
  volume_dB = (pga_code <= MAX9867_MIC_PGA_0dB_CODE)
              ? (MAX9867_MIC_PGA_0dB_CODE - pga_code)
              : 0;

  if (preamp_code == MAX9867_LEVEL8_PAREN_30dB) {
    volume_dB += MAX9867_MIC_PREAMP_30dB_MIN;
  } else if (preamp_code == MAX9867_LEVEL8_PAREN_20dB) {
    volume_dB += MAX9867_MIC_PREAMP_20dB_MIN;
  } else if (preamp_code == MAX9867_LEVEL8_PAREN_DISABLED) {
    volume_dB = 0;
  }

  *right_cB = (int16_t)(volume_dB * SI_DECI_TO_CENTI);

  return true;
}

bool i2scodec_get_left_mic_power(bool *enabled)
{
  uint8_t reg;
  uint8_t preamp_code;

  if (!enabled) {
    printf("%s: Called with invalid parameters.\n", __func__);

    return false;
  }

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  if (!max9867_read_reg(MAX9867_REG_LEVEL7, &reg)) {
    return false;
  }

  preamp_code = MAX9867_LEVEL7_PALEN_VAL((unsigned int)reg);
  *enabled = (preamp_code != MAX9867_LEVEL7_PALEN_DISABLED);

  return true;
}

bool i2scodec_get_right_mic_power(bool *enabled)
{
  uint8_t reg;
  uint8_t preamp_code;

  if (!enabled) {
    printf("%s: Called with invalid parameters.\n", __func__);

    return false;
  }

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  if (!max9867_read_reg(MAX9867_REG_LEVEL8, &reg)) {
    return false;
  }

  preamp_code = MAX9867_LEVEL8_PAREN_VAL((unsigned int)reg);
  *enabled = (preamp_code != MAX9867_LEVEL8_PAREN_DISABLED);

  return true;
}

bool i2scodec_set_left_mic_power(bool enabled)
{
  uint8_t reg;

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  reg = (enabled) ? left_mic_reg : MAX9867_LEVEL7_PALEN(MAX9867_LEVEL7_PALEN_DISABLED);

  if (!max9867_write_reg(MAX9867_REG_LEVEL7, reg)) {
    return false;
  }

  return true;
}

bool i2scodec_set_right_mic_power(bool enabled)
{
  uint8_t reg;

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  reg = (enabled) ? right_mic_reg : MAX9867_LEVEL8_PAREN(MAX9867_LEVEL8_PAREN_DISABLED);

  if (!max9867_write_reg(MAX9867_REG_LEVEL8, reg)) {
    return false;
  }

  return true;
}

bool i2scodec_set_adc_volume(int16_t left_cB, int16_t right_cB)
{
  unsigned int left_code = 0;
  unsigned int right_code = 0;
  uint8_t reg;

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  while ((left_code < MAX9867_ADC_VOLUME_LOWEST_CODE) && (left_cB > ((max9867_adc_volume_table[left_code] + max9867_adc_volume_table[left_code + 1U]) / 2))) {
    left_code++;
  }

  while ((right_code < MAX9867_ADC_VOLUME_LOWEST_CODE) && (right_cB > ((max9867_adc_volume_table[right_code] + max9867_adc_volume_table[right_code + 1U]) / 2))) {
    right_code++;
  }

  left_code = MAX9867_ADC_VOLUME_INDEX_TO_CODE(left_code);
  right_code = MAX9867_ADC_VOLUME_INDEX_TO_CODE(right_code);
  reg = (uint8_t)(MAX9867_LEVEL2_AVL(left_code) | MAX9867_LEVEL2_AVR(right_code));

  if (!max9867_write_reg(MAX9867_REG_LEVEL2, reg)) {
    return false;
  }

  return true;
}

bool i2scodec_set_left_adc_volume(int16_t left_cB)
{
  unsigned int left_code = 0;
  uint8_t reg;

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  while ((left_code < MAX9867_ADC_VOLUME_LOWEST_CODE) && (left_cB > ((max9867_adc_volume_table[left_code] + max9867_adc_volume_table[left_code + 1U]) / 2))) {
    left_code++;
  }

  if (!max9867_read_reg(MAX9867_REG_LEVEL2, &reg)) {
    return false;
  }

  left_code = MAX9867_ADC_VOLUME_INDEX_TO_CODE(left_code);
  reg = (uint8_t)((reg & ~(MAX9867_LEVEL2_AVL(MAX9867_LEVEL2_AVL_MASK))) | MAX9867_LEVEL2_AVL(left_code));

  if (!max9867_write_reg(MAX9867_REG_LEVEL2, reg)) {
    return false;
  }

  return true;
}

bool i2scodec_set_right_adc_volume(int16_t right_cB)
{
  unsigned int right_code = 0;
  uint8_t reg;

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  while ((right_code < MAX9867_ADC_VOLUME_LOWEST_CODE) && (right_cB > ((max9867_adc_volume_table[right_code] + max9867_adc_volume_table[right_code + 1U]) / 2))) {
    right_code++;
  }

  if (!max9867_read_reg(MAX9867_REG_LEVEL2, &reg)) {
    return false;
  }

  right_code = MAX9867_ADC_VOLUME_INDEX_TO_CODE(right_code);
  reg = (uint8_t)((reg & ~(MAX9867_LEVEL2_AVR(MAX9867_LEVEL2_AVR_MASK))) | MAX9867_LEVEL2_AVR(right_code));

  if (!max9867_write_reg(MAX9867_REG_LEVEL2, reg)) {
    return false;
  }

  return true;
}

bool i2scodec_get_adc_volume(int16_t *left_cB, int16_t *right_cB)
{
  uint8_t reg;
  uint8_t left_code;
  uint8_t right_code;
  unsigned int left_index;
  unsigned int right_index;

  if (!left_cB || !right_cB) {
    printf("%s: Called with invalid parameters.\n", __func__);

    return false;
  }

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  if (!max9867_read_reg(MAX9867_REG_LEVEL2, &reg)) {
    return false;
  }

  left_code = MAX9867_LEVEL2_AVL_VAL((unsigned int)reg);
  right_code = MAX9867_LEVEL2_AVR_VAL((unsigned int)reg);

  left_index = MAX9867_ADC_VOLUME_CODE_TO_INDEX(left_code);
  right_index = MAX9867_ADC_VOLUME_CODE_TO_INDEX(right_code);

  if (left_index > MAX9867_ADC_VOLUME_LOWEST_CODE) {
    left_index = MAX9867_ADC_VOLUME_LOWEST_CODE;
  }
  if (right_index > MAX9867_ADC_VOLUME_LOWEST_CODE) {
    right_index = MAX9867_ADC_VOLUME_LOWEST_CODE;
  }

  *left_cB = (int16_t)max9867_adc_volume_table[left_index];
  *right_cB = (int16_t)max9867_adc_volume_table[right_index];

  return true;
}

bool i2scodec_get_left_adc_volume(int16_t *left_cB)
{
  uint8_t reg;
  uint8_t left_code;
  unsigned int left_index;

  if (!left_cB) {
    printf("%s: Called with invalid parameters.\n", __func__);

    return false;
  }

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  if (!max9867_read_reg(MAX9867_REG_LEVEL2, &reg)) {
    return false;
  }

  left_code = MAX9867_LEVEL2_AVL_VAL((unsigned int)reg);
  left_index = MAX9867_ADC_VOLUME_CODE_TO_INDEX(left_code);
  if (left_index > MAX9867_ADC_VOLUME_LOWEST_CODE) {
    left_index = MAX9867_ADC_VOLUME_LOWEST_CODE;
  }

  *left_cB = (int16_t)max9867_adc_volume_table[left_index];

  return true;
}

bool i2scodec_get_right_adc_volume(int16_t *right_cB)
{
  uint8_t reg;
  uint8_t right_code;
  unsigned int right_index;

  if (!right_cB) {
    printf("%s: Called with invalid parameters.\n", __func__);

    return false;
  }

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  if (!max9867_read_reg(MAX9867_REG_LEVEL2, &reg)) {
    return false;
  }

  right_code = MAX9867_LEVEL2_AVR_VAL((unsigned int)reg);
  right_index = MAX9867_ADC_VOLUME_CODE_TO_INDEX(right_code);
  if (right_index > MAX9867_ADC_VOLUME_LOWEST_CODE) {
    right_index = MAX9867_ADC_VOLUME_LOWEST_CODE;
  }

  *right_cB = (int16_t)max9867_adc_volume_table[right_index];

  return true;
}

bool i2scodec_set_adc_power(bool left_on, bool right_on)
{
  uint8_t reg;

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  if (!max9867_read_reg(MAX9867_REG_POWER, &reg)) {
    return false;
  }

  // put the device into low-power shutdown
  reg = (uint8_t)(reg & ~MAX9867_POWER_nSHDN);

  if (!max9867_write_reg(MAX9867_REG_POWER, reg)) {
    return false;
  }

  if (left_on) {
    reg = (uint8_t)(reg | MAX9867_POWER_ADLEN);
  } else {
    reg = (uint8_t)(reg & ~MAX9867_POWER_ADLEN);
  }

  if (right_on) {
    reg = (uint8_t)(reg | MAX9867_POWER_ADREN);
  } else {
    reg = (uint8_t)(reg & ~MAX9867_POWER_ADREN);
  }

  if (reg & MAX9867_POWER_ADREN) {
    reg = (uint8_t)(reg | MAX9867_POWER_ADLEN);
  }

  if (!max9867_write_reg(MAX9867_REG_POWER, reg)) {
    return false;
  }

  // wake up the device from low-power shutdown
  reg = (uint8_t)(reg | MAX9867_POWER_nSHDN);

  if (!max9867_write_reg(MAX9867_REG_POWER, reg)) {
    return false;
  }

  return true;
}

bool i2scodec_get_adc_power(bool *left_on, bool *right_on)
{
  uint8_t reg;

  if (!left_on || !right_on) {
    printf("%s: Called with invalid parameters.\n", __func__);

    return false;
  }

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  if (!max9867_read_reg(MAX9867_REG_POWER, &reg)) {
    return false;
  }

  *left_on = (reg & MAX9867_POWER_ADLEN) != 0;
  *right_on = (reg & MAX9867_POWER_ADREN) != 0;

  return true;
}

bool i2scodec_set_left_line_power(bool on)
{
  uint8_t reg;

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  // Mute before powering down.
  if (!on) {
    if (!max9867_read_reg(MAX9867_REG_LEVEL3, &reg)) {
      return false;
    }

    reg = (uint8_t)(reg | MAX9867_LEVEL3_LILM);

    if (!max9867_write_reg(MAX9867_REG_LEVEL3, reg)) {
      return false;
    }
  }

  if (!max9867_read_reg(MAX9867_REG_POWER, &reg)) {
    return false;
  }

  // put the device into low-power shutdown
  reg = (uint8_t)(reg & ~MAX9867_POWER_nSHDN);

  if (!max9867_write_reg(MAX9867_REG_POWER, reg)) {
    return false;
  }

  if (on) {
    reg = (uint8_t)(reg | MAX9867_POWER_LNLEN);
  } else {
    reg = (uint8_t)(reg & ~MAX9867_POWER_LNLEN);
  }

  if (!max9867_write_reg(MAX9867_REG_POWER, reg)) {
    return false;
  }

  // wake up the device from low-power shutdown
  reg = (uint8_t)(reg | MAX9867_POWER_nSHDN);

  if (!max9867_write_reg(MAX9867_REG_POWER, reg)) {
    return false;
  }

  return true;
}

bool i2scodec_set_right_line_power(bool on)
{
  uint8_t reg;

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  // Mute before powering down.
  if (!on) {
    if (!max9867_read_reg(MAX9867_REG_LEVEL4, &reg)) {
      return false;
    }

    reg = (uint8_t)(reg | MAX9867_LEVEL4_LIRM);

    if (!max9867_write_reg(MAX9867_REG_LEVEL4, reg)) {
      return false;
    }
  }

  if (!max9867_read_reg(MAX9867_REG_POWER, &reg)) {
    return false;
  }

  // put the device into low-power shutdown
  reg = (uint8_t)(reg & ~MAX9867_POWER_nSHDN);

  if (!max9867_write_reg(MAX9867_REG_POWER, reg)) {
    return false;
  }

  if (on) {
    reg = (uint8_t)(reg | MAX9867_POWER_LNREN);
  } else {
    reg = (uint8_t)(reg & ~MAX9867_POWER_LNREN);
  }

  if (!max9867_write_reg(MAX9867_REG_POWER, reg)) {
    return false;
  }

  // wake up the device from low-power shutdown
  reg = (uint8_t)(reg | MAX9867_POWER_nSHDN);

  if (!max9867_write_reg(MAX9867_REG_POWER, reg)) {
    return false;
  }

  return true;
}

bool i2scodec_set_line_power(bool left_on, bool right_on)
{
  uint8_t reg;

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  // Mute before powering down.
  if (!left_on) {
    if (!max9867_read_reg(MAX9867_REG_LEVEL3, &reg)) {
      return false;
    }

    reg = (uint8_t)(reg | MAX9867_LEVEL3_LILM);

    if (!max9867_write_reg(MAX9867_REG_LEVEL3, reg)) {
      return false;
    }
  }

  if (!right_on) {
    if (!max9867_read_reg(MAX9867_REG_LEVEL4, &reg)) {
      return false;
    }

    reg = (uint8_t)(reg | MAX9867_LEVEL4_LIRM);

    if (!max9867_write_reg(MAX9867_REG_LEVEL4, reg)) {
      return false;
    }
  }

  if (!max9867_read_reg(MAX9867_REG_POWER, &reg)) {
    return false;
  }

  // put the device into low-power shutdown
  reg = (uint8_t)(reg & ~MAX9867_POWER_nSHDN);

  if (!max9867_write_reg(MAX9867_REG_POWER, reg)) {
    return false;
  }

  if (left_on) {
    reg = (uint8_t)(reg | MAX9867_POWER_LNLEN);
  } else {
    reg = (uint8_t)(reg & ~MAX9867_POWER_LNLEN);
  }

  if (right_on) {
    reg = (uint8_t)(reg | MAX9867_POWER_LNREN);
  } else {
    reg = (uint8_t)(reg & ~MAX9867_POWER_LNREN);
  }

  if (!max9867_write_reg(MAX9867_REG_POWER, reg)) {
    return false;
  }

  // wake up the device from low-power shutdown
  reg = (uint8_t)(reg | MAX9867_POWER_nSHDN);

  if (!max9867_write_reg(MAX9867_REG_POWER, reg)) {
    return false;
  }

  return true;
}

bool i2scodec_get_left_line_power(bool *on)
{
  uint8_t reg;

  if (!on) {
    printf("%s: Called with invalid parameters.\n", __func__);

    return false;
  }

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  if (!max9867_read_reg(MAX9867_REG_POWER, &reg)) {
    return false;
  }

  *on = (reg & MAX9867_POWER_LNLEN) != 0;

  return true;
}

bool i2scodec_get_right_line_power(bool *on)
{
  uint8_t reg;

  if (!on) {
    printf("%s: Called with invalid parameters.\n", __func__);

    return false;
  }

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  if (!max9867_read_reg(MAX9867_REG_POWER, &reg)) {
    return false;
  }

  *on = (reg & MAX9867_POWER_LNREN) != 0;

  return true;
}

bool i2scodec_get_line_power(bool *left_on, bool *right_on)
{
  uint8_t reg;

  if (!left_on || !right_on) {
    printf("%s: Called with invalid parameters.\n", __func__);

    return false;
  }

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  if (!max9867_read_reg(MAX9867_REG_POWER, &reg)) {
    return false;
  }

  *left_on = (reg & MAX9867_POWER_LNLEN) != 0;
  *right_on = (reg & MAX9867_POWER_LNREN) != 0;

  return true;
}

// Arithmetic right shift is implementation-defined, but verified to work correctly.
#define ROUND10_DIV10_FAST(x) (((103 * (x)) + 509) >> 10)

#define ROUND10_DIV10_FAST_PORTABLE(x) ((((103 * (x)) + 15869) >> 10) - 15)

bool i2scodec_set_dac_volume(int16_t volume_cB)
{
  int upper_limit_cB = MAX9867_DAC_VOLUME_HIGHEST_cB;
  uint8_t gain_code;
  int volume;
  uint8_t reg;

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  if (!max9867_read_reg(MAX9867_REG_FILT, &reg)) {
    return false;
  }

  if ((reg & MAX9867_FILT_MODE_FIR) != MAX9867_FILT_MODE_FIR) {
    upper_limit_cB = MAX9867_DAC_GAIN_18dB * MAX9867_dB_to_cB;
  }

  if (volume_cB < MAX9867_DAC_VOLUME_LOWEST_cB) {
    volume_cB = MAX9867_DAC_VOLUME_LOWEST_cB;
  }
  if (volume_cB > upper_limit_cB) {
    volume_cB = (int16_t)upper_limit_cB;
  }

// cppcheck-suppress shiftNegativeLHS
// NOLINTNEXTLINE(hicpp-signed-bitwise)
  volume = ROUND10_DIV10_FAST(volume_cB);

  if (volume > MAX9867_DAC_GAIN_12dB) {
    gain_code = MAX9867_LEVEL1_DACG_18dB;
    volume -= MAX9867_DAC_GAIN_18dB;
  } else if (volume > MAX9867_DAC_GAIN_6dB) {
    gain_code = MAX9867_LEVEL1_DACG_12dB;
    volume -= MAX9867_DAC_GAIN_12dB;
  } else if (volume > MAX9867_DAC_GAIN_0dB) {
    gain_code = MAX9867_LEVEL1_DACG_6dB;
    volume -= MAX9867_DAC_GAIN_6dB;
  } else {
    gain_code = MAX9867_LEVEL1_DACG_0dB;
  }

  if (!max9867_read_reg(MAX9867_REG_LEVEL1, &reg)) {
    return false;
  }

  reg = (uint8_t)(reg & MAX9867_LEVEL1_DACM);
  reg = (uint8_t)(reg | MAX9867_LEVEL1_DACG(gain_code) | MAX9867_LEVEL1_DACA((uint8_t)(-volume)));

  if (!max9867_write_reg(MAX9867_REG_LEVEL1, reg)) {
    return false;
  }

  return true;
}

bool i2scodec_get_dac_volume(int16_t *volume_cB)
{
  bool voice_mode = false;
  int volume;
  uint8_t reg;

  if (!volume_cB) {
    printf("%s: Called with invalid parameters.\n", __func__);

    return false;
  }

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  if (!max9867_read_reg(MAX9867_REG_FILT, &reg)) {
    return false;
  }

  voice_mode = (reg & MAX9867_FILT_MODE_FIR) != MAX9867_FILT_MODE_FIR;

  if (!max9867_read_reg(MAX9867_REG_LEVEL1, &reg)) {
    return false;
  }

  volume = -(int)MAX9867_LEVEL1_DACA_VAL((unsigned int)reg);
  if (voice_mode) {
    volume += (int)(MAX9867_LEVEL1_DACG_VAL((unsigned int)reg) * MAX9867_LEVEL1_DACG_STEP);
  }

  *volume_cB = (int16_t)(volume * SI_DECI_TO_CENTI);

  return true;
}

bool i2scodec_set_dac_mute(bool mute)
{
  uint8_t reg;

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  if (!max9867_read_reg(MAX9867_REG_LEVEL1, &reg)) {
    return false;
  }

  if (mute) {
    reg = (uint8_t)(reg | MAX9867_LEVEL1_DACM);
  } else {
    reg = (uint8_t)(reg & ~MAX9867_LEVEL1_DACM);
  }

  if (!max9867_write_reg(MAX9867_REG_LEVEL1, reg)) {
    return false;
  }

  return true;
}

bool i2scodec_get_dac_mute(bool *mute)
{
  uint8_t reg;

  if (!mute) {
    printf("%s: Called with invalid parameters.\n", __func__);

    return false;
  }

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  if (!max9867_read_reg(MAX9867_REG_LEVEL1, &reg)) {
    return false;
  }

  *mute = !!(reg & MAX9867_LEVEL1_DACM);

  return true;
}

#endif // BOARD_HAVE_MAX9867
