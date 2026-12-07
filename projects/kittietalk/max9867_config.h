/***************************************************************************//**
 * @file max9867_config.h
 * @brief Configuration of the MAX9867 I2S audio codec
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

// Should only be enabled when clock ratio guarantees are known.
#define MAX9867_ALLOW_FIXED_FREQ_MODE          0U

#define MAX9867_VOICE_MODE                     0U

#define MAX9867_FILTERS_ENABLED                0U

#endif
