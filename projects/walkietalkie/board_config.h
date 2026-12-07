/***************************************************************************//**
 * @file board_config.h
 * @brief Compile-time feature switches for the build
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

#ifndef BOARD_CONFIG__H
#define BOARD_CONFIG__H

/** Set to 1 when the board uses the SPI2S audio backend. */
#define BOARD_HAVE_SPI2S                    1U

/** Set to 1 when a MAX9867 codec is fitted and should be configured. */
#define BOARD_HAVE_MAX9867                  1U

/** Set to 1 when the generic board button layer is available. */
#define BOARD_HAVE_BTN                      0U

/** Set to 1 to build the command-line driven application mode. */
#define BOARD_MODE_CLI                      1U

#endif
