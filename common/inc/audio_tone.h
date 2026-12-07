/***************************************************************************//**
 * @file audio_tone.h
 * @brief Simple audio tone player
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

#ifndef AUDIO_TONE__H
#define AUDIO_TONE__H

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
 * @addtogroup audio_tone Audio tone
 *
 * Small tone-generation helpers used by the shared audio tests and tone
 * transmitter path.
 * @{
 ******************************************************************************/

/***************************************************************************//**
 * @brief Reset the tone generator to its initial phase and state.
 ******************************************************************************/
void tone_reset(void);

/***************************************************************************//**
 * @brief Fill a PCM buffer with the next generated tone samples.
 *
 * @param[out] buf Destination buffer for interleaved PCM samples.
 * @param[in] len Number of 16-bit sample values to write to `buf`.
 ******************************************************************************/
void tone_fill_buffer(int16_t *buf, size_t len);

/***************************************************************************//**
 * @brief Start tone generation.
 ******************************************************************************/
void tone_start(void);

/***************************************************************************//**
 * @brief Stop tone generation.
 ******************************************************************************/
void tone_stop(void);

#if defined(SL_CATALOG_CLI_PRESENT) && BOARD_MODE_CLI

/***************************************************************************//**
 * @brief Register the tone-generator CLI commands.
 ******************************************************************************/
void tone_cli_init(void);

/***************************************************************************//**
 * @brief Unregister the tone-generator CLI commands.
 ******************************************************************************/
void tone_cli_deinit(void);

#else

static inline void tone_cli_init(void)
{
}

static inline void tone_cli_deinit(void)
{
}

#endif

/** @} (end addtogroup audio_tone) */

#ifdef __cplusplus
}
#endif

#endif
