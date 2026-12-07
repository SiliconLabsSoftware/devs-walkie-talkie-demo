/***************************************************************************//**
 * @file spi2s_config.h
 * @brief Configuration of the low-level I2S-over-SPI driver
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

// NOTE: THIS CONFIGURATION ONLY EXISTS FOR TESTING PURPOSES, TO CHECK IF THE DRIVER
// IS STILL WORKING CORRECTLY. THE CONFIGURATION CONTAINS A LOT OF HACKS, CAUSING
// CONFLICTS WITH OTHER HAL COMPONENTS AND SHOULD NOT BE USED IN A PRODUCTION ENVIRONMENT.

// Timer peripherals toggle their output at double the frequency of the expected
// output, setting the low and high periods, so only even MCLK divisors are supported.
// The CMU clock output can divide by any number, although in a limited range.
// For example, a DPLL frequency of 73.728 MHz and an MCLK frequency of 24.576 MHz
// the timer divisor would be 1.5, which is impossible.
// Either set the DPLL frequency to 98.304 MHz, or the MCLK frequency to 12.288 MHz, or
// use the CMU for clock generation.
// NOTE: IN THIS PROJECT THIS MUST BE DISABLED, AS THERE ARE NO FREE TIMERS.
#define SPI2S_MCLK_USE_TIMER                0U

// If this is enabled, the TIMERx_CCx output of higher-frequency timers and the TIMERy_CC1 input
// of derived timers are routed to the same GPIO port and pin to form a direct connection.
// The drawback is that CC pins of different timer peripherals must be routable to the same
// location, which is implementation-defined.
// Usually the even- and odd-numbered peripherals are forming disjunct groups, routable to
// specific GPIO ports (for example, TIMER5 and TIMER3 to PC and PD, TIMER6, TIMER4 and
// TIMER2 to PA and PB), while TIMER1 and TIMER0 are generally routable to all ports.
// The xG25 MCU family has the required 3 timers on the PA/PB port, while the virtual
// chip select (guard) pin can be routed to any of the ports using TIMER1, leaving
// TIMER5, TIMER3 and TIMER0 free for other purposes.
// The xG28 MCU family has only 2 timers on the PA/PB port, so for a full setup it is
// advised to use the CMU clock output for the generation of the MCLK. The virtual
// chip select (guard) pin can also be routed to any of the port using TIMER1, leaving
// TIMER3 and TIMER0 free for other purposes.
// If this is disabled, BCLK and LRCLK are free-running, not related to each other or the MCLK.
// Expect higher latency and jitter.
// NOTE: IN THIS PROJECT THIS MUST BE ENABLED, AS THE REQUIRED PINS ARE NOT ROUTABLE TO
// EXTI PINS 0-7.
#define SPI2S_TIMER_MODE_WIRED              1U

#define SPI2S_EUSART_IDX                    1U
#define SPI2S_EUSART                        SL_PERIPHERAL_EUSART1

#if I2S_SPLIT_MODE
#error "Split mode is not yet supported for SPI2S!"
#else
#define DMAREQ_SPI2S_RXFIFO                 SL_HAL_LDMA_PERIPHERAL_SIGNAL_EUSART1_RXFL
#define DMAREQ_SPI2S_TXFIFO                 SL_HAL_LDMA_PERIPHERAL_SIGNAL_EUSART1_TXFL
#endif

#if SPI2S_MCLK_USE_TIMER
// Assign the CC0 of the chosen timer to I2S_MCLK
// NOTE: IN THIS PROJECT THE TIMER0 IS USED FOR THE GUARD TIMER, SO THIS MUST BE DISABLED.
#define SPI2S_MCLK_TIMER_IDX                0U
#define SPI2S_MCLK_TIMER                    SL_PERIPHERAL_TIMER0
#else
// Assign this CMU output channel to I2S_MCLK
#define SPI2S_MCLK_CMU                      SL_CLOCK_MANAGER_EXPORT_CLOCK_OUTPUT_SELECT_1
#endif

// Assign the CC0 channel of the chosen timer to I2S_BCLK
#define SPI2S_BCLK_TIMER_IDX                1U
#define SPI2S_BCLK_TIMER                    SL_PERIPHERAL_TIMER1
#if !SPI2S_TIMER_MODE_WIRED
// An EXTI channel which can be routed to the chosen GPIO pin (falls into the same 4-element group)
// Must be in the range of 0-7, so with the current pinout this will not work
#define SPI2S_BCLK_EXTI                     15U
// Set this to the CC0 PRS producer of the chosen timer
#define SPI2S_GUARD_SRC                     SL_HAL_PRS_ASYNC_TIMER1_CC0
// Set this to the CC1 PRS consumer of the GUARD timer chosen below
#define SPI2S_GUARD_SRC_CONSUMER            SL_HAL_PRS_CONSUMER_TIMER0_CC1
#endif

// Assign the CC0 channel of the chosen timer to I2S_LRCLK
#define SPI2S_LRCLK_TIMER_IDX               3U
#define SPI2S_LRCLK_TIMER                   SL_PERIPHERAL_TIMER3
#if !SPI2S_TIMER_MODE_WIRED
// An EXTI channel which can be routed to the chosen GPIO pin (falls into the same 4-element group)
// Must be in the range of 0-7, so with the current pinout this will not work
#define SPI2S_LRCLK_EXTI                    14U
// Set this to the CC0 PRS producer of the chosen timer
#define SPI2S_GUARD_TRIG                    SL_HAL_PRS_ASYNC_TIMER3_CC0
// Set this to the CC0 PRS consumer of the GUARD timer chosen below
#define SPI2S_GUARD_TRIG_CONSUMER           SL_HAL_PRS_CONSUMER_TIMER0_CC0
#endif

// Assign the CC2 channel of the chosen timer or the chip select of
// the underlying EUSART peripheral to SPI2S_GUARD
// BOTH MUST BE routeable to the same GPIO pin
#define SPI2S_GUARD_TIMER_IDX               0U
#define SPI2S_GUARD_TIMER                   SL_PERIPHERAL_TIMER0
#if !SPI2S_TIMER_MODE_WIRED
// This PRS channel is used for starting the guard timer, triggered by the LRCLK
// Set this to any free PRS channel (this is not routed out, so there are no restrictions)
#define SPI2S_GUARD_TRIG_PRS                3U
// This PRS channel is used as a clock source for the guard timer, driven by the BCLK
// Set this to any free PRS channel (this is not routed out, so there are no restrictions)
#define SPI2S_GUARD_SRC_PRS                 2U
#endif
// Set this to the CC2 PRS producer of the chosen timer
#define SPI2S_GUARD_START                   SL_HAL_PRS_ASYNC_TIMER0_CC2
// This PRS channel is used for controlling the chip select of the EUSART peripheral, triggered by the guard start signal
// Set this to a PRS channel routable to the chosen port and pin
#define SPI2S_GUARD_START_PRS               4U

#endif
