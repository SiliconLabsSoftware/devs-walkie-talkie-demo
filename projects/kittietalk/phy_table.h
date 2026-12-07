/***************************************************************************//**
 * @file phy_table.h
 * @brief Supported radio PHY profiles and lookup table.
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

#ifndef PHY_TABLE__H
#define PHY_TABLE__H

#include "phy.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Identifiers used to select an entry from `phy_table`. */
typedef enum phy_id {
  PHY_ID_2MSK_RAW,             ///< 2-FSK/2MSK without spreading or FEC.
  PHY_ID_2MSK_2x_DSSS_8,       ///< 2-FSK/2MSK with 2x DSSS with code length=8.
  PHY_ID_2MSK_FEC,             ///< 2-FSK/2MSK with FEC.
  PHY_ID_2MSK_4x_DSSS_8,       ///< 2-FSK/2MSK with 4x DSSS with code length=8.
  PHY_ID_2MSK_4x_DSSS_16,      ///< 2-FSK/2MSK with 4x DSSS with code length=16.
  PHY_ID_2MSK_FEC_2x_DSSS_8,   ///< 2-FSK/2MSK with FEC and 2x DSSS with code length=8.

  PHY_ID_4MSK_RAW,             ///< 4-FSK/4MSK without spreading or FEC.
  PHY_ID_4MSK_2x_DSSS_8,       ///< 4-FSK/4MSK with 2x DSSS with code length=8.
  PHY_ID_4MSK_FEC,             ///< 4-FSK/4MSK with FEC.
  PHY_ID_4MSK_4x_DSSS_8,       ///< 4-FSK/4MSK with 4x DSSS with code length=8.
  PHY_ID_4MSK_4x_DSSS_16,      ///< 4-FSK/4MSK with 4x DSSS with code length=16.
  PHY_ID_4MSK_FEC_2x_DSSS_8,   ///< 4-FSK/4MSK with FEC and 2x DSSS with code length=8.

  PHY_ID_OQPSK_RAW,            ///< O-QPSK without DSSS/FEC extension.
  PHY_ID_OQPSK_4x_DSSS_8,      ///< O-QPSK with 4x DSSS with code length=8.
  PHY_ID_OQPSK_4x_DSSS_16,     ///< O-QPSK with 4x DSSS with code length=16.
  PHY_ID_OQPSK_FEC_2x_DSSS_8,  ///< O-QPSK with FEC and 2x DSSS with code length=8.
  PHY_ID_OQPSK_8x_DSSS_8,      ///< O-QPSK with 8x DSSS with code length=8.
  PHY_ID_OQPSK_8x_DSSS_16,     ///< O-QPSK with 8x DSSS with code length=16.
  PHY_ID_OQPSK_8x_DSSS_32,     ///< O-QPSK with 8x DSSS with code length=32.
  PHY_ID_OQPSK_FEC_4x_DSSS_8,  ///< O-QPSK with FEC and 4x DSSS with code length=8.
  PHY_ID_OQPSK_FEC_4x_DSSS_16, ///< O-QPSK with FEC and 4x DSSS with code length=16.

  PHY_ID_COUNT,                ///< Number of supported PHY profiles.
} phy_id_t;

/** PHY profile selected when the application does not choose one explicitly. */
#define PHY_ID_DEFAULT                      PHY_ID_OQPSK_8x_DSSS_32

/** Lookup table that maps each `phy_id_t` value to its runtime PHY description. */
extern const phy_info_t phy_table[PHY_ID_COUNT];

#ifdef __cplusplus
}
#endif

#endif
