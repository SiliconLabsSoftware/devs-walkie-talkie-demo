/***************************************************************************//**
 * @file i2scodec_cli.h
 * @brief Command-line interface for controlling the I2S codec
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

#ifndef I2SCODEC_CLI__H
#define I2SCODEC_CLI__H

#if defined(SL_COMPONENT_CATALOG_PRESENT)
#include <sl_component_catalog.h>
#endif

#include "board_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/***************************************************************************//**
 * @addtogroup i2scodec_cli Command Line Interface for the I2S codec
 *
 * CLI entry points for inspecting and tuning the active external audio codec.
 * @{
 ******************************************************************************/

#if defined(SL_CATALOG_CLI_PRESENT) && BOARD_MODE_CLI

/***************************************************************************//**
 * @brief Register the CLI commands related to the I2S codec.
 *
 * Registers the i2scodec command group into the Silicon Labs CLI instance.
 * This function is available only when the CLI component is present.
 ******************************************************************************/
void i2scodec_cli_init(void);

/***************************************************************************//**
 * @brief Deinitialize CLI command registration for the I2S codec.
 *
 * Removes the i2scodec command group from the Silicon Labs CLI instance.
 * This function is available only when the CLI component is present.
 ******************************************************************************/
void i2scodec_cli_deinit(void);

#else

/***************************************************************************//**
 * @brief Register the CLI commands related to the I2S codec.
 *
 * Stub implementation used when the CLI component is not included.
 ******************************************************************************/
static inline void i2scodec_cli_init(void)
{
}

/***************************************************************************//**
 * @brief Deinitialize CLI command registration for the I2S codec.
 *
 * Stub implementation used when the CLI component is not included.
 ******************************************************************************/
static inline void i2scodec_cli_deinit(void)
{
}

#endif

/** @} (end addtogroup i2scodec_cli) */

#ifdef __cplusplus
}
#endif

#endif
