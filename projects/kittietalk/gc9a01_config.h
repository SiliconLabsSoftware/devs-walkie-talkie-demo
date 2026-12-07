/***************************************************************************//**
 * @file gc9a01_config.h
 * @brief GC9A01 display-controller routing and bus settings for Kittietalk.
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

#ifndef GC9A01_CONFIG__H
#define GC9A01_CONFIG__H

/***************************************************************************//**
 * @brief PRS channel used to feed the panel VSYNC signal into the display path.
 *
 * This build keeps the signal on channel 6 to satisfy GPIO routing, DMA sync,
 * and existing RAIL channel usage at the same time.
 *
 * - The PRS channel must be between 6-11 due to the location (PD port)
 * - The PRS channel must be between 0-7 due to being used for DMA SYNC
 * - The PRS channel 7 is consumed by RAIL
 * So the only available channel is 6.
 ******************************************************************************/
#define GC9A01_VSYNC_PRS                    6U

/***************************************************************************//**
 * @brief EXTI line used to sample the panel VSYNC GPIO input.
 *
 * Keep this within the 0-7 range accepted by the PRS GPIO input path and match
 * it to the chosen VSYNC pin group.
 *
 * - The EXTI must be between 0-7 due to being used for PRS GPIO input
 * - Pins 0-3 are routable to EXTI 0-3, pins 4-7 are routable to EXTI 4-7
 * - Both the pin and the PRS channel are 6, so use the same value
 *   (not a requirement, but it's a good idea to keep them the same)
 ******************************************************************************/
#define GC9A01_VSYNC_EXTI                   6U

/***************************************************************************//**
 * @brief PRS channel reserved for display-bus DMA synchronization.
 *
 * - The PRS channel must be between 0-7 due to being used for DMA SYNC
 * - The PRS channel 7 is consumed by RAIL
 * - The PRS channel 6 is consumed by VSYNC above
 * The signal is not routed to a pin, so channels 0-5 are available.
 ******************************************************************************/
 #define GC9A01_BUS_SYNC_PRS                 5U

/** Maximum requested SPI bus clock in hertz for display transfers. */
#define GC9A01_BUS_FREQ                     50000000U

/***************************************************************************//**
 * @brief Set to 1 to transfer framebuffer data with a wider SPI word size.
 *
 * Commands still fall back to 8-bit transfers. This setting also determines
 * whether RGB565 framebuffer bytes must be swapped before transmission.
 ******************************************************************************/
#define GC9A01_BUS_UPCYCLING                1U

/** Peripheral instance index of the EUSART used as the display bus. */
#define GC9A01_EUSART_IDX                   2U

/** EUSART peripheral assigned to the display bus. */
#define GC9A01_EUSART                       SL_PERIPHERAL_EUSART2

/** PRS producer emitted when the display EUSART completes a transfer. */
#define GC9A01_TXC                          SL_HAL_PRS_ASYNC_EUSART2L_TXC

/** LDMA request line used when reading from the display bus receiver FIFO. */
#define DMAREQ_GC9A01_RXFIFO                SL_HAL_LDMA_PERIPHERAL_SIGNAL_EUSART2_RXFL

/** LDMA request line used when writing to the display bus transmitter FIFO. */
#define DMAREQ_GC9A01_TXFIFO                SL_HAL_LDMA_PERIPHERAL_SIGNAL_EUSART2_TXFL

#if GC9A01_BUS_UPCYCLING
/** Set to 1 when RGB565 framebuffer bytes must be swapped before transfer. */
#define DISP_REQUIRES_BYTE_SWAP             0U
#else
/** Set to 1 when RGB565 framebuffer bytes must be swapped before transfer. */
#define DISP_REQUIRES_BYTE_SWAP             1U
#endif

#endif
