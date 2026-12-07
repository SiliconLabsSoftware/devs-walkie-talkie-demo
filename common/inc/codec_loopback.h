/***************************************************************************//**
 * @file codec_loopback.h
 * @brief Coded Loopback test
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

#ifndef CODEC_LOOPBACK__H
#define CODEC_LOOPBACK__H

#if defined(SL_COMPONENT_CATALOG_PRESENT)
#include <sl_component_catalog.h>
#endif

#include "board_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/***************************************************************************//**
 * @addtogroup codec_loopback Codec Loopback test
 *
 * This helper routes captured audio through the active codec path so the board
 * can verify end-to-end record and playback without using the radio.
 * @{
 ******************************************************************************/

/***************************************************************************//**
 * @brief Start the coded loopback test.
 ******************************************************************************/
void codec_loopback_start(void);

/***************************************************************************//**
 * @brief Stop the coded loopback test.
 ******************************************************************************/
void codec_loopback_stop(void);

#if defined(SL_CATALOG_CLI_PRESENT) && BOARD_MODE_CLI

/***************************************************************************//**
 * @brief Register the codec loopback CLI commands.
 ******************************************************************************/
void codec_loopback_cli_init(void);

/***************************************************************************//**
 * @brief Unregister the codec loopback CLI commands.
 ******************************************************************************/
void codec_loopback_cli_deinit(void);

#else

static inline void codec_loopback_cli_init(void)
{
}

static inline void codec_loopback_cli_deinit(void)
{
}

#endif

/** @} (end addtogroup codec_loopback) */

#ifdef __cplusplus
}
#endif

#endif
