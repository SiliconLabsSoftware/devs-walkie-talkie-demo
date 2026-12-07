/***************************************************************************//**
 * @file wake_lock_config.h
 * @brief Wake-lock policy for the application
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

#ifndef WAKE_LOCK_CONFIG__H
#define WAKE_LOCK_CONFIG__H

/** Set to 1 to keep EM2/EM4 sleep blocked while application subsystems hold locks. */
#define WAKE_LOCK_ENABLE                  0U

#endif
