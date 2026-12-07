/***************************************************************************//**
 * @file board_config.h
 * @brief Compile-time feature switches for the Kittietalk hardware build.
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

/** Set to 1 when the board uses the USART-based I2S backend. */
#define BOARD_HAVE_I2S                      1U

/** Set to 1 when the board uses the SPI2S audio backend instead of plain I2S. */
#define BOARD_HAVE_SPI2S                    0U

/** Set to 1 when a MAX9867 codec is fitted and should be configured. */
#define BOARD_HAVE_MAX9867                  0U

/** Set to 1 when a TAS2505 codec is fitted and should be configured. */
#define BOARD_HAVE_TAS2505                  1U

/** Set to 1 when the DLC-T1.3CDS#1 display assembly is present. */
#define BOARD_HAVE_DLCT13CDS1               1U

/** Set to 1 when backlight brightness is driven by a timer output. */
#define BOARD_HAVE_BKL_TIMER                1U

/** Set to 1 when the generic board button layer is available. */
#define BOARD_HAVE_BTN                      1U

/** Set to 1 to build the command-line driven application mode. */
#define BOARD_MODE_CLI                      0U

/** Set to 1 to build the tone-transmitter test mode instead of the main app. */
#define BOARD_MODE_TONE_TRANSMITTER         0U

#endif
