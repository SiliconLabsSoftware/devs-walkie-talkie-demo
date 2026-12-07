/***************************************************************************//**
 * @file dma_driver.c
 * @brief Descriptor-based DMA driver
 *******************************************************************************
 * # License
 * <b>Copyright 2023 Silicon Laboratories Inc. www.silabs.com</b>
 *******************************************************************************
 *
 * SPDX-License-Identifier: Zlib
 *
 * The licensor of this software is Silicon Laboratories Inc.
 *
 * This software is provided 'as-is', without any express or implied
 * warranty. In no event will the authors be held liable for any damages
 * arising from the use of this software.
 *
 * Permission is granted to anyone to use this software for any purpose,
 * including commercial applications, and to alter it and redistribute it
 * freely, subject to the following restrictions:
 *
 * 1. The origin of this software must not be misrepresented; you must not
 *    claim that you wrote the original software. If you use this software
 *    in a product, an acknowledgment in the product documentation would be
 *    appreciated but is not required.
 * 2. Altered source versions must be plainly marked as such, and must not be
 *    misrepresented as being the original software.
 * 3. This notice may not be removed or altered from any source distribution.
 *
 ******************************************************************************/

#include "dma_driver.h"
#include "system.h"

#include <sl_compiler.h>
#include <sl_core.h>
#include <sl_hal_ldma.h>

#if defined(DMA_DRIVER_STANDALONE)
#include <sl_clock_manager.h>
#include <sl_interrupt_manager.h>
#else
#include <dmadrv.h>
#endif

#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdatomic.h>
#include <stdarg.h>
#include <stdio.h>
#include <inttypes.h>

/***************************************************************************//**
 * @addtogroup dma_driver
 * @{
 ******************************************************************************/

#if defined(APP_LOG_H)
// #define dma_log_extreme(...) app_log_level(APP_LOG_LEVEL_DEBUG, ##__VA_ARGS__)
// #define dma_log_error(...) app_log_level(APP_LOG_LEVEL_ERROR, ##__VA_ARGS__)
#else
// #define dma_log_extreme(...) printf(__VA_ARGS__)
// #define dma_log_error(...) printf(__VA_ARGS__)
#endif

#if !defined(dma_log_extreme)
#define dma_log_extreme(...)
#endif

#if !defined(dma_log_verbose)
#define dma_log_verbose(...)
#endif

#if !defined(dma_log_info)
#define dma_log_info(...)
#endif

#if !defined(dma_log_notice)
#define dma_log_notice(...)
#endif

#if !defined(dma_log_warning)
#define dma_log_warning(...)
#endif

#if !defined(dma_log_error)
#define dma_log_error(...)
#endif

#if !defined(dma_log_always)
#define dma_log_always(...)
#endif

/// Indicates if a descriptor has been completed and is not pending/unused
#define DMA_DESCRIPTOR_COMPLETED  (_LDMA_CH_LINK_LINKADDR_MASK \
                                   | LDMA_CH_LINK_LINKMODE_RELATIVE)

/// Overflow descriptors have LDMA_CH_CTRL_SRCINC_NONE and LDMA_CH_CTRL_DSTINC_NONE
/// Adding a filter for the struct type to prepare for HW changes
#define OVERFLOW_DESC_MASK        (_LDMA_CH_CTRL_SRCINC_MASK   \
                                   | _LDMA_CH_CTRL_DSTINC_MASK \
                                   | _LDMA_CH_CTRL_STRUCTTYPE_MASK)
#define OVERFLOW_DESC_ID          (LDMA_CH_CTRL_SRCINC_NONE   \
                                   | LDMA_CH_CTRL_DSTINC_NONE \
                                   | LDMA_CH_CTRL_STRUCTTYPE_TRANSFER)

#define DMA_TX_LEVEL_SNAPSHOT_RETRIES  4U
#define DMA_TX_LEVEL_CTRL_ID_MASK      (_LDMA_CH_CTRL_STRUCTTYPE_MASK \
                                        | _LDMA_CH_CTRL_SRCINC_MASK   \
                                        | _LDMA_CH_CTRL_DSTINC_MASK   \
                                        | _LDMA_CH_CTRL_SIZE_MASK)

#define DMA_DEFAULT_OVERFLOW_FLAGS (LDMA_CH_CTRL_STRUCTTYPE_TRANSFER \
                                    | LDMA_CH_CTRL_REQMODE_BLOCK     \
                                    | LDMA_CH_CTRL_SRCINC_NONE       \
                                    | LDMA_CH_CTRL_DSTINC_NONE       \
                                    | LDMA_CH_CTRL_SRCMODE_ABSOLUTE  \
                                    | LDMA_CH_CTRL_DSTMODE_ABSOLUTE)

#define DMA_DEFAULT_TX_FLAGS       (LDMA_CH_CTRL_STRUCTTYPE_TRANSFER \
                                    | LDMA_CH_CTRL_REQMODE_BLOCK     \
                                    | LDMA_CH_CTRL_DSTINC_NONE       \
                                    | LDMA_CH_CTRL_SRCMODE_ABSOLUTE  \
                                    | LDMA_CH_CTRL_DSTMODE_ABSOLUTE)

#define DMA_DEFAULT_RX_FLAGS       (LDMA_CH_CTRL_STRUCTTYPE_TRANSFER \
                                    | LDMA_CH_CTRL_REQMODE_BLOCK     \
                                    | LDMA_CH_CTRL_SRCINC_NONE       \
                                    | LDMA_CH_CTRL_SRCMODE_ABSOLUTE  \
                                    | LDMA_CH_CTRL_DSTMODE_ABSOLUTE)

/***************************************************************************//**
 * @brief
 *  INTERNAL - Get the index of the next descriptor of a chain
 *
 * @param[in]  chain       Chain to get the next descriptor of
 *
 * @returns
 *   The index of the next descriptor of the given chain
 *
 * @note
 *   This function is for internal use only!
 ******************************************************************************/
__STATIC_INLINE uint16_t dma_desc_chain_get_next(dma_desc_chain_base_type_t *chain)
{
  return (uint16_t)(((unsigned int)__atomic_load(&chain->tail, memory_order_acquire) + 1U)
                    & ((unsigned int)chain->size - 1U));
}

/***************************************************************************//**
 * @brief
 *  INTERNAL - Prepare for adding a descriptor to the end of a chain
 *
 * @param[in]  chain       Chain to add a descriptor to
 *
 * @returns
 *   The index of the newly added descriptor.
 *
 * @details
 *   Adding a descriptor means linking it at the end of an already
 *   active/pending chain, potentially starting a new chain if there is none
 *   yet. After the descriptor has been filled in, the operation shall be
 *   completed by the @ref dma_desc_chain_push_complete(chain, count) function.
 *
 * @note
 *   This function is for internal use only!
 ******************************************************************************/
__STATIC_INLINE uint16_t dma_desc_chain_push_prep(dma_desc_chain_base_type_t *chain)
{
  uint16_t new_tail;

  __atomic_store(&chain->tail, new_tail = dma_desc_chain_get_next(chain), memory_order_release);

  return new_tail;
}

/***************************************************************************//**
 * @brief
 *  INTERNAL - Complete the adding of a new descriptor to the chain
 *
 * @param[in]  chain       Chain to add a descriptor to
 * @param[in]  count       Number of descriptors added
 *
 * @returns
 *   The new descriptor count of the chain
 *
 * @note
 *   This function is for internal use only!
 ******************************************************************************/
__STATIC_INLINE unsigned int dma_desc_chain_push_complete(dma_desc_chain_base_type_t *chain, unsigned int count)
{
  unsigned int ret;

  ret = __atomic_add_fetch(&chain->count, count, memory_order_acq_rel);

  return ret;
}

/***************************************************************************//**
 * @brief
 *  INTERNAL - Remove a descriptor from a chain
 *
 * @param[in]  chain       Chain to remove a descriptor from
 * @param[in]  count       Number of descriptors to remove
 *
 * @returns
 *   The new descriptor count of the chain
 *
 * @note
 *   This function is for internal use only!
 ******************************************************************************/
__STATIC_INLINE unsigned int dma_desc_chain_pop(dma_desc_chain_base_type_t *chain, unsigned int count)
{
  unsigned int ret;

  // Does not have to be atomic RMW
  __atomic_store(&chain->head, (__atomic_load(&chain->head, memory_order_acquire) + count) & (chain->size - 1U), memory_order_release);
  ret = __atomic_sub_fetch(&chain->count, count, memory_order_acq_rel);

  return ret;
}

/***************************************************************************//**
 * @brief
 *  INTERNAL - Get the source address stride of a TX chain
 *
 * @param[in] flags       DMA channel configuration
 *
 * @returns
 *   Source address increment in bytes, or zero for a fixed source address
 *
 * @note
 *   This function is for internal use only!
 ******************************************************************************/
static uint32_t dma_desc_chain_get_tx_src_stride(uint32_t flags)
{
  uint32_t src_increment = (flags & _LDMA_CH_CTRL_SRCINC_MASK)
                           >> _LDMA_CH_CTRL_SRCINC_SHIFT;
  uint32_t unit_size = (flags & _LDMA_CH_CTRL_SIZE_MASK)
                       >> _LDMA_CH_CTRL_SIZE_SHIFT;

  if (src_increment == _LDMA_CH_CTRL_SRCINC_NONE) {
    return 0;
  }

  // SIZE and SRCINC encode the base-2 logarithm of their byte multipliers.
  return 1U << (unit_size + src_increment);
}

/***************************************************************************//**
 * @brief
 *  INTERNAL - Sample and cache the amount of data available to a TX channel
 *
 * @param[in,out] chain   TX chain to sample
 *
 * @returns
 *   True if a coherent snapshot was obtained
 *
 * @note
 *   This function is for internal use only!
 ******************************************************************************/
static bool dma_desc_chain_update_tx_level(dma_desc_chain_base_type_t *chain)
{
  const LDMA_CH_TypeDef *channel;
  uint32_t chan_mask;
  CORE_DECLARE_IRQ_STATE;

  if (unlikely(!chain || chain->channel >= DMA_CHAN_COUNT)) {
    return false;
  }

  channel = &LDMA->CH[chain->channel];
  chan_mask = 1U << (unsigned int)chain->channel;

  for (unsigned int retry = 0; retry < DMA_TX_LEVEL_SNAPSHOT_RETRIES; retry++) {
    uint32_t hw_ctrl, hw_ctrl_after;
    uint32_t hw_link, hw_link_after;
    uintptr_t hw_src = 0;
    uintptr_t hw_dst = 0;
    unsigned int count;
    uint16_t head;
    uint32_t level = 0;
    bool active_data = false;
    bool active_cleaner = false;
    bool active_data_found = false;
    bool snapshot_valid = true;
    uint32_t struct_type;

    // Keep head and count consistent with each other while the callback may pop.
    __CORE_ENTER_CRITICAL();
    count = __atomic_load(&chain->count, memory_order_acquire);
    head = __atomic_load(&chain->head, memory_order_acquire);
    __CORE_EXIT_CRITICAL();

    hw_link = channel->LINK;
    hw_ctrl = channel->CTRL;
    struct_type = hw_ctrl & _LDMA_CH_CTRL_STRUCTTYPE_MASK;

    bool channel_active = ((LDMA->CHSTATUS & chan_mask) != 0);
    bool overflow_active = chain->overflow_desc
                           && ((hw_ctrl & OVERFLOW_DESC_MASK) == OVERFLOW_DESC_ID);

    // Filler samples from the continuous TX overflow descriptor are not
    // queued application data and therefore never contribute to tx_level.
    active_data = channel_active
                  && !overflow_active
                  && (struct_type == LDMA_CH_CTRL_STRUCTTYPE_TRANSFER);
    active_cleaner = channel_active
                     && (struct_type == LDMA_CH_CTRL_STRUCTTYPE_WRITE);

    if (active_data) {
      hw_src = (uintptr_t)channel->SRC;
    } else if (active_cleaner) {
      hw_dst = (uintptr_t)channel->DST;
    }

    hw_link_after = channel->LINK;

    if (unlikely(hw_link != hw_link_after || (count & 1U))) {
      snapshot_valid = false;
    } else {
      for (unsigned int i = 0; i < (count / 2U); i++) {
        uint16_t datadesc_idx = (uint16_t)(((unsigned int)head + (i * 2U))
                                           & ((unsigned int)chain->size - 1U));
        uint16_t cleandesc_idx = (uint16_t)(((unsigned int)datadesc_idx + 1U)
                                            & ((unsigned int)chain->size - 1U));
        const dma_descriptor_t *datadesc = &chain->descriptors[datadesc_idx];
        const dma_descriptor_t *cleandesc = &chain->descriptors[cleandesc_idx];
        uint32_t desc_ctrl;
        uint32_t len = 0;

        if (datadesc->link == DMA_DESCRIPTOR_COMPLETED) {
          continue;
        }

        desc_ctrl = datadesc->ctrl;
        if ((desc_ctrl & _LDMA_CH_CTRL_STRUCTTYPE_MASK)
            == LDMA_CH_CTRL_STRUCTTYPE_TRANSFER) {
          len = ((desc_ctrl & _LDMA_CH_CTRL_XFERCNT_MASK)
                 >> _LDMA_CH_CTRL_XFERCNT_SHIFT) + 1U;
        }

        if (unlikely((level + len) >= DMA_TX_LEVEL_INVALID)) {
          snapshot_valid = false;
          break;
        }
        level += len;

        if (active_data) {
          uint32_t cleaner_link = LDMA_CH_LINK_LINKMODE_ABSOLUTE
                                  | LDMA_CH_LINK_LINK
                                  | ((uint32_t)cleandesc
                                     & _LDMA_CH_LINK_LINKADDR_MASK);

          if (hw_link == cleaner_link) {
            uint32_t consumed = 0;

            if (unlikely((hw_ctrl & DMA_TX_LEVEL_CTRL_ID_MASK)
                         != (desc_ctrl & DMA_TX_LEVEL_CTRL_ID_MASK))) {
              snapshot_valid = false;
              break;
            }

            if (chain->tx_src_stride == 0U) {
              uint32_t remaining = ((hw_ctrl & _LDMA_CH_CTRL_XFERCNT_MASK)
                                    >> _LDMA_CH_CTRL_XFERCNT_SHIFT) + 1U;

              if (unlikely(remaining > len)) {
                snapshot_valid = false;
                break;
              }
              consumed = len - remaining;
            } else {
              uintptr_t start = (uintptr_t)datadesc->src;
              uintptr_t distance;

              if (unlikely(hw_src < start)) {
                snapshot_valid = false;
                break;
              }

              distance = hw_src - start;
              consumed = (uint32_t)(distance / chain->tx_src_stride);
              if (unlikely(consumed > len)) {
                snapshot_valid = false;
                break;
              }
            }

            level -= consumed;
            active_data_found = true;
          }
        } else if (active_cleaner
                   && (hw_dst == (uintptr_t)&datadesc->link)) {
          // The cleaner is current, so its associated data is fully consumed.
          level -= len;
        }
      }
    }

    hw_ctrl_after = channel->CTRL;
    hw_link_after = channel->LINK;

    if (unlikely(hw_link != hw_link_after
                 || ((hw_ctrl ^ hw_ctrl_after) & DMA_TX_LEVEL_CTRL_ID_MASK)
                 != 0U
                 || (active_data && !active_data_found))) {
      snapshot_valid = false;
    }

    if (likely(snapshot_valid)) {
      chain->tx_level = (uint16_t)level;
      return true;
    }
  }

  chain->tx_level = DMA_TX_LEVEL_INVALID;
  return false;
}

#if defined(DMA_DRIVER_STANDALONE)

/// DMA callback structure
typedef struct {
  dma_callback_t cb;
  void *param;
} dma_callback_entry_t;

/// DMA callback list
static dma_callback_entry_t ldma_callbacks[DMA_CHAN_COUNT];

void dma_driver_init(void)
{
  sl_hal_ldma_init_t ldma_init = SL_HAL_LDMA_INIT_DEFAULT;

  sl_clock_manager_enable_bus_clock(SL_BUS_CLOCK_LDMA0);
  sl_clock_manager_enable_bus_clock(SL_BUS_CLOCK_LDMAXBAR0);

  sl_interrupt_manager_set_irq_priority(LDMA_IRQn, 0);

  sl_hal_ldma_enable(LDMA);
  sl_hal_ldma_init(LDMA, &ldma_init);
}

/// DMA IRQ handler
void LDMA_IRQHandler(void)
{
  /* Get all pending and enabled interrupts. */
  uint32_t pending = sl_hal_ldma_get_enabled_pending_interrupts(LDMA);

  /* Loop on an LDMA error to enable debugging. */
  if (pending & LDMA_IF_ERROR) {
    for (;; ) {
      // blocking
    }
  }

  /* Iterate over all LDMA channels. */
  while (pending) {
    uint32_t ch, mask;

    ch = __builtin_ffs(pending) - 1U;
    mask = 0x1 << ch;
    pending &= ~mask;

    sl_hal_ldma_clear_interrupts(LDMA, mask);

    /* Perform more actions here, execute callbacks, and so on. */
    if (ldma_callbacks[ch].cb) {
      ldma_callbacks[ch].cb(ch, ldma_callbacks[ch].param);
    }
  }
}

bool dma_register_callback(unsigned int ch, dma_callback_t callback, void *param)
{
  if (ch >= DMA_CHAN_COUNT || !callback) {
    return false;
  }

  if (ldma_callbacks[ch].cb) {
    return false;
  }

  ldma_callbacks[ch].cb = callback;
  ldma_callbacks[ch].param = param;

  return true;
}

bool dma_unregister_callback(unsigned int ch)
{
  if (ch >= DMA_CHAN_COUNT) {
    return false;
  }

  ldma_callbacks[ch].cb = NULL;
  ldma_callbacks[ch].param = NULL;

  return true;
}
#endif

/***************************************************************************//**
 * @brief Transfer completion callback function.
 *
 * @details
 *  The callback function is called when a transfer is complete.
 *
 * @param[in] channel
 *  The DMA channel number.
 *
 * @param[in] param
 *  Optional user parameter supplied on DMA invocation.
 ******************************************************************************/
#if defined(DMA_DRIVER_STANDALONE)
static void dma_xfer_callback(unsigned int ch, void *param)
#else
static bool dma_xfer_callback(unsigned int ch,
                              unsigned int sequenceNo,
                              void *param)
#endif
{
  (void)ch;
#if !defined(DMA_DRIVER_STANDALONE)
  (void)sequenceNo;
#endif

  dma_desc_chain_base_type_t *chain = (dma_desc_chain_base_type_t *)param;
  unsigned int count;

  count = __atomic_load(&chain->count, memory_order_acquire);
  while (count) {
    dma_descriptor_t *desc;
    uint32_t ctrl;
    uint32_t len;
    uint32_t link;

    desc = &chain->descriptors[__atomic_load(&chain->head, memory_order_acquire)];
    ctrl = desc->ctrl;
    link = desc->link;
    dma_log_extreme("Checking descriptor %p (%08" PRIx32 ", %08" PRIx32 ")\n", desc, ctrl, link);

    // Bail out in case the current descriptor is still clean or not yet completed
    if (link != DMA_DESCRIPTOR_COMPLETED) {
      dma_log_extreme("Reached a clean/complete descriptor\n");
      break;
    }

    len = ((ctrl & _LDMA_CH_CTRL_XFERCNT_MASK) >> _LDMA_CH_CTRL_XFERCNT_SHIFT) + 1U;
    (void)len;

    // If a descriptor is seen as completed, the cleaning descriptor is also
    // completed, as it is the one setting the status.
    // Have to remove 2 descriptors at once.
    count = dma_desc_chain_pop(chain, 2);

    // The DMA increases the pointer after the transfer has completed, so it
    // will point 1 unit after the last byte of the transfer (no -1 here)
    dma_log_extreme("Completed transfer of %" PRIu32 " units from %p\n", len, desc->src);

    // Call the user-specified callback, if there's any.
    if (desc->cb) {
      desc->cb(ch, desc->param);
    }
  }

  dma_log_extreme("Active descriptors: %u\n", count);

#if !defined(DMA_DRIVER_STANDALONE)
  return false;
#endif
}

bool dma_chain_init_tx(void *param, unsigned int ch, void *dst, uint32_t per, uint32_t flags)
{
  dma_desc_chain_base_type_t *chain = (dma_desc_chain_base_type_t *)param;
  LDMA_CH_TypeDef *channel;
  LDMAXBAR_CH_TypeDef *xbar;
  uint32_t chan_mask;

  if (ch >= DMA_CHAN_COUNT || !dst || !chain) {
    return false;
  }

#if defined(DMA_DRIVER_STANDALONE)
  if (!dma_register_callback(ch, dma_xfer_callback, param)) {
    return false;
  }
#else
  if (DMADRV_SetCallback(ch, dma_xfer_callback, param) != ECODE_EMDRV_DMADRV_OK) {
    return false;
  }
#endif

  channel = &LDMA->CH[ch];
  xbar = &LDMAXBAR->CH[ch];
  chan_mask = 1U << ch;

  chain->channel = (uint16_t)ch;
  chain->flags = flags | DMA_DEFAULT_TX_FLAGS;
  chain->tx_level = DMA_TX_LEVEL_INVALID;
  chain->is_transmit = true;
  chain->tx_level_monitoring = false;
  chain->tx_src_stride = dma_desc_chain_get_tx_src_stride(chain->flags);
  chain->saved_address = dst;
  chain->overflow_desc = NULL;

  // Prepare for transmit
  for (unsigned int i = 0; i < chain->size / 2U; i++) {
    dma_descriptor_t *datadesc = &chain->descriptors[i * 2U];
    dma_descriptor_t *cleandesc = &chain->descriptors[(i * 2U) + 1U];

    datadesc->ctrl = 0; // not constant, set by submitting
    datadesc->src =  NULL; // not constant, set by submitting
    datadesc->dst =  dst;
    datadesc->link = 0; // cleared by completion, set by submitting

    // The DMA is a bit dumb and does not tell what descriptors has been completed
    // as it does not modify the in-memory descriptor list. It could be possible
    // to track source/destination addresses, but it would be a very error-prone
    // and unreliable workaround (been there, done that). For example, if the same
    // area is submitted many times consecutively, it's impossible to tell which
    // one does the current pointer belong to, as it falls in range of every of
    // them. Also if many short transfers finish quickly with possibly multiple
    // wraparounds, it's not possible to tell how many times a given area has
    // been completed.
    // So clear the LINK field "manually" instead, by setting a follow-up descriptor
    // each time.
    cleandesc->ctrl = 0; // not constant, LDMA_CH_CTRL_DONEIEN changes
    cleandesc->src = (const void *)DMA_DESCRIPTOR_COMPLETED;
    cleandesc->dst = &datadesc->link;
    cleandesc->link = 0; // not constant, changes when linking
  }

  xbar->REQSEL = per;
  channel->CFG = 0;
  channel->LOOP = 0;
  channel->CTRL = 0;
  channel->SRC = 0;
  channel->DST = 0;
  channel->LINK = 0;
  LDMA->CHDONE_CLR = chan_mask;
  LDMA->DBGHALT_SET = chan_mask;
  __DSB();

  sl_hal_ldma_enable_interrupts(LDMA, chan_mask);

  return true;
}

bool dma_chain_init_rx(void *param, unsigned int ch, void *src, uint32_t per, uint32_t flags)
{
  dma_desc_chain_base_type_t *chain = (dma_desc_chain_base_type_t *)param;
  LDMA_CH_TypeDef *channel;
  LDMAXBAR_CH_TypeDef *xbar;
  uint32_t chan_mask;

  if (ch >= DMA_CHAN_COUNT || !src || !chain) {
    return false;
  }

#if defined(DMA_DRIVER_STANDALONE)
  if (!dma_register_callback(ch, dma_xfer_callback, param)) {
    return false;
  }
#else
  if (DMADRV_SetCallback(ch, dma_xfer_callback, param) != ECODE_EMDRV_DMADRV_OK) {
    return false;
  }
#endif

  channel = &LDMA->CH[ch];
  xbar = &LDMAXBAR->CH[ch];
  chan_mask = 1U << ch;

  chain->channel = (uint16_t)ch;
  chain->flags = flags | DMA_DEFAULT_RX_FLAGS;
  chain->tx_level = DMA_TX_LEVEL_INVALID;
  chain->is_transmit = false;
  chain->tx_level_monitoring = false;
  chain->tx_src_stride = 0;
  chain->saved_address = src;
  chain->overflow_desc = NULL;

  // Prepare for reception
  for (unsigned int i = 0; i < chain->size / 2U; i++) {
    dma_descriptor_t *datadesc = &chain->descriptors[i * 2U];
    dma_descriptor_t *cleandesc = &chain->descriptors[(i * 2U) + 1U];

    datadesc->ctrl = 0; // not constant, set by submitting
    datadesc->src =  src;
    datadesc->dst =  NULL; // not constant, set by submitting
    datadesc->link = 0; // cleared by completion, set by submitting

    // The DMA is a bit dumb and does not tell what descriptors has been completed
    // as it does not modify the in-memory descriptor list. It could be possible
    // to track source/destination addresses, but it would be a very error-prone
    // and unreliable workaround (been there, done that). For example, if the same
    // area is submitted many times consecutively, it's impossible to tell which
    // one does the current pointer belongs to, as it falls in range of every of
    // them. Also if many short transfers finish quickly with possibly multiple
    // wraparounds, it's not possible to tell how many times a given area has
    // been completed.
    // So clear the LINK field "manually" instead, by setting a follow-up descriptor
    // each time.
    cleandesc->ctrl = 0; // not constant, LDMA_CH_CTRL_DONEIEN changes
    cleandesc->src = (const void *)DMA_DESCRIPTOR_COMPLETED;
    cleandesc->dst = &datadesc->link;
    cleandesc->link = 0; // not constant, changes when linking
  }

  xbar->REQSEL = per;
  channel->CFG = 0;
  channel->LOOP = 0;
  channel->CTRL = 0;
  channel->SRC = 0;
  channel->DST = 0;
  channel->LINK = 0;
  LDMA->CHDONE_CLR = chan_mask;
  LDMA->DBGHALT_SET = chan_mask;
  __DSB();

  sl_hal_ldma_enable_interrupts(LDMA, chan_mask);

  return true;
}

bool dma_init_overflow_tx(dma_descriptor_t *overflow_desc, void *dst,
                          uint32_t flags, unsigned int overflow_len)
{
  static uint32_t overflow_filler = 0x00000000U;

  if (!overflow_len || overflow_len > DMA_DESCRIPTOR_MAX_COUNT
      || !overflow_desc || !dst) {
    return false;
  }

  // Set up the overflow container
  overflow_desc->ctrl = (flags & ~LDMA_CH_CTRL_DONEIEN)
                        | DMA_DEFAULT_OVERFLOW_FLAGS
                        | ((overflow_len - 1U) << _LDMA_CH_CTRL_XFERCNT_SHIFT);

  overflow_desc->src =  &overflow_filler;
  overflow_desc->dst =  dst;
  overflow_desc->link = LDMA_CH_LINK_LINKMODE_ABSOLUTE
                        | LDMA_CH_LINK_LINK
                        | ((uint32_t)overflow_desc
                           & _LDMA_CH_LINK_LINKADDR_MASK);

  return true;
}

bool dma_init_overflow_rx(dma_descriptor_t *overflow_desc, const void *src,
                          uint32_t flags, unsigned int overflow_len)
{
  static uint32_t overflow_storage;

  if (!overflow_len || overflow_len > DMA_DESCRIPTOR_MAX_COUNT
      || !overflow_desc || !src) {
    return false;
  }

  // Set up the overflow container
  overflow_desc->ctrl = (flags & ~LDMA_CH_CTRL_DONEIEN)
                        | DMA_DEFAULT_OVERFLOW_FLAGS
                        | ((overflow_len - 1U) << _LDMA_CH_CTRL_XFERCNT_SHIFT);

  overflow_desc->src =  src;
  overflow_desc->dst =  &overflow_storage;
  overflow_desc->link = LDMA_CH_LINK_LINKMODE_ABSOLUTE
                        | LDMA_CH_LINK_LINK
                        | ((uint32_t)overflow_desc
                           & _LDMA_CH_LINK_LINKADDR_MASK);

  return true;
}

bool dma_chain_init_tx_continuous(void *param, unsigned int ch, void *dst,
                                  uint32_t per, uint32_t flags,
                                  const dma_descriptor_t *overflow_desc)
{
  dma_desc_chain_base_type_t *chain = (dma_desc_chain_base_type_t *)param;
  LDMA_CH_TypeDef *channel;
  LDMAXBAR_CH_TypeDef *xbar;
  uint32_t chan_mask;
  uint32_t overflow_link;

  if (ch >= DMA_CHAN_COUNT || !dst || !chain || !overflow_desc) {
    return false;
  }

  if ((flags & _LDMA_CH_CTRL_SRCINC_MASK) == LDMA_CH_CTRL_SRCINC_NONE) {
    return false;
  }

#if defined(DMA_DRIVER_STANDALONE)
  if (!dma_register_callback(ch, dma_xfer_callback, param)) {
    return false;
  }
#else
  if (DMADRV_SetCallback(ch, dma_xfer_callback, param) != ECODE_EMDRV_DMADRV_OK) {
    return false;
  }
#endif

  channel = &LDMA->CH[ch];
  xbar = &LDMAXBAR->CH[ch];
  chan_mask = 1U << ch;

  overflow_link = LDMA_CH_LINK_LINKMODE_ABSOLUTE
                  | LDMA_CH_LINK_LINK
                  | ((uint32_t)overflow_desc
                     & _LDMA_CH_LINK_LINKADDR_MASK);

  chain->channel = (uint16_t)ch;
  chain->flags = flags | DMA_DEFAULT_TX_FLAGS;
  chain->tx_level = DMA_TX_LEVEL_INVALID;
  chain->is_transmit = true;
  chain->tx_level_monitoring = false;
  chain->tx_src_stride = dma_desc_chain_get_tx_src_stride(chain->flags);
  chain->saved_address = dst;
  chain->overflow_desc = overflow_desc;

  // Prepare for transmit
  for (unsigned int i = 0; i < chain->size / 2U; i++) {
    dma_descriptor_t *datadesc = &chain->descriptors[i * 2U];
    dma_descriptor_t *cleandesc = &chain->descriptors[(i * 2U) + 1U];

    datadesc->ctrl = 0; // not constant, set by submitting
    datadesc->src =  NULL; // not constant, set by submitting
    datadesc->dst =  dst;
    datadesc->link = 0; // cleared by completion, set by submitting

    // The DMA is a bit dumb and does not tell what descriptors has been completed
    // as it does not modify the in-memory descriptor list. It could be possible
    // to track source/destination addresses, but it would be a very error-prone
    // and unreliable workaround (been there, done that). For example, if the same
    // area is submitted many times consecutively, it's impossible to tell which
    // one does the current pointer belongs to, as it falls in range of every of
    // them. Also if many short transfers finish quickly with possibly multiple
    // wraparounds, it's not possible to tell how many times a given area has
    // been completed.
    // So clear the LINK field "manually" instead, by setting a follow-up descriptor
    // each time.
    cleandesc->ctrl = 0; // not constant, LDMA_CH_CTRL_DONEIEN changes
    cleandesc->src = (const void *)DMA_DESCRIPTOR_COMPLETED;
    cleandesc->dst = &datadesc->link;
    // automatic fallback to overflow_desc (updated by submitting)
    cleandesc->link = overflow_link;
  }

  xbar->REQSEL = per;
  channel->CFG = 0;
  channel->LOOP = 0;
  channel->CTRL = 0;
  channel->SRC = 0;
  channel->DST = 0;
  channel->LINK = overflow_link;

  LDMA->CHDONE_CLR = chan_mask;
  LDMA->DBGHALT_SET = chan_mask;
  __DSB();
  LDMA->LINKLOAD = chan_mask;
  __DSB();

  sl_hal_ldma_enable_interrupts(LDMA, chan_mask);

  return true;
}

bool dma_chain_init_rx_continuous(void *param, unsigned int ch, void *src,
                                  uint32_t per, uint32_t flags,
                                  const dma_descriptor_t *overflow_desc)
{
  dma_desc_chain_base_type_t *chain = (dma_desc_chain_base_type_t *)param;
  LDMA_CH_TypeDef *channel;
  LDMAXBAR_CH_TypeDef *xbar;
  uint32_t chan_mask;
  uint32_t overflow_link;

  if (ch >= DMA_CHAN_COUNT || !src || !chain || !overflow_desc) {
    return false;
  }

  if ((flags & _LDMA_CH_CTRL_DSTINC_MASK) == LDMA_CH_CTRL_DSTINC_NONE) {
    return false;
  }

#if defined(DMA_DRIVER_STANDALONE)
  if (!dma_register_callback(ch, dma_xfer_callback, param)) {
    return false;
  }
#else
  if (DMADRV_SetCallback(ch, dma_xfer_callback, param) != ECODE_EMDRV_DMADRV_OK) {
    return false;
  }
#endif

  channel = &LDMA->CH[ch];
  xbar = &LDMAXBAR->CH[ch];
  chan_mask = 1U << ch;

  overflow_link = LDMA_CH_LINK_LINKMODE_ABSOLUTE
                  | LDMA_CH_LINK_LINK
                  | ((uint32_t)overflow_desc
                     & _LDMA_CH_LINK_LINKADDR_MASK);

  chain->channel = (uint16_t)ch;
  chain->flags = flags | DMA_DEFAULT_RX_FLAGS;
  chain->tx_level = DMA_TX_LEVEL_INVALID;
  chain->is_transmit = false;
  chain->tx_level_monitoring = false;
  chain->tx_src_stride = 0;
  chain->saved_address = src;
  chain->overflow_desc = overflow_desc;

  // Prepare for reception
  for (unsigned int i = 0; i < chain->size / 2U; i++) {
    dma_descriptor_t *datadesc = &chain->descriptors[i * 2U];
    dma_descriptor_t *cleandesc = &chain->descriptors[(i * 2U) + 1U];

    datadesc->ctrl = 0; // not constant, set by submitting
    datadesc->src =  src;
    datadesc->dst =  NULL; // not constant, set by submitting
    datadesc->link = 0; // cleared by completion, set by submitting

    // The DMA is a bit dumb and does not tell what descriptors has been completed
    // as it does not modify the in-memory descriptor list. It could be possible
    // to track source/destination addresses, but it would be a very error-prone
    // and unreliable workaround (been there, done that). For example, if the same
    // area is submitted many times consecutively, it's impossible to tell which
    // one does the current pointer belongs to, as it falls in range of every of
    // them. Also if many short transfers finish quickly with possibly multiple
    // wraparounds, it's not possible to tell how many times a given area has
    // been completed.
    // So clear the LINK field "manually" instead, by setting a follow-up descriptor
    // each time.
    cleandesc->ctrl = 0; // not constant, LDMA_CH_CTRL_DONEIEN changes
    cleandesc->src = (const void *)DMA_DESCRIPTOR_COMPLETED;
    cleandesc->dst = &datadesc->link;
    // automatic fallback to overflow_desc (updated by submitting)
    cleandesc->link = overflow_link;
  }

  xbar->REQSEL = per;
  channel->CFG = 0;
  channel->LOOP = 0;
  channel->CTRL = 0;
  channel->SRC = 0;
  channel->DST = 0;
  channel->LINK = overflow_link;

  LDMA->CHDONE_CLR = chan_mask;
  LDMA->DBGHALT_SET = chan_mask;
  __DSB();
  LDMA->LINKLOAD = chan_mask;
  __DSB();

  sl_hal_ldma_enable_interrupts(LDMA, chan_mask);

  return true;
}

bool dma_start_chain(void *param)
{
  dma_desc_chain_base_type_t *chain = (dma_desc_chain_base_type_t *)param;
  register uint32_t chan_mask;

  if (unlikely(!chain)) {
    return false;
  }

  if (unlikely(__atomic_load(&chain->count, memory_order_acquire) == 0)) {
    return false;
  }

  chan_mask = (1U << (unsigned int)chain->channel);

  if (chain->overflow_desc) {
    LDMA_CH_TypeDef *channel = &LDMA->CH[chain->channel];
    const dma_descriptor_t *desc;
    uint32_t link;
    CORE_DECLARE_IRQ_STATE;

    desc = &chain->descriptors[__atomic_load(&chain->head, memory_order_acquire)];
    link = LDMA_CH_LINK_LINKMODE_ABSOLUTE
           | LDMA_CH_LINK_LINK
           | ((uint32_t)desc
              & _LDMA_CH_LINK_LINKADDR_MASK);

    // Sadly this stuff must be atomic and must complete as soon as possible
    __CORE_ENTER_CRITICAL();

    LDMA->CHDIS = chan_mask;
    __DSB();
    while ((LDMA->CHSTATUS & chan_mask) != 0) {
      // polling
    }

    LDMA->CHDONE_CLR = chan_mask;
    __DSB();

    // If the current is an overflow descriptor, start the new one
    if ((channel->CTRL & OVERFLOW_DESC_MASK) == OVERFLOW_DESC_ID) {
      channel->LINK = link;
      __DSB();
      LDMA->LINKLOAD = chan_mask;
      __DSB();

      __CORE_EXIT_CRITICAL();

      return true;
    }

    // Otherwise continue the current descriptor
    LDMA->CHEN = chan_mask;
    __DSB();

    __CORE_EXIT_CRITICAL();

    return false;
  }

  if (likely((LDMA->CHSTATUS & chan_mask) == 0)) {
    LDMA->CHDONE_CLR = chan_mask;
    __DSB();
    LDMA->LINKLOAD = chan_mask;
    __DSB();

    return true;
  }

  return false;
}

static void dma_cleanup_chain(dma_desc_chain_base_type_t *chain)
{
  unsigned int count = __atomic_load(&chain->count, memory_order_acquire);
  uint16_t head = __atomic_load(&chain->head, memory_order_acquire);

  // Each transfer occupies a data descriptor followed by a cleanup descriptor.
  // Invoke user callbacks directly: dma_xfer_callback() only handles completed
  // descriptors, while this cleanup also releases resources for stopped ones.
  while (count >= 2U) {
    dma_descriptor_t *desc = &chain->descriptors[head];

    if (desc->cb) {
      desc->cb(chain->channel, desc->param);
    }

    head = (uint16_t)(((unsigned int)head + 2U) & ((unsigned int)chain->size - 1U));
    count -= 2U;
  }

  __atomic_store(&chain->head, 2, memory_order_release);
  __atomic_store(&chain->tail, 1, memory_order_release);
  __atomic_store(&chain->count, 0, memory_order_release);
  chain->tx_level = DMA_TX_LEVEL_INVALID;

  if (chain->is_transmit) {
    // Restore the TX destination addresses
    for (unsigned int i = 0; i < chain->size / 2U; i++) {
      dma_descriptor_t *datadesc = &chain->descriptors[i * 2U];

      datadesc->dst = chain->saved_address;
    }
  } else {
    // Restore the RX source addresses
    for (unsigned int i = 0; i < chain->size / 2U; i++) {
      dma_descriptor_t *datadesc = &chain->descriptors[i * 2U];

      datadesc->src = chain->saved_address;
    }
  }
}

bool dma_stop_chain(void *param)
{
  dma_desc_chain_base_type_t *chain = (dma_desc_chain_base_type_t *)param;
  LDMA_CH_TypeDef *channel;
  register uint32_t chan_mask;
  bool ret = true;

  if (unlikely(!chain)) {
    return false;
  }

  channel = &LDMA->CH[chain->channel];
  chan_mask = (1U << (unsigned int)chain->channel);

  if (chain->overflow_desc) {
    const dma_descriptor_t *desc;
    uint32_t link;
    CORE_DECLARE_IRQ_STATE;

    desc = chain->overflow_desc;
    link = LDMA_CH_LINK_LINKMODE_ABSOLUTE
           | LDMA_CH_LINK_LINK
           | ((uint32_t)desc
              & _LDMA_CH_LINK_LINKADDR_MASK);

    // Sadly this stuff must be atomic and must complete as soon as possible
    __CORE_ENTER_CRITICAL();

    LDMA->CHDIS = chan_mask;
    __DSB();

    while ((LDMA->CHSTATUS & chan_mask) != 0) {
      // polling
    }

    LDMA->CHDONE_CLR = chan_mask;
    __DSB();

    // If the current is an not overflow descriptor, start the overflow
    if (likely((channel->CTRL & OVERFLOW_DESC_MASK) != OVERFLOW_DESC_ID)) {
      channel->LINK = link;
      __DSB();
      LDMA->LINKLOAD = chan_mask;
      __DSB();
    } else {
      LDMA->CHEN = chan_mask;
      __DSB();

      ret = false;
    }

    __CORE_EXIT_CRITICAL();

    goto clear;
  }

  if (unlikely((LDMA->CHSTATUS & chan_mask) == 0)) {
    ret = false;
  }

  LDMA->CHDIS = chan_mask;
  __DSB();

  while ((LDMA->CHSTATUS & chan_mask) != 0) {
    // polling
  }

  channel->LINK = 0;

  clear:
  sl_hal_ldma_disable_interrupts(LDMA, chan_mask);
  dma_cleanup_chain(chain);
  sl_hal_ldma_enable_interrupts(LDMA, chan_mask);

  return ret;
}

bool dma_poll_chain(void *param)
{
  const dma_desc_chain_base_type_t *chain = (dma_desc_chain_base_type_t *)param;

  if (unlikely(!chain)) {
    return false;
  }

  if (chain->overflow_desc) {
    const LDMA_CH_TypeDef *channel = &LDMA->CH[chain->channel];

    // If the current is an overflow descriptor, it is stopped
    return ((channel->CTRL & OVERFLOW_DESC_MASK) != OVERFLOW_DESC_ID);
  }

  return ((LDMA->CHSTATUS & (1U << (unsigned int)chain->channel)) != 0);
}

bool dma_flush_chain(void *param)
{
  const dma_desc_chain_base_type_t *chain = (dma_desc_chain_base_type_t *)param;

  if (unlikely(!chain)) {
    return false;
  }

  if (chain->overflow_desc) {
    const LDMA_CH_TypeDef *channel = &LDMA->CH[chain->channel];

    // If the current is an overflow descriptor, it is stopped
    while ((channel->CTRL & OVERFLOW_DESC_MASK) != OVERFLOW_DESC_ID) {
      // polling
    }
  } else {
    while ((LDMA->CHSTATUS & (1U << (unsigned int)chain->channel)) != 0) {
      // polling
    }
  }

  return true;
}

bool dma_check_chain(unsigned int descriptors, bool wait, void *param)
{
  dma_desc_chain_base_type_t *chain = (dma_desc_chain_base_type_t *)param;

  if (unlikely(!chain || descriptors > (chain->size / 2U))) {
    return false;
  }

  if (!wait && (__atomic_load(&chain->count, memory_order_acquire) + (descriptors * 2U)) > chain->size) {
    return false;
  }

  while ((__atomic_load(&chain->count, memory_order_acquire) + (descriptors * 2U)) > chain->size) {
    // polling
  }

  return true;
}

bool dma_start_chains(unsigned int count, ...)
{
  CORE_DECLARE_IRQ_STATE;
  register uint32_t all_mask = 0;
  register uint32_t stop_mask = 0;
  va_list ap;

  if (unlikely(!count)) {
    return false;
  }

  va_start(ap, count);

  for (unsigned int i = 0; i < count; i++) {
    dma_desc_chain_base_type_t *chain = va_arg(ap, dma_desc_chain_base_type_t *);

    if (unlikely(!chain || !__atomic_load(&chain->count, memory_order_acquire))) {
      goto error;
    }

    register uint32_t ch_mask = (1U << (unsigned int)chain->channel);

    if (chain->overflow_desc) {
      const LDMA_CH_TypeDef *channel = &LDMA->CH[chain->channel];

      if (unlikely((channel->CTRL & OVERFLOW_DESC_MASK) != OVERFLOW_DESC_ID)) {
        goto error;
      }

      stop_mask |= ch_mask;
    } else if (unlikely((LDMA->CHSTATUS & ch_mask))) {
      goto error;
    }

    all_mask |= ch_mask;
  }

  va_end(ap);

  __CORE_ENTER_CRITICAL();

  LDMA->CHDIS = stop_mask;
  __DSB();

  va_start(ap, count);

  for (unsigned int i = 0; i < count; i++) {
    dma_desc_chain_base_type_t *chain = va_arg(ap, dma_desc_chain_base_type_t *);
    LDMA_CH_TypeDef *channel = &LDMA->CH[chain->channel];
    uint32_t ch_mask = (1U << (unsigned int)chain->channel);
    const dma_descriptor_t *desc = &chain->descriptors[__atomic_load(&chain->head, memory_order_acquire)];

    while (LDMA->CHSTATUS & ch_mask) {
      // polling
    }

    // All the reference manuals state that the WRI and SYNC structure types can only be linked in from memory.
    // However at least WRI descriptors have been tested on an FG25 to work normally, completing the write and
    // following the link, given that the given channel has an active request line.
    // SYNC descriptors start immediately even without an active request line as soon as the channel is enabled.
    // The link is followed, but the SYNCSET/SYNCCLR registers have no effect.
    // Linked DMA chains managed by this driver do not use STRUCTTYPE=SYNC so the unroll below shall be safe.
    channel->CTRL = desc->ctrl;
    channel->SRC = (uint32_t)desc->src;
    channel->DST = (uint32_t)desc->dst;
    channel->LINK = (uint32_t)desc->link;
  }

  va_end(ap);

  LDMA->CHDONE_CLR = all_mask;
  __DSB();
  LDMA->CHEN = all_mask;
  __DSB();

  __CORE_EXIT_CRITICAL();

  return true;

  error:
  va_end(ap);

  return false;
}

bool dma_stop_chains(unsigned int count, ...)
{
  CORE_DECLARE_IRQ_STATE;
  register uint32_t all_mask = 0;
  register uint32_t restart_mask = 0;
  bool ret = true;
  va_list ap;

  if (unlikely(!count)) {
    return false;
  }

  va_start(ap, count);

  for (unsigned int i = 0; i < count; i++) {
    dma_desc_chain_base_type_t *chain = va_arg(ap, dma_desc_chain_base_type_t *);

    if (unlikely(!chain)) {
      ret = false;

      continue;
    }

    register uint32_t ch_mask = (1U << (unsigned int)chain->channel);
    if (unlikely(!(LDMA->CHSTATUS & ch_mask))) {
      ret = false;
    }

    all_mask |= ch_mask;

    if (chain->overflow_desc) {
      restart_mask |= ch_mask;
    }
  }

  va_end(ap);

  __CORE_ENTER_CRITICAL();

  LDMA->CHDIS = all_mask;
  __DSB();

  sl_hal_ldma_disable_interrupts(LDMA, all_mask);

  va_start(ap, count);

  for (unsigned int i = 0; i < count; i++) {
    dma_desc_chain_base_type_t *chain = va_arg(ap, dma_desc_chain_base_type_t *);

    if (unlikely(!chain)) {
      continue;
    }

    LDMA_CH_TypeDef *channel = &LDMA->CH[chain->channel];
    uint32_t ch_mask = (1U << (unsigned int)chain->channel);

    const dma_descriptor_t *overflow_desc = chain->overflow_desc;

    while (LDMA->CHSTATUS & ch_mask) {
      // polling
    }

    if (overflow_desc) {
      // Keep continuous-mode channels running on their overflow descriptor.
      if (unlikely((channel->CTRL & OVERFLOW_DESC_MASK) == OVERFLOW_DESC_ID)) {
        ret = false;
        continue;
      }

      // Unroll the LINKLOAD to restart all involved channels at once
      channel->CTRL = overflow_desc->ctrl;
      channel->SRC = (uint32_t)overflow_desc->src;
      channel->DST = (uint32_t)overflow_desc->dst;
      channel->LINK = (uint32_t)overflow_desc->link;
    } else {
      channel->LINK = 0;
    }
  }

  va_end(ap);

  LDMA->CHDONE_CLR = all_mask;
  __DSB();
  LDMA->CHEN = restart_mask;
  __DSB();

  __CORE_EXIT_CRITICAL();

  // Finally do the time-unbounded cleanup phase
  va_start(ap, count);
  for (unsigned int i = 0; i < count; i++) {
    dma_desc_chain_base_type_t *chain = va_arg(ap, dma_desc_chain_base_type_t *);

    if (likely(chain)) {
      dma_cleanup_chain(chain);
    }
  }
  va_end(ap);

  sl_hal_ldma_enable_interrupts(LDMA, all_mask);

  return ret;
}

bool dma_poll_chains(unsigned int count, ...)
{
  bool running = false;
  uint32_t chan_mask = 0;
  va_list ap;

  if (unlikely(!count)) {
    return false;
  }

  va_start(ap, count);

  for (unsigned int i = 0; i < count; i++) {
    const dma_desc_chain_base_type_t *chain = va_arg(ap, dma_desc_chain_base_type_t *);

    if (unlikely(!chain)) {
      continue;
    }

    if (chain->overflow_desc) {
      const LDMA_CH_TypeDef *channel = &LDMA->CH[chain->channel];

      // If the current is an overflow descriptor, it is stopped
      running = running || ((channel->CTRL & OVERFLOW_DESC_MASK) != OVERFLOW_DESC_ID);
    } else {
      chan_mask |= (1U << (unsigned int)chain->channel);
    }
  }

  va_end(ap);

  running = running || ((LDMA->CHSTATUS & chan_mask) != 0);

  return running;
}

bool dma_flush_chains(unsigned int count, ...)
{
  bool ret = false;
  va_list ap;

  if (unlikely(!count)) {
    return false;
  }

  va_start(ap, count);

  for (unsigned int i = 0; i < count; i++) {
    const dma_desc_chain_base_type_t *chain = va_arg(ap, dma_desc_chain_base_type_t *);

    if (unlikely(!chain)) {
      goto error;
    }

    if (chain->overflow_desc) {
      const LDMA_CH_TypeDef *channel = &LDMA->CH[chain->channel];

      // If the current is an overflow descriptor, it is stopped
      while ((channel->CTRL & OVERFLOW_DESC_MASK) != OVERFLOW_DESC_ID) {
        // polling
      }
    } else {
      while ((LDMA->CHSTATUS & (1U << (unsigned int)chain->channel)) != 0) {
        // polling
      }
    }
  }

  ret = true;

  error:
  va_end(ap);

  return ret;
}

bool dma_check_chains(unsigned int descriptors, bool wait, unsigned int count, ...)
{
  bool ret = false;
  va_list ap;

  if (unlikely(!count)) {
    return false;
  }

  va_start(ap, count);

  for (unsigned int i = 0; i < count; i++) {
    dma_desc_chain_base_type_t *chain = va_arg(ap, dma_desc_chain_base_type_t *);

    if (unlikely(!chain || descriptors > (chain->size / 2U))) {
      goto error;
    }

    if (!wait && (__atomic_load(&chain->count, memory_order_acquire) + (descriptors * 2U)) > chain->size) {
      goto error;
    } else {
      while ((__atomic_load(&chain->count, memory_order_acquire) + (descriptors * 2U)) > chain->size) {
        // polling
      }
    }
  }

  ret = true;

  error:
  va_end(ap);

  return ret;
}

bool dma_transmit(void *param, const dma_sg_entry_t *sg_list, unsigned int sg_count,
                  bool start, bool block)
{
  dma_desc_chain_base_type_t *chain = (dma_desc_chain_base_type_t *)param;
  LDMA_CH_TypeDef *channel;
  uint32_t chan_mask;
  dma_descriptor_t *olddesc, *cleandesc = NULL;
  uint32_t currlink, newlink;

  if (unlikely(!chain || !chain->is_transmit || !sg_list || !sg_count
               || (sg_count > (chain->size / 2U)))) {
    dma_log_error("Called with invalid parameters, aborting\n");
    return false;
  }

  for (unsigned int i = 0; i < sg_count; i++) {
    const dma_sg_entry_t *sg_entry = &sg_list[i];

    if (unlikely(sg_entry->len > DMA_DESCRIPTOR_MAX_COUNT)) {
      dma_log_error("Scatter-gather entry is too big, aborting\n");
      return false;
    }

    if (unlikely((unsigned int)(!!sg_entry->data) ^ (unsigned int)(!!sg_entry->len))) {
      dma_log_error("Called with invalid parameters, aborting\n");
      return false;
    }
  }

  channel = &LDMA->CH[chain->channel];
  chan_mask = 1U << (unsigned int)chain->channel;

  for (;; ) {
    if (likely((__atomic_load(&chain->count, memory_order_acquire) + (sg_count * 2U)) <= chain->size)) {
      break;
    }

    if (unlikely(!block)) {
      dma_log_error("Not enough free descriptors, aborting\n");
      return false;
    }
  }

  olddesc = &chain->descriptors[__atomic_load(&chain->tail, memory_order_acquire)]; // previous cleandesc
  // start of new fragment
  newlink = LDMA_CH_LINK_LINKMODE_ABSOLUTE
            | LDMA_CH_LINK_LINK
            | ((uint32_t)&chain->descriptors[dma_desc_chain_get_next(chain)]
               & _LDMA_CH_LINK_LINKADDR_MASK);

  for (unsigned int i = 0; i < sg_count; i++) {
    const dma_sg_entry_t *sg_entry = &sg_list[i];
    unsigned int datadesc_idx, cleandesc_idx;
    dma_descriptor_t *datadesc;

    datadesc_idx = dma_desc_chain_push_prep(chain);
    datadesc = &chain->descriptors[datadesc_idx];

    if (likely(cleandesc != NULL)) {
      cleandesc->link = LDMA_CH_LINK_LINKMODE_ABSOLUTE
                        | LDMA_CH_LINK_LINK
                        | ((uint32_t)datadesc
                           & _LDMA_CH_LINK_LINKADDR_MASK);
    }

    cleandesc_idx = dma_desc_chain_push_prep(chain);
    cleandesc = &chain->descriptors[cleandesc_idx];

    if (unlikely(!sg_entry->len)) {
      // This is a syncing request - do nothing besides invoking the callback.
      // Have to do something which completes quickly and makes no harm.
      // This is going to be a WRITE descriptor, which writes the value in
      // SRC to the address contained in DST. So the preset value in DST
      // is going trashed... unless the same value is written back what
      // was there, by the DMA itself, which is exactly what's being
      // implemented here.
      // LDMA_CH_CTRL_SRCINC_NONE is 0x03000000 and
      // LDMA_CH_CTRL_DSTINC_NONE is 0x30000000 so
      // this is not going to match as overflow descriptor.
      datadesc->ctrl = LDMA_CH_CTRL_STRUCTTYPE_WRITE
                       | LDMA_CH_CTRL_STRUCTREQ;
      datadesc->src = datadesc->dst;
      datadesc->dst = (volatile void *)&datadesc->dst;
    } else {
      datadesc->ctrl = (chain->flags & ~LDMA_CH_CTRL_DONEIEN)
                       | ((sg_entry->len - 1U) << _LDMA_CH_CTRL_XFERCNT_SHIFT);
      datadesc->src  = sg_entry->data;
    }

    datadesc->link = LDMA_CH_LINK_LINKMODE_ABSOLUTE
                     | LDMA_CH_LINK_LINK
                     | ((uint32_t)cleandesc
                        & _LDMA_CH_LINK_LINKADDR_MASK);

    datadesc->cb = sg_entry->cb;
    datadesc->param = sg_entry->param;

    // If no callbacks will be requested at all or a callback has been set now...
    if (!(chain->flags & LDMA_CH_CTRL_DONEIEN) || sg_entry->cb) {
      // ... Then have to trigger an IRQ
      cleandesc->ctrl = LDMA_CH_CTRL_STRUCTTYPE_WRITE
                        | LDMA_CH_CTRL_STRUCTREQ
                        | LDMA_CH_CTRL_DONEIEN;
    } else {
      // ... Otherwise skip IRQ
      cleandesc->ctrl = LDMA_CH_CTRL_STRUCTTYPE_WRITE
                        | LDMA_CH_CTRL_STRUCTREQ;
    }

    dma_log_extreme("Queued descriptor %p cleaner %p prev %p (%08" PRIx32 ")\n",
                    datadesc, cleandesc, olddesc, datadesc->ctrl);
  }

  if (chain->overflow_desc) {
    uint32_t overflow_link;

    overflow_link = LDMA_CH_LINK_LINKMODE_ABSOLUTE
                    | LDMA_CH_LINK_LINK
                    | ((uint32_t)chain->overflow_desc
                       & _LDMA_CH_LINK_LINKADDR_MASK);

    cleandesc->link = overflow_link;

    dma_desc_chain_push_complete(chain, sg_count * 2U);

    // Link the new descriptor after the old tail
    olddesc->link = newlink;
    __DSB();

    if (likely(start)) {
      CORE_DECLARE_IRQ_STATE;

      // Sadly this stuff must be atomic and must complete as soon as possible
      __CORE_ENTER_CRITICAL();

      LDMA->CHDIS = chan_mask;
      __DSB();
      while ((LDMA->CHSTATUS & chan_mask) != 0) {
        // polling
      }

      LDMA->CHDONE_CLR = chan_mask;
      __DSB();

      // If the current is an overflow descriptor, start the new one
      if ((channel->CTRL & OVERFLOW_DESC_MASK) == OVERFLOW_DESC_ID) {
        channel->LINK = LDMA_CH_LINK_LINKMODE_ABSOLUTE
                        | LDMA_CH_LINK_LINK
                        | ((uint32_t)&chain->descriptors[__atomic_load(&chain->head, memory_order_acquire)]
                           & _LDMA_CH_LINK_LINKADDR_MASK);
        __DSB();
        LDMA->LINKLOAD = chan_mask;
        __DSB();

        __CORE_EXIT_CRITICAL();

        if (chain->tx_level_monitoring) {
          (void)dma_desc_chain_update_tx_level(chain);
        }
        return true;
      }

      // Otherwise continue the current descriptor
      LDMA->CHEN = chan_mask;
      __DSB();

      __CORE_EXIT_CRITICAL();
    }

    if (chain->tx_level_monitoring) {
      (void)dma_desc_chain_update_tx_level(chain);
    }
    return true;
  }

  cleandesc->link = 0;

  dma_desc_chain_push_complete(chain, sg_count * 2U);

  // Link the new descriptor after the old tail
  olddesc->link = newlink;
  __DSB();

  // It might be possible that it was already too late, the DMA already loaded
  // the descriptor or even already have finished it. In this case changing
  // memory won't do anything, need to modify the LINK register directly.
  currlink = channel->LINK;
  if (likely(!currlink)) {
    channel->LINK = newlink;
    __DSB();

    olddesc->link = 0;

    // the DMA might still be running or not
    // if not, going to start it below if it was requested
  }

  // Now start the transfer, if it was requested
  if (likely(start)) {
    if (likely((LDMA->CHSTATUS & chan_mask) == 0)) {
      LDMA->CHDONE_CLR = chan_mask;
      __DSB();
      LDMA->LINKLOAD = chan_mask;
      __DSB();

      dma_log_extreme("DMA was force-started\n");
    } else {
      dma_log_extreme("DMA did not stop yet, good\n");
    }
  }

// cppcheck-suppress duplicateBranch
// NOLINTNEXTLINE(bugprone-branch-clone)
  if (likely(currlink)) {
    dma_log_extreme("Seen a valid link of %08" PRIx32 "\n", currlink);
  } else {
    dma_log_extreme("DMA was force-linked\n");
  }

  if (chain->tx_level_monitoring) {
    (void)dma_desc_chain_update_tx_level(chain);
  }
  return true;
}

bool dma_chain_set_tx_monitoring(void *param, bool enable)
{
  dma_desc_chain_base_type_t *chain = (dma_desc_chain_base_type_t *)param;

  if (unlikely(!chain || !chain->is_transmit)) {
    return false;
  }

  chain->tx_level_monitoring = enable;
  chain->tx_level = DMA_TX_LEVEL_INVALID;

  if (enable) {
    (void)dma_desc_chain_update_tx_level(chain);
  }

  return true;
}

bool dma_chain_get_tx_level(const void *param, uint16_t *level)
{
  const dma_desc_chain_base_type_t *chain = (const dma_desc_chain_base_type_t *)param;

  if (unlikely(!chain || !level || chain->tx_level == DMA_TX_LEVEL_INVALID)) {
    return false;
  }

  *level = chain->tx_level;
  return true;
}

bool dma_receive(void *param, void *data, unsigned int len,
                 dma_callback_t cb, void *userparam,
                 bool start, bool block)
{
  dma_desc_chain_base_type_t *chain = (dma_desc_chain_base_type_t *)param;
  LDMA_CH_TypeDef *channel;
  uint32_t chan_mask;
  dma_descriptor_t *olddesc, *cleandesc = NULL;
  uint32_t currlink, newlink;
  unsigned int datadesc_idx, cleandesc_idx;
  dma_descriptor_t *datadesc;

  if (unlikely(!chain || chain->is_transmit || len > DMA_DESCRIPTOR_MAX_COUNT)) {
    dma_log_error("Scatter-gather entry is too big, aborting\n");
    return false;
  }

  if (unlikely((unsigned int)(!!data) ^ (unsigned int)(!!len))) {
    dma_log_error("Called with invalid parameters, aborting\n");
    return false;
  }

  channel = &LDMA->CH[chain->channel];
  chan_mask = 1U << (unsigned int)chain->channel;

  for (;; ) {
    if (likely((__atomic_load(&chain->count, memory_order_acquire) + 2) <= chain->size)) {
      break;
    }

    if (unlikely(!block)) {
      dma_log_error("Not enough free descriptors, aborting\n");
      return false;
    }
  }

  olddesc = &chain->descriptors[__atomic_load(&chain->tail, memory_order_acquire)]; // previous cleandesc
  // start of new fragment
  newlink = LDMA_CH_LINK_LINKMODE_ABSOLUTE
            | LDMA_CH_LINK_LINK
            | ((uint32_t)&chain->descriptors[dma_desc_chain_get_next(chain)]
               & _LDMA_CH_LINK_LINKADDR_MASK);

  datadesc_idx = dma_desc_chain_push_prep(chain);
  datadesc = &chain->descriptors[datadesc_idx];

  cleandesc_idx = dma_desc_chain_push_prep(chain);
  cleandesc = &chain->descriptors[cleandesc_idx];

  if (unlikely(!len)) {
    // This is a syncing request - do nothing besides invoking the callback
    // Have to do something which completes quickly and makes no harm.
    // This is going to be a WRITE descriptor, which writes the value in
    // SRC to the address contained in DST. The SRC is important, but
    // it will not change, but have to write the value somewhere.
    // So just write it back by the DMA itself.
    datadesc->ctrl = LDMA_CH_CTRL_STRUCTTYPE_WRITE
                     | LDMA_CH_CTRL_STRUCTREQ;
    // datadesc->src = datadesc->src;
    datadesc->dst = (volatile void *)&datadesc->src;
  } else {
    datadesc->ctrl = (chain->flags & ~LDMA_CH_CTRL_DONEIEN)
                     | ((len - 1U) << _LDMA_CH_CTRL_XFERCNT_SHIFT);
    datadesc->dst  = data;
  }

  datadesc->link = LDMA_CH_LINK_LINKMODE_ABSOLUTE
                   | LDMA_CH_LINK_LINK
                   | ((uint32_t)cleandesc
                      & _LDMA_CH_LINK_LINKADDR_MASK);

  datadesc->cb = cb;
  datadesc->param = userparam;

  // If no callbacks will be requested at all or a callback has been set now...
  if (!(chain->flags & LDMA_CH_CTRL_DONEIEN) || cb) {
    // ... Then have to trigger an IRQ
    cleandesc->ctrl = LDMA_CH_CTRL_STRUCTTYPE_WRITE
                      | LDMA_CH_CTRL_STRUCTREQ
                      | LDMA_CH_CTRL_DONEIEN;
  } else {
    // ... Otherwise skip IRQ
    cleandesc->ctrl = LDMA_CH_CTRL_STRUCTTYPE_WRITE
                      | LDMA_CH_CTRL_STRUCTREQ;
  }

  dma_log_extreme("Queued descriptor %p cleaner %p prev %p (%08" PRIx32 ")\n",
                  datadesc, cleandesc, olddesc, datadesc->ctrl);

  if (chain->overflow_desc) {
    uint32_t overflow_link;

    overflow_link = LDMA_CH_LINK_LINKMODE_ABSOLUTE
                    | LDMA_CH_LINK_LINK
                    | ((uint32_t)chain->overflow_desc
                       & _LDMA_CH_LINK_LINKADDR_MASK);

    cleandesc->link = overflow_link;

    dma_desc_chain_push_complete(chain, 2);

    // Link the new descriptor after the old tail
    olddesc->link = newlink;
    __DSB();

    if (likely(start)) {
      CORE_DECLARE_IRQ_STATE;

      // Sadly this stuff must be atomic and must complete as soon as possible
      __CORE_ENTER_CRITICAL();

      LDMA->CHDIS = chan_mask;
      __DSB();
      while ((LDMA->CHSTATUS & chan_mask) != 0) {
        // polling
      }

      LDMA->CHDONE_CLR = chan_mask;
      __DSB();

      // If the current is an overflow descriptor, start the new one
      if ((channel->CTRL & OVERFLOW_DESC_MASK) == OVERFLOW_DESC_ID) {
        channel->LINK = LDMA_CH_LINK_LINKMODE_ABSOLUTE
                        | LDMA_CH_LINK_LINK
                        | ((uint32_t)&chain->descriptors[__atomic_load(&chain->head, memory_order_acquire)]
                           & _LDMA_CH_LINK_LINKADDR_MASK);
        __DSB();
        LDMA->LINKLOAD = chan_mask;
        __DSB();

        __CORE_EXIT_CRITICAL();

        return true;
      }

      // Otherwise continue the overflow descriptor
      LDMA->CHEN = chan_mask;
      __DSB();

      __CORE_EXIT_CRITICAL();
    }

    return true;
  }

  cleandesc->link = 0;

  dma_desc_chain_push_complete(chain, 2);

  // Link the new descriptor after the old tail
  olddesc->link = newlink;
  __DSB();

  // It might be possible that it was already too late, the DMA already loaded
  // the descriptor or even already have finished it. In this case changing
  // memory won't do anything, need to modify the LINK register directly.
  currlink = channel->LINK;
  if (likely(!currlink)) {
    channel->LINK = newlink;
    __DSB();

    olddesc->link = 0;

    // the DMA might still be running or not
    // if not, going to start it below if it was requested
  }

  // Now start the transfer, if it was requested
  if (likely(start)) {
    if (likely((LDMA->CHSTATUS & chan_mask) == 0)) {
      LDMA->CHDONE_CLR = chan_mask;
      __DSB();
      LDMA->LINKLOAD = chan_mask;
      __DSB();

      dma_log_extreme("DMA was force-started\n");
    } else {
      dma_log_extreme("DMA did not stop yet, good\n");
    }
  }

// cppcheck-suppress duplicateBranch
// NOLINTNEXTLINE(bugprone-branch-clone)
  if (likely(currlink)) {
    dma_log_extreme("Seen a valid link of %08" PRIx32 "\n", currlink);
  } else {
    dma_log_extreme("DMA was force-linked\n");
  }

  return true;
}

bool dma_deinit_channel(unsigned int channel)
{
  if (channel >= DMA_CHAN_COUNT) {
    return false;
  }

  uint32_t chan_mask = (1U << channel);

  sl_hal_ldma_disable_interrupts(LDMA, chan_mask);

  LDMA->CHDIS = chan_mask;
  __DSB();
  while ((LDMA->CHSTATUS & chan_mask) != 0) {
    // polling
  }

  sl_hal_ldma_clear_interrupts(LDMA, chan_mask);

  #if defined(DMA_DRIVER_STANDALONE)
  if (!dma_unregister_callback(channel)) {
    return false;
  }
#else
  if (DMADRV_SetCallback(channel, NULL, NULL) != ECODE_EMDRV_DMADRV_OK) {
    return false;
  }
#endif

  return true;
}

/** @} (end addtogroup dma_driver) */
