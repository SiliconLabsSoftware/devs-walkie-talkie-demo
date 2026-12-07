/***************************************************************************//**
 * @file bcast_receiver.h
 * @brief Audio broadcast receiver, decoder and player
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

#ifndef BCAST_RECEIVER__H
#define BCAST_RECEIVER__H

#ifdef __cplusplus
extern "C" {
#endif

/***************************************************************************//**
 * @addtogroup bcast_receiver Audio Broadcast Receiver, Decoder and Player
 *
 * Helpers for the receive side of the one-to-many broadcast audio demo.
 * @{
 ******************************************************************************/

/***************************************************************************//**
 * @brief Start broadcast reception.
 *
 * Initializes receiver state, installs the RX callback and starts radio RX
 * using the currently selected PHY settings.
 ******************************************************************************/
void bcast_receiver_start(void);

/***************************************************************************//**
 * @brief Stop broadcast reception.
 *
 * Requests RX shutdown, drains pending radio events, detaches the RX callback
 * and stops the audio playback pipeline.
 ******************************************************************************/
void bcast_receiver_stop(void);

/***************************************************************************//**
 * @brief Run the broadcast receiver session loop.
 *
 * Initializes decoder resources, pauses the CLI console while receiving,
 * executes the RX processing loop until user/stop condition, then restores
 * console and radio state before returning.
 ******************************************************************************/
void bcast_receiver_mainloop(void);

/** @} (end addtogroup bcast_receiver) */

#ifdef __cplusplus
}
#endif

#endif
