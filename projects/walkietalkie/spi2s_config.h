/***************************************************************************//**
 * @file spi2s_config.h
 * @brief Peripheral mapping and timing choices for the SPI2S backend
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

#ifndef SPI2S_CONFIG__H
#define SPI2S_CONFIG__H

#include "i2s_common_config.h"

/** Set to 1 to generate MCLK from a timer, or 0 to export it from the CMU. */
#define SPI2S_MCLK_USE_TIMER                0U

/** Set to 1 to wire the timer chain together directly, or 0 to synchronize it through PRS/EXTI. */
#define SPI2S_TIMER_MODE_WIRED              1U

/** EUSART instance index used as the SPI2S data engine. */
#define SPI2S_EUSART_IDX                    1U
/** Peripheral descriptor for the SPI2S EUSART instance. */
#define SPI2S_EUSART                        SL_PERIPHERAL_EUSART1

#if I2S_SPLIT_MODE
#error "Split mode is not yet supported for SPI2S!"
#else
#define DMAREQ_SPI2S_RXFIFO                 SL_HAL_LDMA_PERIPHERAL_SIGNAL_EUSART1_RXFL
#define DMAREQ_SPI2S_TXFIFO                 SL_HAL_LDMA_PERIPHERAL_SIGNAL_EUSART1_TXFL
#endif // I2S_SPLIT_MODE

#if SPI2S_MCLK_USE_TIMER
/** Timer instance used to generate the main clock when `SPI2S_MCLK_USE_TIMER` is enabled. */
#define SPI2S_MCLK_TIMER_IDX                2U
/** Peripheral descriptor for the MCLK timer. */
#define SPI2S_MCLK_TIMER                    SL_PERIPHERAL_TIMER2
#else
/** CMU export channel used to drive the external main clock. */
#define SPI2S_MCLK_CMU                      SL_CLOCK_MANAGER_EXPORT_CLOCK_OUTPUT_SELECT_2
#endif // SPI2S_MCLK_USE_TIMER

/** Timer instance used to generate the bit clock. */
#define SPI2S_BCLK_TIMER_IDX                4U
/** Peripheral descriptor for the bit-clock timer. */
#define SPI2S_BCLK_TIMER                    SL_PERIPHERAL_TIMER4
#if !SPI2S_TIMER_MODE_WIRED
// An EXTI channel which can be routed to the chosen GPIO pin (falls into the same 4-element group)
// Must be in the range of 0-7
#define SPI2S_BCLK_EXTI                     6U
// Set this to the CC0 PRS producer of the chosen timer
#define SPI2S_GUARD_SRC                     SL_HAL_PRS_ASYNC_TIMER4_CC0
// Set this to the CC1 PRS consumer of the GUARD timer chosen below
#if SPI2S_MCLK_USE_TIMER
#define SPI2S_GUARD_SRC_CONSUMER            SL_HAL_PRS_CONSUMER_TIMER1_CC1
#else
#define SPI2S_GUARD_SRC_CONSUMER            SL_HAL_PRS_CONSUMER_TIMER2_CC1
#endif // SPI2S_MCLK_USE_TIMER
#endif // SPI2S_TIMER_MODE_WIRED

/** Timer instance used to generate the LRCLK signal. */
#define SPI2S_LRCLK_TIMER_IDX               6U
/** Peripheral descriptor for the LRCLK timer. */
#define SPI2S_LRCLK_TIMER                   SL_PERIPHERAL_TIMER6
#if !SPI2S_TIMER_MODE_WIRED
// An EXTI channel which can be routed to the chosen GPIO pin (falls into the same 4-element group)
// Must be in the range of 0-7
#define SPI2S_LRCLK_EXTI                    7U
// Set this to the CC0 PRS producer of the chosen timer
#define SPI2S_GUARD_TRIG                    SL_HAL_PRS_ASYNC_TIMER6_CC0
// Set this to the CC0 PRS consumer of the GUARD timer chosen below
#if SPI2S_MCLK_USE_TIMER
#define SPI2S_GUARD_TRIG_CONSUMER           SL_HAL_PRS_CONSUMER_TIMER1_CC0
#else
#define SPI2S_GUARD_TRIG_CONSUMER           SL_HAL_PRS_CONSUMER_TIMER2_CC0
#endif // SPI2S_MCLK_USE_TIMER
#endif // SPI2S_TIMER_MODE_WIRED

/** Timer used to generate the SPI2S guard timing signal. */
#if SPI2S_MCLK_USE_TIMER
#define SPI2S_GUARD_TIMER_IDX               1U
#define SPI2S_GUARD_TIMER                   SL_PERIPHERAL_TIMER1
// Set this to the CC2 PRS producer of the chosen timer
#define SPI2S_GUARD_START                   SL_HAL_PRS_ASYNC_TIMER1_CC2
#else
#define SPI2S_GUARD_TIMER_IDX               2U
#define SPI2S_GUARD_TIMER                   SL_PERIPHERAL_TIMER2
#define SPI2S_GUARD_START                   SL_HAL_PRS_ASYNC_TIMER2_CC2
#endif // SPI2S_MCLK_USE_TIMER
/** PRS channel that drives the guard-start signal into the selected output pin. */
#define SPI2S_GUARD_START_PRS               6U
#if !SPI2S_TIMER_MODE_WIRED
// This PRS channel is used for starting the guard timer, triggered by the LRCLK
// Set this to any free PRS channel (this is not routed out, so there are no restrictions)
#define SPI2S_GUARD_TRIG_PRS                3U
// This PRS channel is used as a clock source for the guard timer, driven by the BCLK
// Set this to any free PRS channel (this is not routed out, so there are no restrictions)
#define SPI2S_GUARD_SRC_PRS                 2U
#endif // SPI2S_TIMER_MODE_WIRED

#endif // SPI2S_CONFIG__H
