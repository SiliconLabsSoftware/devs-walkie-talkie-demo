/***************************************************************************//**
 * @file audiobuf.h
 * @brief Shared audio buffer for transmitter and receiver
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

#ifndef AUDIOBUF_H
#define AUDIOBUF_H

#include "system.h"
#include "i2s_common_config.h"

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/***************************************************************************//**
 * @addtogroup audiobuf Shared audio buffer for transmitter and receiver
 *
 * The shared buffer depth follows the larger of the configured TX and RX DMA
 * queue depths so both paths can borrow the same backing storage.
 * @{
 ******************************************************************************/

/***************************************************************************//**
 * @brief Initialize the audio buffer pool.
 *
 * Places all buffers in the free list. The pool must be initialized before
 * buffers can be allocated or released.
 *
 * @return `true` on success, `false` if the pool is already initialized or
 *         initialization fails.
 ******************************************************************************/
bool audiobuf_init(void);

/***************************************************************************//**
 * @brief Deinitialize the audio buffer pool.
 *
 * The pool is deinitialized only when no buffers are allocated.
 *
 * @return `true` on success, `false` if the pool is not initialized or any
 *         buffer remains allocated.
 ******************************************************************************/
bool audiobuf_deinit(void);

/***************************************************************************//**
 * @brief Allocate one audio buffer from the pool.
 *
 * @return Pointer to the first sample of a buffer, or `NULL` if the pool is
 *         uninitialized or empty.
 ******************************************************************************/
int16_t *audiobuf_alloc(void);

/***************************************************************************//**
 * @brief Return a buffer to the pool.
 *
 * The pointer must have been returned by `audiobuf_alloc()` without a prior
 * release.
 *
 * @return `true` if the buffer was returned, otherwise `false`.
 ******************************************************************************/
bool audiobuf_release(int16_t *buffer);

/** @} (end addtogroup audiobuf) */

#ifdef __cplusplus
}
#endif

#endif
