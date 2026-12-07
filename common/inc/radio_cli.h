/***************************************************************************//**
 * @file radio_cli.h
 * @brief Command-line interface for radio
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

#ifndef RADIO_CLI__H
#define RADIO_CLI__H

#if defined(SL_COMPONENT_CATALOG_PRESENT)
#include <sl_component_catalog.h>
#endif

#include "board_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/***************************************************************************//**
 * @addtogroup radio_cli Command-line interface for radio
 *
 * CLI entry points for inspecting and controlling the shared radio layer.
 * @{
 ******************************************************************************/

#if defined(SL_CATALOG_CLI_PRESENT) && BOARD_MODE_CLI
/***************************************************************************//**
 * @brief Initialize CLI command registration for radio.
 *
 * Registers the radio command group into the Silicon Labs CLI instance.
 ******************************************************************************/
void radio_cli_init(void);

/***************************************************************************//**
 * @brief Deinitialize CLI command registration for radio.
 *
 * Removes the radio command group from the Silicon Labs CLI instance.
 ******************************************************************************/
void radio_cli_deinit(void);
#else
/***************************************************************************//**
 * @brief Initialize CLI command registration for radio.
 *
 * Stub implementation used when the CLI component is not included.
 ******************************************************************************/
static inline void radio_cli_init(void)
{
}

/***************************************************************************//**
 * @brief Deinitialize CLI command registration for radio.
 *
 * Stub implementation used when the CLI component is not included.
 ******************************************************************************/
static inline void radio_cli_deinit(void)
{
}
#endif

/** @} (end addtogroup radio_cli) */

#ifdef __cplusplus
}
#endif

#endif
