/***************************************************************************//**
 * @file radio_config.h
 * @brief PRS routing used by the radio bring-up code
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

#ifndef RADIO_CONFIG__H
#define RADIO_CONFIG__H

/** PRS channel used to expose the RX timing-detect signal. */
#define RX_TIMDET_PRS                     1U
/** PRS channel used while the radio is actively transmitting or receiving. */
#define RADIO_ACTIVE_PRS                  4U
/** PRS channel used to expose RX preamble detection. */
#define RX_PREDET_PRS                     5U
/** PRS channel used to expose RX active state. */
#define RX_ACTIVE_PRS                     8U
/** PRS channel used to expose TX active state. */
#define TX_ACTIVE_PRS                     9U
/** PRS channel used to expose the TX sync-sent event. */
#define TX_SYNCSENT_PRS                   10U
/** PRS channel used to expose RX frame detection. */
#define RX_FRAMEDET_PRS                   11U

#endif
