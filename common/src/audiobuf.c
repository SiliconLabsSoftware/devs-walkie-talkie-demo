/***************************************************************************//**
 * @file audiobuf.c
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

#include "audiobuf.h"

#include "lqueue.h"
#include "dma_driver.h"

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

static int16_t shared_audiobuf[SHARED_AUDIO_BUFFERS][AUDIO_MAX_BUFFER_SIZE_SPC * AUDIO_MAX_CHANNELS];

_Static_assert((SHARED_AUDIO_BUFFERS != 0U)
               && ((SHARED_AUDIO_BUFFERS & (SHARED_AUDIO_BUFFERS - 1U)) == 0U),
               "SHARED_AUDIO_BUFFERS must be a power of two for lqueue");

static DECLARE_LQUEUE(free_list, SHARED_AUDIO_BUFFERS);
static atomic_bool audiobuf_initialized = ATOMIC_VAR_INIT(false);
static atomic_bool buffer_allocated[SHARED_AUDIO_BUFFERS];

static int audiobuf_get_index(const int16_t *buffer)
{
  uintptr_t first = (uintptr_t)&shared_audiobuf[0][0];
  uintptr_t address = (uintptr_t)buffer;
  uintptr_t offset;
  size_t buffer_size = sizeof(shared_audiobuf[0]);

  if (address < first) {
    return -1;
  }

  offset = address - first;
  if ((offset % buffer_size) != 0U) {
    return -1;
  }

  offset /= buffer_size;
  if (offset >= SHARED_AUDIO_BUFFERS) {
    return -1;
  }

  return (int)offset;
}

bool audiobuf_init(void)
{
  if (__atomic_load(&audiobuf_initialized, memory_order_acquire)) {
    return true;
  }

  if (!lqueue_init(&free_list)) {
    return false;
  }

  for (size_t i = 0; i < SHARED_AUDIO_BUFFERS; i++) {
    __atomic_store(&buffer_allocated[i], false, memory_order_relaxed);
    if (!lqueue_push(&free_list, shared_audiobuf[i], false)) {
      lqueue_discard(&free_list);
      printf("%s: Failed to populate the audio buffer pool.\n", __func__);
      return false;
    }
  }

  __atomic_store(&audiobuf_initialized, true, memory_order_release);
  return true;
}

bool audiobuf_deinit(void)
{
  if (!__atomic_load(&audiobuf_initialized, memory_order_acquire)) {
    return true;
  }

  if (!lqueue_full(&free_list)) {
    printf("%s: Cannot deinitialize; audio buffers are still allocated.\n", __func__);
    return false;
  }

  lqueue_discard(&free_list);

  __atomic_store(&audiobuf_initialized, false, memory_order_release);
  return true;
}

int16_t *audiobuf_alloc(void)
{
  int16_t *ret = NULL;

  if (__atomic_load(&audiobuf_initialized, memory_order_acquire)) {
    ret = lqueue_pop(&free_list, false);
    if (ret) {
      int index = audiobuf_get_index(ret);
      bool expected = false;

      if (index < 0
          || !__atomic_compare_exchange(&buffer_allocated[index],
                                        &expected,
                                        true,
                                        false,
                                        memory_order_acq_rel,
                                        memory_order_acquire)) {
        printf("%s: Audio buffer pool bookkeeping failed.\n", __func__);
        ret = NULL;
      }
    }
  }

  return ret;
}

bool audiobuf_release(int16_t *buffer)
{
  int index;
  bool expected = true;

  if (!__atomic_load(&audiobuf_initialized, memory_order_acquire)) {
    return false;
  }

  index = audiobuf_get_index(buffer);
  if (index < 0) {
    return false;
  }

  if (!__atomic_compare_exchange(&buffer_allocated[index],
                                 &expected,
                                 false,
                                 false,
                                 memory_order_acq_rel,
                                 memory_order_acquire)) {
    return false;
  }

  if (!lqueue_push(&free_list, buffer, false)) {
    __atomic_store(&buffer_allocated[index], true, memory_order_release);
    return false;
  }

  return true;
}
