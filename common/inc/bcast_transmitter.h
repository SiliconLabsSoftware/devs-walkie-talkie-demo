/***************************************************************************//**
 * @file bcast_transmitter.h
 * @brief Audio broadcast transmitter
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

#ifndef BCAST_TRANSMITTER__H
#define BCAST_TRANSMITTER__H

#ifdef __cplusplus
extern "C" {
#endif

/***************************************************************************//**
 * @addtogroup bcast_transmitter Audio Broadcast Transmitter
 *
 * Helpers for the transmit side of the one-to-many broadcast audio demo and
 * its tone-generator variant.
 * @{
 ******************************************************************************/

/***************************************************************************//**
 * @brief Start broadcast transmission.
 *
 * Initializes transmitter state, configures periodic scheduling timer and
 * installs radio callbacks used by the broadcast TX pipeline.
 ******************************************************************************/
void bcast_transmitter_start(void);

/***************************************************************************//**
 * @brief Stop broadcast transmission.
 *
 * Stops scheduling, drains in-flight radio activity, flushes pending TX
 * packets and restores default radio callbacks.
 ******************************************************************************/
void bcast_transmitter_stop(void);

/***************************************************************************//**
 * @brief Process one transmitter iteration.
 *
 * Tries to send one queued packet when the scheduler permits it and keeps the
 * TX queue filled with newly assembled broadcast frames.
 ******************************************************************************/
void bcast_transmitter_process(void);

/***************************************************************************//**
 * @brief Run the broadcast transmitter session loop.
 *
 * Pauses the CLI console, starts transmission, repeatedly processes radio and
 * TX work until user/stop condition, then restores console and radio state.
 ******************************************************************************/
void bcast_transmitter_mainloop(void);

/***************************************************************************//**
 * @brief Start tone transmission.
 *
 * Initializes transmitter state, configures periodic scheduling timer and
 * installs radio callbacks used by the broadcast TX pipeline.
 ******************************************************************************/
void tone_transmitter_start(void);

/***************************************************************************//**
 * @brief Stop tone transmission.
 *
 * Stops scheduling, drains in-flight radio activity, flushes pending TX
 * packets and restores default radio callbacks.
 ******************************************************************************/
void tone_transmitter_stop(void);

/***************************************************************************//**
 * @brief Execute one tone transmitter state-machine iteration.
 *
 * Starts tone generation, sends queued packets when radio is ready,
 * and encodes freshly generated audio buffers.
 ******************************************************************************/
void tone_transmitter_process(void);

/***************************************************************************//**
 * @brief Run the tone transmitter session loop.
 *
 * Pauses the CLI console, starts transmission, repeatedly processes radio and
 * TX work until user/stop condition, then restores console and radio state.
 ******************************************************************************/
void tone_transmitter_mainloop(void);

/** @} (end addtogroup bcast_transmitter) */

#ifdef __cplusplus
}
#endif

#endif
