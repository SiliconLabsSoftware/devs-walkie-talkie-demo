/***************************************************************************//**
 * @file i2s_common.h
 * @brief Generic I2S-related functions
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

#ifndef I2S_COMMON__H
#define I2S_COMMON__H

#include "i2s_common_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/***************************************************************************//**
 * @addtogroup i2s_common Generic I2S-related functions
 *
 * Shared I2S helpers that sit above the board-specific low-level audio
 * transport implementation.
 * @{
 ******************************************************************************/

/** @brief No main clock is provided to the external codec. */
#define I2S_MCLK_SOURCE_NONE                0U

/** @brief The external codec receives its main clock from another source. */
#define I2S_MCLK_SOURCE_EXTERNAL            1U

/** @brief The host peripheral generates the codec main clock locally. */
#define I2S_MCLK_SOURCE_INTERNAL            2U

#if (I2S_BITS_PER_SLOT != 8U) && (I2S_BITS_PER_SLOT != 16U) && (I2S_BITS_PER_SLOT != 32U)
#error "Only 8-bit, 16-bit and 32-bit I2S slots are supported!"
#endif

#if (I2S_BITS_PER_SAMPLE != 8U) && (I2S_BITS_PER_SAMPLE != 16U) && (I2S_BITS_PER_SAMPLE != 24U) && (I2S_BITS_PER_SAMPLE != 32U)
#error "Only 8-bit, 16-bit, 24-bit and 32-bit I2S samples are supported!"
#endif

#if (I2S_BITS_PER_SAMPLE > I2S_BITS_PER_SLOT)
#error "I2S sample size cannot be larger than the data size!"
#endif

/***************************************************************************//**
 * @brief Run a simple constant-pattern playback test.
 *
 * Queues repeated fixed PCM data blocks and starts playback.
 ******************************************************************************/
void i2s_test_playback(void);

/** @} (end addtogroup i2s_common) */

#ifdef __cplusplus
}
#endif

#endif
