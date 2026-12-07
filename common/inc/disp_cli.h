/***************************************************************************//**
 * @file disp_cli.h
 * @brief Display CLI interface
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

#ifndef DISP_CLI__H
#define DISP_CLI__H

#if defined(SL_COMPONENT_CATALOG_PRESENT)
#include <sl_component_catalog.h>
#endif

#include "board_config.h"

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/***************************************************************************//**
 * @addtogroup disp_cli Display CLI
 *
 * CLI entry points for exercising the shared display subsystem.
 * @{
 ******************************************************************************/

#if defined(SL_CATALOG_CLI_PRESENT) && BOARD_MODE_CLI

/***************************************************************************//**
 * @brief Initialize the display CLI.
 *
 * Acquires the display framebuffer, registers the display completion callback
 * and registers the CLI command group.
 *
 * @return `true` if the module is ready for use, `false` otherwise.
 ******************************************************************************/
bool disp_cli_init(void);

/***************************************************************************//**
 * @brief Deinitialize the display CLI.
 *
 * Unregisters the display completion callback and releases the module state.
 *
 * @return `true` if the module is inactive, `false` otherwise.
 ******************************************************************************/
bool disp_cli_deinit(void);

#else

static inline bool disp_cli_init(void)
{
  return true;
}

static inline bool disp_cli_deinit(void)
{
  return true;
}

#endif

/** @} (end addtogroup disp_cli) */

#ifdef __cplusplus
}
#endif

#endif
