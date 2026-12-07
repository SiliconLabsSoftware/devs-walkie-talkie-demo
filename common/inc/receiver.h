/***************************************************************************//**
 * @file receiver.h
 * @brief Audio receiver, decoder and player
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

#ifndef RECEIVER__H
#define RECEIVER__H

#ifdef __cplusplus
extern "C" {
#endif

/***************************************************************************//**
 * @addtogroup receiver Audio Receiver, Decoder and Player
 *
 * Runtime helpers that drive the receive side of the push-to-talk workflow.
 * @{
 ******************************************************************************/

/***************************************************************************//**
 * @brief Stop the active receiver session.
 *
 * Requests RX shutdown, drains pending radio events, detaches the receiver
 * callback and stops audio playback.
 ******************************************************************************/
void receiver_stop(void);

/***************************************************************************//**
 * @brief Execute one receiver state-machine iteration.
 *
 * Starts reception when a push-to-talk receive event is pending.
 ******************************************************************************/
void receiver_process(void);

/** @} (end addtogroup receiver) */

#ifdef __cplusplus
}
#endif

#endif
