/***************************************************************************//**
 * @file i2scodec_config.h
 * @brief Codec-selection wrapper.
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

#ifndef I2SCODEC_CONFIG__H
#define I2SCODEC_CONFIG__H

#include "board_config.h"

#if BOARD_HAVE_MAX9867
/** MAX9867-specific settings included when that codec is enabled for the board. */
#include "max9867_config.h"
#endif

#if BOARD_HAVE_TAS2505
/** TAS2505-specific settings included when that codec is enabled for the board. */
#include "tas2505_config.h"
#endif

#endif
