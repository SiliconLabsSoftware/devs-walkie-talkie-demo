/***************************************************************************//**
 * @file max9867_config.h
 * @brief MAX9867 codec options used by the audio path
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

#ifndef MAX9867_CONFIG__H
#define MAX9867_CONFIG__H

/** Set to 1 only when the clock ratios are known to match the fixed-frequency mode requirements. */
#define MAX9867_ALLOW_FIXED_FREQ_MODE          0U

/** Set to 1 to use the codec's voice-oriented filter mode instead of the music path. */
#define MAX9867_VOICE_MODE                     0U

/** Set to 1 to keep the MAX9867 input and output filters enabled. */
#define MAX9867_FILTERS_ENABLED                1U

#endif
