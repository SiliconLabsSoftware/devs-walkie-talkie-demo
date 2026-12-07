/***************************************************************************//**
 * @file bcast_cli.h
 * @brief Command-line interface for broadcast transmitter and receiver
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

#ifndef BCAST_CLI__H
#define BCAST_CLI__H

#if defined(SL_COMPONENT_CATALOG_PRESENT)
#include <sl_component_catalog.h>
#endif

#include "board_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/***************************************************************************//**
 * @addtogroup bcast_cli Command-line interface for broadcast transmitter and receiver
 *
 * CLI entry points for the shared broadcast TX and RX demo modes.
 * @{
 ******************************************************************************/

#if defined(SL_CATALOG_CLI_PRESENT) && BOARD_MODE_CLI

/***************************************************************************//**
 * @brief Initialize CLI command registration for broadcast TX/RX.
 *
 * Registers the broadcast TX/RX command group into the Silicon Labs CLI instance.
 * This function is available only when the CLI component is present.
 ******************************************************************************/
void bcast_cli_init(void);

/***************************************************************************//**
 * @brief Deinitialize CLI command registration for broadcast TX/RX.
 *
 * Removes the broadcast TX/RX command group from the Silicon Labs CLI instance.
 * This function is available only when the CLI component is present.
 ******************************************************************************/
void bcast_cli_deinit(void);

#else

/***************************************************************************//**
 * @brief Initialize CLI command registration for broadcast TX/RX.
 *
 * Stub implementation used when the CLI component is not included.
 ******************************************************************************/
static inline void bcast_cli_init(void)
{
}

/***************************************************************************//**
 * @brief Deinitialize CLI command registration for broadcast TX/RX.
 *
 * Stub implementation used when the CLI component is not included.
 ******************************************************************************/
static inline void bcast_cli_deinit(void)
{
}

#endif

/** @} (end addtogroup bcast_cli) */

#ifdef __cplusplus
}
#endif

#endif
