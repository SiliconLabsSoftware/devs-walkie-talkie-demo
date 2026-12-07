/***************************************************************************//**
 * @file wake_lock.c
 * @brief Wake lock implementation
 *******************************************************************************
 * # License
 * <b>Copyright 2024 Silicon Laboratories Inc. www.silabs.com</b>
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

#include "wake_lock.h"

#include "wake_lock_config.h"

#if WAKE_LOCK_ENABLE
#if defined(SL_COMPONENT_CATALOG_PRESENT)
#include "sl_component_catalog.h"
#endif
#endif

#if defined(SL_CATALOG_POWER_MANAGER_PRESENT)
volatile unsigned int wake_lock_cnt = 0;
#else
atomic_uint wake_lock_cnt = 0;
#endif

void wake_lock_init(void)
{
  // nothing to do here
}
