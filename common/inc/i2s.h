/***************************************************************************//**
 * @file i2s.h
 * @brief Low-level I2S interface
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

#ifndef I2S__H
#define I2S__H

#include "dma_driver.h"

#include <stdbool.h>
#include <stdint.h>

#include "i2s_common_config.h"

#if (I2S_BITS_PER_SAMPLE == 24U)
#error "Support for 24-bit samples are not implemented yet!"
#endif

#ifdef __cplusplus
extern "C" {
#endif

/***************************************************************************//**
 * @addtogroup i2s Low-level I2S interface
 *
 * The API provides DMA-backed playback and recording of interleaved stereo PCM
 * samples.
 * @{
 ******************************************************************************/

#if (I2S_BITS_PER_SAMPLE == 8U)
typedef int8_t i2s_sample_t;
#elif (I2S_BITS_PER_SAMPLE == 16U)
typedef int16_t i2s_sample_t;
#elif (I2S_BITS_PER_SAMPLE == 32U)
typedef int32_t i2s_sample_t;
#endif

/***************************************************************************//**
 * @brief Initialize the platform-specific I2S engine and DMA chains.
 *
 * Configures clocks, GPIO routing, SPI/I2S framing and internal DMA resources.
 *
 * @return `true` on success, `false` if initialization failed.
 ******************************************************************************/
bool i2s_init(void);

/***************************************************************************//**
 * @brief Deinitialize the platform-specific I2S engine and DMA chains.
 *
 * Disables clocks, GPIO routing, SPI/I2S framing and internal DMA resources.
 *
 * @return `true` on success, `false` if deinitialization failed.
 ******************************************************************************/
bool i2s_deinit(void);

/***************************************************************************//**
 * @brief Queue PCM samples for playback.
 *
 * @param[in] samples Pointer to interleaved PCM sample data.
 * @param[in] spc Number of samples per channel.
 * @param[in] cb Optional DMA callback invoked when this transfer completes.
 * @param[in] param Optional callback context pointer.
 * @param[in] start `true` to start the playback chain immediately.
 * @param[in] block `true` to block until enqueuing completes.
 *
 * @return `true` if the transfer was queued, `false` otherwise.
 *
 * @note This is not a concurrency-safe operation, and assumes one producer.
 *       All submit/start/stop/wait operations shall be serialized by the
 *       callers with explicit locking, if concurrency-safety is a must.
 *
 * @note Callbacks run in ISR contexts, users shall refrain from calling
 *       blocking, memory allocation and non-ISR-safe RTOS API functions
 *       in their callbacks, as well as limit their logging activities.
 *
 * @note In case a failure occurs, the caller shall stop the playback and
 *       start it again.
 ******************************************************************************/
bool i2s_playback(const i2s_sample_t *samples, unsigned int spc, dma_callback_t cb, void *param, bool start, bool block);

/***************************************************************************//**
 * @brief Queue a PCM recording transfer.
 *
 * @param[out] samples Destination buffer for interleaved PCM sample data.
 * @param[in] spc Number of samples per channel.
 * @param[in] cb Optional DMA callback invoked when this transfer completes.
 * @param[in] param Optional callback context pointer.
 * @param[in] start `true` to start the recording chain immediately.
 * @param[in] block `true` to block until enqueuing completes.
 *
 * @return `true` if the transfer was queued, `false` otherwise.
 *
 * @note This is not a concurrency-safe operation, and assumes one producer.
 *       All submit/start/stop/wait operations shall be serialized by the
 *       callers with explicit locking, if concurrency-safety is a must.
 *
 * @note Callbacks run in ISR contexts, users shall refrain from calling
 *       blocking, memory allocation and non-ISR-safe RTOS API functions
 *       in their callbacks, as well as limit their logging activities.
 *
 * @note In case a failure occurs, the caller shall stop the recording and
 *       start it again.
 ******************************************************************************/
bool i2s_record(i2s_sample_t *samples, unsigned int spc, dma_callback_t cb, void *param, bool start, bool block);

/***************************************************************************//**
 * @brief Start queued playback transfers.
 *
 * @return `true` on success, `false` otherwise.
 ******************************************************************************/
bool i2s_playback_start(void);

/***************************************************************************//**
 * @brief Stop playback transfers.
 *
 * @return `true` on success, `false` otherwise.
 ******************************************************************************/
bool i2s_playback_stop(void);

/***************************************************************************//**
 * @brief Start queued recording transfers.
 *
 * @return `true` on success, `false` otherwise.
 ******************************************************************************/
bool i2s_record_start(void);

/***************************************************************************//**
 * @brief Stop recording transfers.
 *
 * @return `true` on success, `false` otherwise.
 ******************************************************************************/
bool i2s_record_stop(void);

/***************************************************************************//**
 * @brief Check whether playback DMA is currently active.
 *
 * @return `true` if playback is active, `false` otherwise.
 ******************************************************************************/
bool i2s_is_playing(void);

/***************************************************************************//**
 * @brief Check whether recording DMA is currently active.
 *
 * @return `true` if recording is active, `false` otherwise.
 ******************************************************************************/
bool i2s_is_recording(void);

/***************************************************************************//**
 * @brief
 *  Enable or disable the load level monitoring of the playback channel.
 *
 * @param[in] enable       Enable TX level sampling during @ref dma_transmit()
 *
 * @return `true` on success, `false` otherwise.
 ******************************************************************************/
bool i2s_set_playback_monitoring(bool enable);

/***************************************************************************//**
 * @brief
 *  Get the number of complete PCM sample frames available (per channel)
 *
 * @param[out] level       Cached number of samples available to the DMA
 *
 * @returns
 *   True if a valid cached load level is available.
 *
 * @note
 *   The cache is sampled by @ref i2s_playback().
 *   This function does not refresh the cache and returns false while the
 *   load level monitoring is disabled.
 ******************************************************************************/
bool i2s_get_playback_level(uint16_t *level);

/** @} (end addtogroup i2s) */

#ifdef __cplusplus
}
#endif

#endif
