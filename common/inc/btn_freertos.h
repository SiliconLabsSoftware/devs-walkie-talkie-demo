/***************************************************************************//**
 * @file btn_freertos.h
 * @brief FreeRTOS backend of button handling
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

#ifndef BTN_FREERTOS__H
#define BTN_FREERTOS__H

#include "system.h"

#include "FreeRTOS.h"
#include "task.h"

#include <cmsis_compiler.h>

#if defined(__cplusplus)
extern "C" {
#endif

/***************************************************************************//**
 * @addtogroup btn Button handling
 * @{
 ******************************************************************************/

/***************************************************************************//**
 * @addtogroup btn_freertos FreeRTOS backend of button handling
 *
 * Backend hooks selected when `BTN_BACKEND == BTN_BACKEND_FREERTOS`.
 * The FreeRTOS backend rejects contexts where blocking would be illegal and
 * yields briefly while teardown waits for callback delivery to quiesce.
 * @{
 ******************************************************************************/

#if !defined(DOXY_DOC_ONLY)

/***************************************************************************//**
 * @brief Poll backend-owned buttons if a backend requires explicit polling.
 *
 * The current FreeRTOS backend dispatches directly from interrupt and timer
 * callbacks, so this hook is a no-op.
 ******************************************************************************/
__STATIC_INLINE void btn_check_buttons(void)
{
}

/***************************************************************************//**
 * @brief Yield briefly while teardown waits for callbacks to finish.
 *
 * Sleeps for one tick only when the scheduler is running in thread mode.
 ******************************************************************************/
__STATIC_INLINE void btn_relax(void)
{
  __COMPILER_BARRIER();

  if (__get_IPSR() != 0 || xTaskGetSchedulerState() != taskSCHEDULER_RUNNING) {
    return;
  }

  vTaskDelay(1);
}

/***************************************************************************//**
 * @brief Validate that the current execution context may use button APIs.
 *
 * @return `true` in thread mode while the scheduler is not suspended,
 *         `false` otherwise.
 ******************************************************************************/
__STATIC_INLINE bool btn_check_context(void)
{
  return (__get_IPSR() == 0) && (xTaskGetSchedulerState() != taskSCHEDULER_SUSPENDED);
}

#endif

/** @} (end addtogroup btn_freertos) */
/** @} (end addtogroup btn) */

#if defined(__cplusplus)
}
#endif

#endif // BTN_FREERTOS__H
