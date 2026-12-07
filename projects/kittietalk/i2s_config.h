/***************************************************************************//**
 * @file i2s_config.h
 * @brief Peripheral assignments for the I2S backend.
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

#ifndef I2S_CONFIG__H
#define I2S_CONFIG__H

#include "i2s_common_config.h"

/***************************************************************************//**
 * @brief Set to 1 to generate MCLK from a timer instead of a CMU clock export.
 *
 * Timer-based generation only supports even divisors, so choose it only when
 * the active DPLL and target MCLK frequencies produce a valid timer divider.
 ******************************************************************************/
#define I2S_MCLK_USE_TIMER                  0U

/** USART instance index used by the I2S transport. */
#define I2S_USART_IDX                       0U

/** USART peripheral assigned to the I2S transport. */
#define I2S_USART                           SL_PERIPHERAL_USART0

#if I2S_MCLK_USE_TIMER
/** Timer instance index used to generate MCLK when timer mode is enabled. */
#define I2S_MCLK_TIMER_IDX                  3U

/** Timer peripheral used to generate MCLK when timer mode is enabled. */
#define I2S_MCLK_TIMER                      SL_PERIPHERAL_TIMER3
#else
/** CMU clock export used to drive MCLK when timer mode is disabled. */
#define I2S_MCLK_CMU                        SL_CLOCK_MANAGER_EXPORT_CLOCK_OUTPUT_SELECT_1
#endif

#if I2S_SPLIT_MODE
/** LDMA request line for the left receive FIFO in split-channel mode. */
#define DMAREQ_I2S_RXFIFO_LEFT              SL_HAL_LDMA_PERIPHERAL_SIGNAL_USART0_RXDATAV

/** LDMA request line for the right receive FIFO in split-channel mode. */
#define DMAREQ_I2S_RXFIFO_RIGHT             SL_HAL_LDMA_PERIPHERAL_SIGNAL_USART0_RXDATAVRIGHT

/** LDMA request line for the left transmit FIFO in split-channel mode. */
#define DMAREQ_I2S_TXFIFO_LEFT              SL_HAL_LDMA_PERIPHERAL_SIGNAL_USART0_TXBL

/** LDMA request line for the right transmit FIFO in split-channel mode. */
#define DMAREQ_I2S_TXFIFO_RIGHT             SL_HAL_LDMA_PERIPHERAL_SIGNAL_USART0_TXBLRIGHT
#else
/** LDMA request line for the shared receive FIFO. */
#define DMAREQ_I2S_RXFIFO                   SL_HAL_LDMA_PERIPHERAL_SIGNAL_USART0_RXDATAV

/** LDMA request line for the shared transmit FIFO. */
#define DMAREQ_I2S_TXFIFO                   SL_HAL_LDMA_PERIPHERAL_SIGNAL_USART0_TXBL
#endif

#endif
