/***************************************************************************//**
 * @file bench.h
 * @brief Codec benchmarking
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

#ifndef BENCH__H
#define BENCH__H

#if defined(SL_COMPONENT_CATALOG_PRESENT)
#include <sl_component_catalog.h>
#endif

#include "board_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/***************************************************************************//**
 * @addtogroup bench Codec benchmarking
 *
 * CLI helpers that measure encoder settings across the bundled benchmark data
 * set.
 * @{
 ******************************************************************************/

/***************************************************************************//**
 * @brief Run codec benchmarking.
 *
 * Runs the codec benchmarking for all codec profiles and data entries.
 ******************************************************************************/
void run_codec_profiles(void);

#if defined(SL_CATALOG_CLI_PRESENT) && BOARD_MODE_CLI

/***************************************************************************//**
 * @brief Initialize codec benchmarking.
 *
 * Registers the codec benchmarking command group into the Silicon Labs CLI instance.
 * This function is available only when the CLI component is present.
 ******************************************************************************/
void bench_cli_init(void);

/***************************************************************************//**
 * @brief Deinitialize CLI command registration for codec benchmarking.
 *
 * Removes the codec benchmarking command group from the Silicon Labs CLI instance.
 * This function is available only when the CLI component is present.
 ******************************************************************************/
void bench_cli_deinit(void);

#else

/***************************************************************************//**
 * @brief Initialize CLI command registration for codec benchmarking.
 *
 * Stub implementation used when the CLI component is not included.
 ******************************************************************************/
static inline void bench_cli_init(void)
{
  // dummy implementation
}

/***************************************************************************//**
 * @brief Deinitialize CLI command registration for codec benchmarking.
 *
 * Stub implementation used when the CLI component is not included.
 ******************************************************************************/
static inline void bench_cli_deinit(void)
{
  // dummy implementation
}

#endif

/** @} (end addtogroup bench) */

#ifdef __cplusplus
}
#endif

#endif
