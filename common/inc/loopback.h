/***************************************************************************//**
 * @file loopback.h
 * @brief Loopback test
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

#ifndef LOOPBACK__H
#define LOOPBACK__H

#if defined(SL_COMPONENT_CATALOG_PRESENT)
#include <sl_component_catalog.h>
#endif

#include "board_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/***************************************************************************//**
 * @addtogroup loopback Loopback test
 *
 * Shared helpers for the raw audio loopback mode.
 * @{
 ******************************************************************************/

/***************************************************************************//**
 * @brief Start the raw loopback path.
 ******************************************************************************/
void loopback_start(void);

/***************************************************************************//**
 * @brief Stop the raw loopback path.
 ******************************************************************************/
void loopback_stop(void);

#if defined(SL_CATALOG_CLI_PRESENT) && BOARD_MODE_CLI

/***************************************************************************//**
 * @brief Register the loopback CLI commands.
 ******************************************************************************/
void loopback_cli_init(void);

/***************************************************************************//**
 * @brief Unregister the loopback CLI commands.
 ******************************************************************************/
void loopback_cli_deinit(void);

#else

static inline void loopback_cli_init(void)
{
}

static inline void loopback_cli_deinit(void)
{
}

#endif

/** @} (end addtogroup loopback) */

#ifdef __cplusplus
}
#endif

#endif
