/***************************************************************************//**
 * @file power_control.h
 * @brief Power-button and hold-rail control APIs.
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

#ifndef POWER_CONTROL__H
#define POWER_CONTROL__H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/***************************************************************************//**
 * @addtogroup power_control Power control interface
 * @{
 ******************************************************************************/

/***************************************************************************//**
 * @brief Initialize the power-control subsystem.
 *
 * @return `true` when the power button and hold output were prepared
 *         successfully, `false` otherwise.
 ******************************************************************************/
bool power_control_init(void);

/***************************************************************************//**
 * @brief Deinitialize the power-control subsystem.
 *
 * @return `true` when the subsystem is now inactive or was already inactive,
 *         `false` otherwise.
 ******************************************************************************/
bool power_control_deinit(void);

/***************************************************************************//**
 * @brief Block until the first valid power-on event is observed.
 *
 * This is typically used during startup so the application waits for the user
 * to request power before continuing initialization.
 ******************************************************************************/
void power_state_wait_power_on(void);

/***************************************************************************//**
 * @brief Process pending power-state changes.
 *
 * Call this from the main loop to handle both power-on and power-off requests,
 * including hold-rail updates and immediate UI shutdown work such as blanking
 * the display backlight.
 ******************************************************************************/
void power_state_check(void);

/** @} (end addtogroup power_control) */

#ifdef __cplusplus
}
#endif

#endif
