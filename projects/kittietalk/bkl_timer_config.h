/***************************************************************************//**
 * @file bkl_timer_config.h
 * @brief Configuration for the (LE)TIMER-based backlight control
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

#ifndef BKL_TIMER_CONFIG__H
#define BKL_TIMER_CONFIG__H

#define BKL_USE_LETIMER                     0U

#if !BKL_USE_LETIMER
// There are a total of 5 timers available on EFR32FG28.
// The TIMER CC output must be routable to the backlight control GPIO.
// The pin is on the PD port, so only TIMER0, TIMER1 and TIMER3 are
// suitable.
// Leave TIMER0 alone for general use.
// Both TIMER1 and TIMER3 would be consumed by the SPI2S emulaton,
// so with that enabled, only TIMER0 is left.
// Fortunetely the I2S driver uses only TIMER3, so TIMER1 is available
// for the backlight control.
#define BKL_TIMER_IDX                       1U
#define BKL_TIMER                           SL_PERIPHERAL_TIMER1
#endif

// The PRS channel must be between 6-11 due to the location (PD port).
// Using a PRS channel loosens the TIMER requirement above and makes
// switching between TIMER and LETIMER easier.
#define BKL_TIMER_PRS                       11U

#if defined(BKL_TIMER_PRS)
#define BKL_TIMER_SIGNAL                    SL_HAL_PRS_ASYNC_TIMER1_CC0
#endif

#if !BKL_USE_LETIMER
// If enabled, a very low brightness level is provided in EM2 mode
// by using a LETIMER peripheral instead. All non-zero brightness levels
// are mapped to the single low brightness level, while the value of
// 0 is mapped to the backlight fully off.
#define BKL_USE_LETIMER_FALLBACK            1U
#endif

#if BKL_USE_LETIMER || BKL_USE_LETIMER_FALLBACK
// EFR32FG28 has a single LETIMER peripheral, to be shared by the LEDs
// and the low brightness backlight.
// TODO: Once the LED driver is implemented, find a way to share the
// LETIMER peripheral between the LED driver and the backlight control.
// #define BKL_LETIMER_IDX                  0U
#define BKL_LETIMER                         SL_PERIPHERAL_LETIMER0
#define BKL_LETIMER_CHANNEL                 1U

#if defined(BKL_TIMER_PRS)
#if BKL_LETIMER_CHANNEL == 0U
#define BKL_LETIMER_SIGNAL                  SL_HAL_PRS_ASYNC_LETIMER0_CH0
#elif BKL_LETIMER_CHANNEL == 1U
#define BKL_LETIMER_SIGNAL                  SL_HAL_PRS_ASYNC_LETIMER0_CH1
#else
#error "Invalid LETIMER channel"
#endif
#endif
#endif

#endif
