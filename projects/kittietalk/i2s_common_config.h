/***************************************************************************//**
 * @file i2s_common_config.h
 * @brief Shared audio-bus settings for the I2S backends.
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

#ifndef I2S_COMMON_CONFIG__H
#define I2S_COMMON_CONFIG__H

#include "audio_config.h"

#include <sl_device_peripheral.h>
#include <sl_hal_prs_enums.h>
#include <sl_hal_ldma.h>

#include "pin_config.h"

/** Set to 1 when the MCU drives the I2S clocks; the codec then becomes the follower. */
#define I2S_MODE_LEADER                     0U

/** Effective sample rate forwarded to the low-level audio interface. */
#define I2S_SAMPLE_RATE                     48000U

/** Number of valid PCM bits carried by each sample. */
#define I2S_BITS_PER_SAMPLE                 AUDIO_SAMPLE_SIZE

/** Slot width on the serial bus, including any padding beyond the sample width. */
#define I2S_BITS_PER_SLOT                   32U

/** Number of audio channels transmitted on the serial bus. */
#define I2S_CHANNELS                        2U

/***************************************************************************//**
 * @brief Master-clock ratio expressed as `MCLK = multiplier * Fs`.
 *
 * External codecs commonly accept 64x, 128x, 192x, 256x, 384x, 512x, 768x,
 * or 1024x the sample rate, with 256x being a common default.
 ******************************************************************************/
#define I2S_MLCK_MULTIPLIER                 512U

/** Set to 1 for standard I2S framing or 0 for PCM-style framing. */
#define I2S_MODE_I2S                        1U

/** Set to 1 to use separate left and right DMA channels when the backend supports it. */
#define I2S_SPLIT_MODE                      0U

/** Clock source used to generate the external master clock. */
#define I2S_MCLK_SOURCE                     I2S_MCLK_SOURCE_INTERNAL

/** Number of transmit buffers kept by the low-level audio driver. Must be a power of two. */
#define I2S_TX_QUEUE_LENGTH                 4U

/** Number of receive buffers kept by the low-level audio driver. Must be a power of two. */
#define I2S_RX_QUEUE_LENGTH                 4U

/** Default per-channel buffer length in samples. */
#define I2S_DEFAULT_BUFFER_SIZE_SPC         ((I2S_SAMPLE_RATE * AUDIO_BUFFER_SIZE_MS) / MSECS_PER_SEC)

/** Default buffer payload size in bytes derived from the sample count and sample width. */
#define I2S_DEFAULT_BUFFER_SIZE_BYTES       (I2S_DEFAULT_BUFFER_SIZE_SPC * I2S_BITS_PER_SAMPLE / BITS_PER_BYTE)

/** Duration of the temporary overflow buffer in milliseconds. */
#define I2S_OVERFLOW_BUFFER_SIZE_MS         10U

/** Derived sample count used for the overflow buffer. */
#define I2S_OVERFLOW_BUFFER_SIZE_SPC        (I2S_SAMPLE_RATE * I2S_OVERFLOW_BUFFER_SIZE_MS / MSECS_PER_SEC)

/** Overflow buffer size in bytes. */
#define I2S_OVERFLOW_BUFFER_SIZE_BYTES      (I2S_OVERFLOW_BUFFER_SIZE_SPC * sizeof(int16_t))

/** Serial bit-clock frequency derived from the active bus format. */
#define I2S_BCLK_FREQ                       (I2S_SAMPLE_RATE * I2S_BITS_PER_SLOT * I2S_CHANNELS)

/** Master-clock frequency derived from `I2S_MLCK_MULTIPLIER`. */
#define I2S_MCLK_FREQ                       (I2S_MLCK_MULTIPLIER * I2S_SAMPLE_RATE)

#endif
