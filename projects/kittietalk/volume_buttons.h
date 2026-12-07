/***************************************************************************//**
 * @file volume_buttons.h
 * @brief Optional volume button frontend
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

#ifndef VOLUME_BUTTONS__H
#define VOLUME_BUTTONS__H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/***************************************************************************//**
 * @brief Initialize the optional volume button frontend.
 *
 * Initializes the shared volume control core and then enables the owned button
 * inputs used to drive it.
 *
 * @return `true` when the frontend is ready for use or was already
 *         initialized, `false` otherwise.
 ******************************************************************************/
bool volume_buttons_init(void);

/***************************************************************************//**
 * @brief Deinitialize the optional volume button frontend.
 *
 * Disables the owned button inputs and tears down the shared volume control
 * core.
 *
 * @return `true` when the frontend is deinitialized or was already inactive,
 *         `false` otherwise.
 ******************************************************************************/
bool volume_buttons_deinit(void);

#ifdef __cplusplus
}
#endif

#endif
