/***************************************************************************//**
 * @file rec.h
 * @brief Simple recorder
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

#ifndef REC__H
#define REC__H

#if defined(SL_COMPONENT_CATALOG_PRESENT)
#include <sl_component_catalog.h>
#endif

#include "board_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/***************************************************************************//**
 * @addtogroup rec Recorder
 *
 * Simple record-only test helpers shared by the demo applications.
 * @{
 ******************************************************************************/

/***************************************************************************//**
 * @brief Start the recorder test path.
 ******************************************************************************/
void rec_start(void);

/***************************************************************************//**
 * @brief Stop the recorder test path.
 ******************************************************************************/
void rec_stop(void);

#if defined(SL_CATALOG_CLI_PRESENT) && BOARD_MODE_CLI

/***************************************************************************//**
 * @brief Register the recorder CLI commands.
 ******************************************************************************/
void rec_cli_init(void);

/***************************************************************************//**
 * @brief Unregister the recorder CLI commands.
 ******************************************************************************/
void rec_cli_deinit(void);

#else

static inline void rec_cli_init(void)
{
}

static inline void rec_cli_deinit(void)
{
}

#endif

/** @} (end addtogroup rec) */

#ifdef __cplusplus
}
#endif

#endif
