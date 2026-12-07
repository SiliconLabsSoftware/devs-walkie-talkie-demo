/***************************************************************************//**
 * @file phy_table.c
 * @brief Walkietalkie PHY table
 *******************************************************************************
 * # License
 * <b>Copyright 2024 Silicon Laboratories Inc. www.silabs.com</b>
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

#include "phy_table.h"

const phy_info_t phy_table[PHY_ID_COUNT] = {
  [PHY_ID_2MSK_RAW] = {
    .name = "2-MSK raw",
    .channels = 42,
    .channel_spacing = 600000,
    .data_rate = 400000,
    .base_channel = 0,
    .base_freq = 902900000,
    .phy_id = 0,
    .phy_type = PHY_TYPE_LEGACY,
  },

  [PHY_ID_2MSK_2x_DSSS_8] = {
    .name = "2-MSK with 2x DSSS-8",
    .channels = 21,
    .channel_spacing = 1200000,
    .data_rate = 400000,
    .base_channel = 100,
    .base_freq = 903200000,
    .phy_id = 0,
    .phy_type = PHY_TYPE_LEGACY,
  },

  [PHY_ID_2MSK_FEC] = {
    .name = "2-MSK with FEC",
    .channels = 21,
    .channel_spacing = 1200000,
    .data_rate = 400000,
    .base_channel = 200,
    .base_freq = 903200000,
    .phy_id = 0,
    .phy_type = PHY_TYPE_LEGACY,
    .fec = true,
  },

  [PHY_ID_2MSK_4x_DSSS_8] = {
    .name = "2-MSK with 4x DSSS-8",
    .channels = 21,
    .channel_spacing = 1200000,
    .data_rate = 200000,
    .base_channel = 300,
    .base_freq = 903200000,
    .phy_id = 0,
    .phy_type = PHY_TYPE_LEGACY,
  },

  [PHY_ID_2MSK_4x_DSSS_16] = {
    .name = "2-MSK with 4x DSSS-16",
    .channels = 21,
    .channel_spacing = 1200000,
    .data_rate = 200000,
    .base_channel = 400,
    .base_freq = 903200000,
    .phy_id = 0,
    .phy_type = PHY_TYPE_LEGACY,
  },

  [PHY_ID_2MSK_FEC_2x_DSSS_8] = {
    .name = "2-MSK with FEC and 2x DSSS-8",
    .channels = 21,
    .channel_spacing = 1200000,
    .data_rate = 200000,
    .base_channel = 500,
    .base_freq = 903200000,
    .phy_id = 0,
    .phy_type = PHY_TYPE_LEGACY,
    .fec = true,
  },

  [PHY_ID_4MSK_RAW] = {
    .name = "4-MSK raw",
    .channels = 42,
    .channel_spacing = 600000,
    .data_rate = 400000,
    .base_channel = 0,
    .base_freq = 902900000,
    .phy_id = 1,
    .phy_type = PHY_TYPE_LEGACY,
  },

  [PHY_ID_4MSK_2x_DSSS_8] = {
    .name = "4-MSK with 2x DSSS-8",
    .channels = 21,
    .channel_spacing = 1200000,
    .data_rate = 400000,
    .base_channel = 100,
    .base_freq = 903200000,
    .phy_id = 1,
    .phy_type = PHY_TYPE_LEGACY,
  },

  [PHY_ID_4MSK_FEC] = {
    .name = "4-MSK with FEC",
    .channels = 21,
    .channel_spacing = 1200000,
    .data_rate = 400000,
    .base_channel = 200,
    .base_freq = 903200000,
    .phy_id = 1,
    .phy_type = PHY_TYPE_LEGACY,
    .fec = true,
  },

  [PHY_ID_4MSK_4x_DSSS_8] = {
    .name = "4-MSK with 4x DSSS-8",
    .channels = 21,
    .channel_spacing = 1200000,
    .data_rate = 200000,
    .base_channel = 300,
    .base_freq = 903200000,
    .phy_id = 1,
    .phy_type = PHY_TYPE_LEGACY,
  },

  [PHY_ID_4MSK_4x_DSSS_16] = {
    .name = "4-MSK with 4x DSSS-16",
    .channels = 21,
    .channel_spacing = 1200000,
    .data_rate = 200000,
    .base_channel = 400,
    .base_freq = 903200000,
    .phy_id = 1,
    .phy_type = PHY_TYPE_LEGACY,
  },

  [PHY_ID_4MSK_FEC_2x_DSSS_8] = {
    .name = "4-MSK with FEC and 2x DSSS-8",
    .channels = 21,
    .channel_spacing = 1200000,
    .data_rate = 200000,
    .base_channel = 500,
    .base_freq = 903200000,
    .phy_id = 1,
    .phy_type = PHY_TYPE_LEGACY,
    .fec = true,
  },

  [PHY_ID_OQPSK_RAW] = {
    .name = "OQPSK raw",
    .channels = 42,
    .channel_spacing = 600000,
    .data_rate = 400000,
    .base_channel = 0,
    .base_freq = 902900000,
    .phy_id = 2,
    .phy_type = PHY_TYPE_LEGACY,
  },

  [PHY_ID_OQPSK_4x_DSSS_8] = {
    .name = "OQPSK with 4x DSSS-8",
    .channels = 10,
    .channel_spacing = 2400000,
    .data_rate = 400000,
    .base_channel = 100,
    .base_freq = 903800000,
    .phy_id = 2,
    .phy_type = PHY_TYPE_LEGACY,
  },

  [PHY_ID_OQPSK_4x_DSSS_16] = {
    .name = "OQPSK with 4x DSSS-16",
    .channels = 10,
    .channel_spacing = 2400000,
    .data_rate = 400000,
    .base_channel = 200,
    .base_freq = 903800000,
    .phy_id = 2,
    .phy_type = PHY_TYPE_LEGACY,
  },

  [PHY_ID_OQPSK_FEC_2x_DSSS_8] = {
    .name = "OQPSK with FEC and 2x DSSS-8",
    .channels = 10,
    .channel_spacing = 2400000,
    .data_rate = 400000,
    .base_channel = 300,
    .base_freq = 903800000,
    .phy_id = 2,
    .phy_type = PHY_TYPE_LEGACY,
    .fec = true,
  },

  [PHY_ID_OQPSK_8x_DSSS_8] = {
    .name = "OQPSK with 8x DSSS-8",
    .channels = 10,
    .channel_spacing = 2400000,
    .data_rate = 200000,
    .base_channel = 400,
    .base_freq = 903800000,
    .phy_id = 2,
    .phy_type = PHY_TYPE_LEGACY,
  },

  [PHY_ID_OQPSK_8x_DSSS_16] = {
    .name = "OQPSK with 8x DSSS-16",
    .channels = 10,
    .channel_spacing = 2400000,
    .data_rate = 200000,
    .base_channel = 500,
    .base_freq = 903800000,
    .phy_id = 2,
    .phy_type = PHY_TYPE_LEGACY,
  },

  [PHY_ID_OQPSK_8x_DSSS_32] = {
    .name = "OQPSK with 8x DSSS-32",
    .channels = 10,
    .channel_spacing = 2400000,
    .data_rate = 200000,
    .base_channel = 600,
    .base_freq = 903800000,
    .phy_id = 2,
    .phy_type = PHY_TYPE_LEGACY,
  },

  [PHY_ID_OQPSK_FEC_4x_DSSS_8] = {
    .name = "OQPSK with FEC and 4x DSSS-8",
    .channels = 10,
    .channel_spacing = 2400000,
    .data_rate = 200000,
    .base_channel = 700,
    .base_freq = 903800000,
    .phy_id = 2,
    .phy_type = PHY_TYPE_LEGACY,
    .fec = true,
  },

  [PHY_ID_OQPSK_FEC_4x_DSSS_16] = {
    .name = "OQPSK with FEC and 4x DSSS-16",
    .channels = 10,
    .channel_spacing = 2400000,
    .data_rate = 200000,
    .base_channel = 800,
    .base_freq = 903800000,
    .phy_id = 2,
    .phy_type = PHY_TYPE_LEGACY,
    .fec = true,
  },

  [PHY_ID_OFDM_OPT1_MCS2] = {
    .name = "OFDM Option 1 MCS2",
    .channels = 21,
    .channel_spacing = 1200000,
    .data_rate = 400000,
    .base_channel = 0,
    .base_freq = 903200000,
    .phy_id = 3,
    .phy_type = PHY_TYPE_OFDM,
    .mcs = 2,
    .scrambler = 1,
  },
};
