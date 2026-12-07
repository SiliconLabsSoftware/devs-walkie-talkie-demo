/***************************************************************************//**
 * @file opustest.h
 * @brief Opus encoder test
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

#ifndef OPUSTEST__H
#define OPUSTEST__H

#if defined(SL_COMPONENT_CATALOG_PRESENT)
#include <sl_component_catalog.h>
#endif

#include "board_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/***************************************************************************//**
 * @addtogroup opustest Opus encoder test
 *
 * CLI-only helpers used to exercise the Opus encoder configuration from the
 * common test application.
 * @{
 ******************************************************************************/

#if defined(SL_CATALOG_CLI_PRESENT) && BOARD_MODE_CLI

/***************************************************************************//**
 * @brief Register the Opus encoder test CLI commands.
 ******************************************************************************/
void opustest_cli_init(void);

/***************************************************************************//**
 * @brief Unregister the Opus encoder test CLI commands.
 ******************************************************************************/
void opustest_cli_deinit(void);

#else

static inline void opustest_cli_init(void)
{
}

static inline void opustest_cli_deinit(void)
{
}

#endif

/** @} (end addtogroup opustest) */

#ifdef __cplusplus
}
#endif

#endif
