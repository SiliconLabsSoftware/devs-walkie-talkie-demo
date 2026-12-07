/***************************************************************************//**
 * @file transmitter.h
 * @brief Audio recorder, encoder and transmitter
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

#ifndef TRANSMITTER__H
#define TRANSMITTER__H

#ifdef __cplusplus
extern "C" {
#endif

/***************************************************************************//**
 * @addtogroup transmitter Audio Recorder, Encoder and Transmitter
 *
 * Runtime helpers that drive the transmit side of the push-to-talk workflow.
 * @{
 ******************************************************************************/

/***************************************************************************//**
 * @brief Stop the active transmitter session.
 *
 * Stops audio recording, drains pending TX activity, releases queued packets,
 * discards pending recording buffers and restores default radio callbacks.
 ******************************************************************************/
void transmitter_stop(void);

/***************************************************************************//**
 * @brief Execute one transmitter state-machine iteration.
 *
 * Starts recording/transmit path when push-to-talk requests TX, sends queued
 * packets when radio is ready, and encodes freshly recorded audio buffers.
 ******************************************************************************/
void transmitter_process(void);

/** @} (end addtogroup transmitter) */

#ifdef __cplusplus
}
#endif

#endif
