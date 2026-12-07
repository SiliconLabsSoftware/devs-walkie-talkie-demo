/***************************************************************************//**
 * @file bkl.h
 * @brief Interface for backlight control drivers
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

#ifndef BKL__H
#define BKL__H

#include "board_config.h"

#include "sl_compiler.h"

#include <stdbool.h>
#include <stdint.h>

#if defined(__cplusplus)
extern "C" {
#endif

/***************************************************************************//**
 * @addtogroup bkl Generic backlight control
 *
 * Thin wrapper around the selected backlight-control backend.
 * @{
 ******************************************************************************/

#if BOARD_HAVE_BKL_TIMER

/***************************************************************************//**
 * @brief Initialize the selected backlight control backend.
 *
 * @return `true` if the backlight control interface is ready.
 * @return `false` if low-level initialization failed.
 ******************************************************************************/
bool bkl_init(void);

/***************************************************************************//**
 * @brief Deinitialize the selected backlight control backend.
 *
 * @return `true` if shutdown finished, or if the backend was already idle.
 * @return `false` if one or more resources could not be released.
 *
 * @note The function is not concurrency-safe, and it is up to the application
 *       to guarantee that the function is not called while any of the
 *       backlight control operations are in progress.
 ******************************************************************************/
bool bkl_deinit(void);

#else

__STATIC_INLINE bool bkl_init(void)
{
  return true;
}

__STATIC_INLINE bool bkl_deinit(void)
{
  return true;
}

#endif

/** @} (end addtogroup bkl) */

#if defined(__cplusplus)
}
#endif

#endif
