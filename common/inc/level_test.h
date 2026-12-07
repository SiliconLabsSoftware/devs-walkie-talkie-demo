/***************************************************************************//**
 * @file level_test.h
 * @brief Playback level test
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

#ifndef LEVEL_TEST__H
#define LEVEL_TEST__H

#if defined(SL_COMPONENT_CATALOG_PRESENT)
#include <sl_component_catalog.h>
#endif

#include <stdint.h>
#include <stdlib.h>

#include "board_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/***************************************************************************//**
 * @addtogroup level_test Playback level test
 *
 * Tests for playback level measurement with custom ppm and resampling for
 * compensation.
 * @{
 ******************************************************************************/

#if defined(SL_CATALOG_CLI_PRESENT) && BOARD_MODE_CLI

/***************************************************************************//**
 * @brief Register the tone-generator CLI commands.
 ******************************************************************************/
void ltest_cli_init(void);

/***************************************************************************//**
 * @brief Unregister the tone-generator CLI commands.
 ******************************************************************************/
void ltest_cli_deinit(void);

#else

static inline void ltest_cli_init(void)
{
}

static inline void ltest_cli_deinit(void)
{
}

#endif

/** @} (end addtogroup level_test) */

#ifdef __cplusplus
}
#endif

#endif
