/***************************************************************************//**
 * @file pushtotalk.h
 * @brief Push-to-talk control hooks for the superloop.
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

#ifndef PUSHTOTALK__H
#define PUSHTOTALK__H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/***************************************************************************//**
 * @addtogroup pushtotalk Button Driver for Push-To-Talk Operation
 * @{
 ******************************************************************************/

/***************************************************************************//**
 * @brief Initialize push-to-talk support.
 *
 * Prepares the button input, codec state, and any indicator outputs used by the
 * push-to-talk workflow.
 ******************************************************************************/
void pushtotalk_init(void);

/***************************************************************************//**
 * @brief Shut down push-to-talk support.
 *
 * Releases resources that were reserved by `pushtotalk_init()`.
 ******************************************************************************/
void pushtotalk_deinit(void);

/***************************************************************************//**
 * @brief Run one push-to-talk service pass.
 *
 * Call this from the main loop to advance the radio, transmitter, and receiver
 * state machines while push-to-talk is active.
 ******************************************************************************/
void pushtotalk_process(void);

/***************************************************************************//**
 * @brief Consume a pending "start transmitter" event.
 *
 * @return `true` when a transmit-start event was pending and consumed,
 *         `false` otherwise.
 ******************************************************************************/
bool pushtotalk_transmitter_started(void);

/***************************************************************************//**
 * @brief Consume a pending "start receiver" event.
 *
 * @return `true` when a receive-start event was pending and consumed,
 *         `false` otherwise.
 ******************************************************************************/
bool pushtotalk_receiver_started(void);

/***************************************************************************//**
 * @brief Toggle the first activity indicator LED.
 ******************************************************************************/
void pushtotalk_toggle_led0(void);

/***************************************************************************//**
 * @brief Toggle the second activity indicator LED.
 ******************************************************************************/
void pushtotalk_toggle_led1(void);

/** @} (end addtogroup pushtotalk) */

#ifdef __cplusplus
}
#endif

#endif
