/***************************************************************************//**
 * @file btn_baremetal.h
 * @brief Bare-metal backend of button handling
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

#ifndef BTN_BAREMETAL__H
#define BTN_BAREMETAL__H

#include <cmsis_compiler.h>

#include "system.h"

#if defined(__cplusplus)
extern "C" {
#endif

/***************************************************************************//**
 * @addtogroup btn Button handling
 * @{
 ******************************************************************************/

/***************************************************************************//**
 * @addtogroup btn_baremetal Bare-metal backend of button handling
 *
 * Backend hooks selected when `BTN_BACKEND == BTN_BACKEND_BAREMETAL`.
 * The bare-metal backend adds no extra synchronization and relies on the
 * generic driver plus interrupt and sleeptimer callbacks for event delivery.
 * @{
 ******************************************************************************/

#if !defined(DOXY_DOC_ONLY)

/***************************************************************************//**
 * @brief Validate that the current execution context may use button APIs.
 *
 * The bare-metal backend adds no extra context restriction beyond the public
 * API contract documented in `btn.h`.
 *
 * @return `true`.
 ******************************************************************************/
__STATIC_INLINE bool btn_check_context(void)
{
  return true;
}

/***************************************************************************//**
 * @brief Briefly yield while teardown waits for callbacks to finish.
 *
 * The bare-metal backend cannot sleep here because timeout handling depends on
 * background interrupt activity.
 ******************************************************************************/
__STATIC_INLINE void btn_relax(void)
{
  // Cannot use __WFE() because timeout detection would break.
  // Have to make the timeout detection in the backends active
  //  by using a background interrupt/event.
  __COMPILER_BARRIER();
}

#endif

/** @} (end addtogroup btn_baremetal) */
/** @} (end addtogroup btn) */

#if defined(__cplusplus)
}
#endif

#endif // BTN_BAREMETAL__H
