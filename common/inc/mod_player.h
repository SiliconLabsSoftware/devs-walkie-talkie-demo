/***************************************************************************//**
 * @file mod_player.h
 * @brief Mod player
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

#ifndef MOD_PLAYER__H
#define MOD_PLAYER__H

#if defined(SL_COMPONENT_CATALOG_PRESENT)
#include <sl_component_catalog.h>
#endif

#include "board_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/***************************************************************************//**
 * @addtogroup mod_player Mod player
 *
 * Helpers for playing tracker module content through the active audio output.
 * @{
 ******************************************************************************/

/***************************************************************************//**
 * @brief Start module playback.
 ******************************************************************************/
void mod_player_start(void);

/***************************************************************************//**
 * @brief Stop module playback.
 ******************************************************************************/
void mod_player_stop(void);

#if defined(SL_CATALOG_CLI_PRESENT) && BOARD_MODE_CLI

/***************************************************************************//**
 * @brief Register the module-player CLI commands.
 ******************************************************************************/
void mod_player_cli_init(void);

/***************************************************************************//**
 * @brief Unregister the module-player CLI commands.
 ******************************************************************************/
void mod_player_cli_deinit(void);

#else

static inline void mod_player_cli_init(void)
{
}

static inline void mod_player_cli_deinit(void)
{
}

#endif

/** @} (end addtogroup mod_player) */

#ifdef __cplusplus
}
#endif

#endif
