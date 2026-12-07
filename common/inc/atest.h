/***************************************************************************//**
 * @file atest.h
 * @brief Audio test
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

#ifndef ATEST__H
#define ATEST__H

#include "board_config.h"

#if defined(SL_COMPONENT_CATALOG_PRESENT)
#include <sl_component_catalog.h>
#endif

#ifdef __cplusplus
extern "C" {
#endif

/***************************************************************************//**
 * @addtogroup atest Audio test
 *
 * Helpers for running the standalone audio test mode from the shared CLI
 * command set.
 * @{
 ******************************************************************************/

/***************************************************************************//**
 * @brief Start the standalone audio test.
 ******************************************************************************/
void atest_start(void);

/***************************************************************************//**
 * @brief Stop the standalone audio test.
 ******************************************************************************/
void atest_stop(void);

#if defined(SL_CATALOG_CLI_PRESENT) && BOARD_MODE_CLI

/***************************************************************************//**
 * @brief Register the audio-test CLI commands.
 ******************************************************************************/
void atest_cli_init(void);

/***************************************************************************//**
 * @brief Unregister the audio-test CLI commands.
 ******************************************************************************/
void atest_cli_deinit(void);

#else

static inline void atest_cli_init(void)
{
}
static inline void atest_cli_deinit(void)
{
}

#endif

/** @} (end addtogroup atest) */

#ifdef __cplusplus
}
#endif

#endif
