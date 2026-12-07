/***************************************************************************//**
 * @file tas2505_config.h
 * @brief TAS2505 codec options used by the audio path.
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

#ifndef TAS2505_CONFIG__H
#define TAS2505_CONFIG__H

/** DAC power-tune preset applied during codec initialization. */
#define TAS2505_DAC_POWERTUNE                  TAS2505_DAC_MODE_PTM_P3_P4

/** Set to 1 to auto-enable the high-performance DAC mode for wider sample widths. */
#define TAS2505_DAC_ENABLE_HIGH_PERFORMANCE    0U

/** Processing block instruction set loaded into the TAS2505 DAC path. */
#define TAS2505_DAC_INSTRUCTION_SET            TAS2505_DACINSTRSET_PRB_P1

/** Input routing selected for playback into the DAC signal chain. */
#define TAS2505_INPUT_ROUTING                  TAS2505_INPUT_DOWNMIX_TO_MASTER

/** Output mix routed to the codec's analog DAC outputs. */
#define TAS2505_DAC_OUTPUT                     TAS2505_DAC_OUTPUT_DOWNMIX_TO_MASTER

/** Set to 1 when the configured PLL input or output requires the high range. */
#define TAS2505_PLL_HIGH_RANGE                 0U

/** Set to 1 to enable accessory-detect features during startup. */
#define TAS2505_DETECT_ENABLE                  0U

#endif
