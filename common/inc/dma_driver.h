/***************************************************************************//**
 * @file dma_driver.h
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

#ifndef DMA_DRIVER__H
#define DMA_DRIVER__H

//#define DMA_DRIVER_STANDALONE

#include "system.h"

#include <sl_compiler.h>

#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdatomic.h>

/***************************************************************************//**
 * @addtogroup dma_driver DMA driver
 * @{
 ******************************************************************************/

/** @brief Fail-safe default to an invalid DMA channel */
#define DMA_CHANNEL_NONE                    0xFFFFFFFFU

/** @brief The maximum number of units the DMA can transfer in a single descriptor */
#define DMA_DESCRIPTOR_MAX_COUNT            2048U

/** @brief Indicates that no valid TX level is cached */
#define DMA_TX_LEVEL_INVALID                UINT16_MAX

/***************************************************************************//**
 * @brief
 *  Transfer completion callback function
 *
 * @details
 *  The callback function is called when a transfer is complete.
 *
 * @param[in] channel
 *  The DMA channel number.
 *
 * @param[in] param
 *  Optional user parameter supplied on DMA invocation.
 *
 * @note
 *  Callbacks run in ISR contexts, users shall refrain from calling blocking,
 *  memory allocation and non-ISR-safe RTOS API functions in their callbacks,
 *  as well as limit their logging activities.
 ******************************************************************************/
typedef void (*dma_callback_t)(unsigned int ch, void *param);

/***************************************************************************//**
 * @brief
 *  In-memory DMA descriptor structure
 *
 * @details
 *  This structure defines the element of descriptor chains, and describes a
 *  DMA transfer and its callback. The first 4 words represent the DMA
 *  peripheral's descriptor registers, and the contents are loaded there upon
 *  a link event.
 ******************************************************************************/
typedef struct __attribute__((__aligned__(4))) dma_descriptor {
  volatile uint32_t ctrl;   ///< LDMA_CHx_CTRL
  volatile const void *src; ///< LDMA_CHx_SRC
  volatile void *dst;       ///< LDMA_CHx_DST
  volatile uint32_t link;   ///< LDMA_CHx_LINK
  dma_callback_t cb;        ///< Callback to call upon completion
  void *param;              ///< Parameter to pass to the callback
                            ///< (reused to point to the end of the overflow descriptor)
} dma_descriptor_t;

/***************************************************************************//**
 * @brief
 *  Descriptor chain
 *
 * @details
 *  This structure defines a circular buffer to store a chain of descriptors,
 *  and is associated to a single DMA channel specified in the 'channel' field
 *  which was configured according to the value of the 'flags' field.
 *  The descriptors themselves are not contained here but are "appended" later
 *  in an union.
 *
 * @note
 *  The size of the base type must be aligned to 4, without any padding in between.
 ******************************************************************************/
typedef struct dma_desc_chain_base_type {
  atomic_uint count;                     ///< Number of pending(TX) or available(RX) descriptors on the chain
  atomic_ushort head;                    ///< Points to the first descriptor on the chain
  atomic_ushort tail;                    ///< Points to the last descriptor on the chain
  uint16_t size;                         ///< Total number of descriptors on this chain
  uint16_t channel;                      ///< DMA channel this descriptor is associated with
  uint16_t tx_level;                     ///< Cached number of transfer units available to a TX channel
  bool is_transmit;                      ///< Indicates that this is a TX chain
  bool tx_level_monitoring;              ///< Enables sampling the TX level when submitting data
  uint32_t tx_src_stride;                ///< Source address increment in bytes per TX transfer
  uint32_t flags;                        ///< DMA channel configuration (LDMA_CHx_CTRL)
  void *saved_address;                   ///< Saved source/destination address to be restored later
  const dma_descriptor_t *overflow_desc; ///< Overflow descriptor for continuous RX mode
  dma_descriptor_t descriptors[];        ///< Dummy pointer to the descriptors
} dma_desc_chain_base_type_t;

// NOLINTBEGIN(bugprone-macro-parentheses)
/***************************************************************************//**
 * @brief
 *  Defines a descriptor chain
 *
 * @param[in]  name        Name of the descriptor chain to define
 * @param[in]  capacity    Maximum elements the queue can hold.
 *                         Must be at least 4 and power of 2.
 *
 * @details
 *   This helper macro defines a descriptor chain either top-level or be inside
 *   a structure. The chain must be initialized later by the
 *   @ref DMA_DESCRIPTOR_CHAIN_INIT(name) helper macro.
 *
 * @note
 *   struct my_struct {
 *     ...
 *     DEFINE_DMA_DESCRIPTOR_CHAIN(my_chain, 8);
 *     ...
 *   }
 *
 *   struct my_struct *p;
 *   ...
 *   DMA_DESCRIPTOR_CHAIN_INIT(p->my_chain);
 ******************************************************************************/
#define DEFINE_DMA_DESCRIPTOR_CHAIN(name, capacity)                   \
  union dma_desc_chain_ ## name {                                     \
    dma_desc_chain_base_type_t base;                                  \
    struct {                                                          \
      uint32_t reserved[sizeof(dma_desc_chain_base_type_t)            \
                        / sizeof(uint32_t)];                          \
      dma_descriptor_t descriptors[(capacity) * 2U];                  \
    };                                                                \
  } name;                                                             \
  _Static_assert((capacity) >= 4, "The capacity must be at least 4"); \
  _Static_assert(((capacity) & ((capacity) - 1U)) == 0U, "The capacity must be a power-of-two")
// NOLINTEND(bugprone-macro-parentheses)

/***************************************************************************//**
 * @brief
 *  Descriptor chain initializer (run-time)
 *
 * @param[in]  name        Name of the descriptor chain to initialize
 *
 * @details
 *  This helper macro initializes a descriptor chain allocated by the
 *  @ref DEFINE_DMA_DESCRIPTOR_CHAIN(name, capacity) helper macro dynamically
 *  in run-time.
 ******************************************************************************/
#define DMA_DESCRIPTOR_CHAIN_INIT(name)                       \
  do {                                                        \
    (name).base.head = 2;                                     \
    (name).base.tail = 1;                                     \
    (name).base.count = 0;                                    \
    (name).base.tx_level = DMA_TX_LEVEL_INVALID;              \
    (name).base.is_transmit = false;                          \
    (name).base.tx_level_monitoring = false;                  \
    (name).base.tx_src_stride = 0;                            \
    (name).base.size = (sizeof(name)                          \
                        - sizeof(dma_desc_chain_base_type_t)) \
                       / sizeof(dma_descriptor_t);            \
    (name).base.overflow_desc = NULL;                         \
  } while (0)

/***************************************************************************//**
 * @brief
 *  Descriptor chain initializer (compile-time)
 *
 * @param[in]  name        Name of the descriptor chain to initialize
 *
 * @details
 *  This helper macro initializes a descriptor chain allocated by the
 *  @ref DECLARE_DMA_DESCRIPTOR_CHAIN(name, capacity) helper macro statically
 *  in compile-time.
 ******************************************************************************/
#define DMA_DESCRIPTOR_CHAIN_INITIALIZER(name)          \
  {                                                     \
    .base.head = 2,                                     \
    .base.tail = 1,                                     \
    .base.count = 0,                                    \
    .base.tx_level = DMA_TX_LEVEL_INVALID,              \
    .base.is_transmit = false,                          \
    .base.tx_level_monitoring = false,                  \
    .base.tx_src_stride = 0,                            \
    .base.size = (sizeof(union dma_desc_chain_ ## name) \
                  - sizeof(dma_desc_chain_base_type_t)) \
                 / sizeof(dma_descriptor_t),            \
    .base.overflow_desc = NULL,                         \
  }

// NOLINTBEGIN(bugprone-macro-parentheses)
/***************************************************************************//**
 * @brief
 *  Defines and initializes a descriptor chain
 *
 * @param[in]  name        Name of the descriptor chain to define
 * @param[in]  capacity    Maximum elements the queue can hold.
 *                         Must be at least 4 and power of 2.
 *
 * @details
 *   This helper macro defines and initializes a descriptor chain defined in the
 *   top-level scope. To put the chain into a structure, the
 *   @ref DEFINE_DMA_DESCRIPTOR_CHAIN(name, capacity) helper macro shall be
 *   used instead.
 *
 * @note
 *   static DECLARE_DMA_DESCRIPTOR_CHAIN(my_chain, 8);
 ******************************************************************************/
#define DECLARE_DMA_DESCRIPTOR_CHAIN(name, capacity)                  \
  union dma_desc_chain_ ## name {                                     \
    dma_desc_chain_base_type_t base;                                  \
    struct {                                                          \
      uint32_t reserved[sizeof(dma_desc_chain_base_type_t)            \
                        / sizeof(uint32_t)];                          \
      dma_descriptor_t descriptors[(capacity) * 2U];                  \
    };                                                                \
  } name = DMA_DESCRIPTOR_CHAIN_INITIALIZER(name);                    \
  _Static_assert((capacity) >= 4, "The capacity must be at least 4"); \
  _Static_assert(((capacity) & ((capacity) - 1U)) == 0U, "The capacity must be a power-of-two")
// NOLINTEND(bugprone-macro-parentheses)

/***************************************************************************//**
 * @brief
 *  Scatter-Gather structure for passing DMA transfers
 *
 * @details
 *   Defines actual DMA transfers which could be placed on a descriptor chain.
 ******************************************************************************/
typedef struct dma_sg_entry {
  const void *data;  ///< Source(TX) or destination(RX) address of transfer
  unsigned int len;  ///< Number of @e entries to transfer
  dma_callback_t cb; ///< Callback to call if this entry is completed
  void *param;       ///< Parameter to pass to the callback
} dma_sg_entry_t;

#if defined(DMA_DRIVER_STANDALONE)

/***************************************************************************//**
 * @brief
 *  Initialize the DMA driver
 *
 * @note
 *   Required only if the DMA driver has been compiled as a standalone driver,
 *   and does not depend on the DMADRV of the GSDK.
 *
 *   There can be only one DMA IRQ handler defined, which is already included
 *   in the DMADRV driver. So in case that driver is already included in the
 *   project due to some dependency (IOSTREAM, UARTDRV, ...), the callback
 *   handling of the DMADRV shall be used instead of the custom functions
 *   defined in this driver.
 ******************************************************************************/
void dma_driver_init(void);

/***************************************************************************//**
 * @brief
 *  Register a DMA callback for a channel
 *
 * @param[in]  ch          The channel to register a callback for
 * @param[in]  callback    The callback to register
 * @param[in]  param       The parameter to pass to the callback
 *
 * @returns
 *   True if successful
 *
 * @note
 *   The channel parameter is assumed to be a valid channel index of a pre-allocated
 *   channel, either provided by DMADRV_AllocateChannel() or registered as reserved
 *   by DMADRV_AllocateChannelById().
 ******************************************************************************/
bool dma_register_callback(unsigned int ch, dma_callback_t callback, void *param);

/***************************************************************************//**
 * @brief
 *  Unregister a DMA callback from a channel
 *
 * @param[in]  ch          The channel to unregister a callback from
 *
 * @returns
 *   True if successful
 *
 * @note
 *   The channel parameter is assumed to be a valid channel index of a pre-allocated
 *   channel, either provided by DMADRV_AllocateChannel() or registered as reserved
 *   by DMADRV_AllocateChannelById().
 ******************************************************************************/
bool dma_unregister_callback(unsigned int ch);

#endif

/***************************************************************************//**
 * @brief
 *  Complete the initialization of a TX chain
 *
 * @param[in]  chain       The chain to initialize
 * @param[in]  channel     The channel to associate the chain with
 * @param[in]  dst         Fixed destination address to transfer to
 * @param[in]  per         Peripheral request line of the DMA
 * @param[in]  flags       Partial "constant" configuration of the given chain
 *
 * @details
 *   The destination address should contain an address of a TX FIFO in general,
 *   like (void *)&USART0->TXDOUBLE.
 *
 * @returns
 *  Result of the operation
 *
 *   The peripheral request line shall contain a value defined by the LDMA
 *   peripheral, like ldmaPeripheralSignal_USART0_TXBL.
 *
 *   The flags define a partial "constant" configuration of the given chain and
 *   consists of the configuration of the various flags of LDMA_CHx_CTRL.
 *   The meaningful flags in this context are:
 *    - LDMA_CH_CTRL_IGNORESREQ
 *    - LDMA_CH_CTRL_SIZE_*
 *    - LDMA_CH_CTRL_SRCINC_*
 *    - LDMA_CH_CTRL_BLOCKSIZE_*
 *    - LDMA_CH_CTRL_BYTESWAP
 *    - LDMA_CH_CTRL_DONEIEN
 *
 * @note
 *   The LDMA_CH_CTRL_DONEIEN flags shall only be given if the use of callbacks
 *   in the descriptor chain is intended. In either case, if a callback is set,
 *   it will be called. The difference is when @b no callbacks are set at at all.
 *
 *   If this flag @b is specified, then the "internal" completion interrupts are
 *   suppressed until a descriptor with a callback is completed, supposedly to
 *   handle the descriptors in a group or to reduce the interrupt pressure. So
 *   if there are no callbacks at all, the "internal" completion interrupts are
 *   suppressed until the whole chain completes - which might be too late.
 *
 *   If this flag is @b not specified, then the "internal" completion interrupts
 *   will happen after every descriptor, even if no callbacks are set.
 *
 * @note
 *   The channel parameter is assumed to be a valid channel index of a pre-allocated
 *   channel, either provided by DMADRV_AllocateChannel() or registered as reserved
 *   by DMADRV_AllocateChannelById().
 *
 * @note
 *   To release the channel after the chain is initialized, call @ref dma_deinit_channel().
 ******************************************************************************/
bool dma_chain_init_tx(void *chain, unsigned int channel, void *dst, uint32_t per, uint32_t flags);

/***************************************************************************//**
 * @brief
 *  Submit a transmission request to a TX chain
 *
 * @param[in]  chain       The chain to submit a transfer for
 * @param[in]  sg_list     Scatter-Gather list containing the fragments of the transfer
 * @param[in]  sg_count    Number of entries of sg_list
 * @param[in]  start       Start the transfer immediately
 * @param[in]  block       Block until there is enough room on the chain
 *
 * @returns
 *   True if successful
 *
 * @details
 *   For example, let's assume that some transfer to some peripheral requires
 *   the data to be prefixed by some command. Usually the prefix and the data
 *   are memcpy()'d into a temporary buffer, which is then transferred to the
 *   peripheral by the DMA. This not only wastes resources (memory, CPU time),
 *   but might fail if the temporary buffer is accidentally created on the
 *   stack.
 *   Instead the prefix and the data could be transferred from their original
 *   places by specifying them as a list of fragments, giving the fragments'
 *   source address and length.
 *
 * @note
 *   Only a complete fragment list will be emplaced on the chain, if there's
 *   enough room. If blocking is enabled, then the function will not return
 *   until the complete fragment list is be emplaced on the chain.
 *
 *   If several channels are meant to be transmitted in sync (like stereo
 *   audio channels), then do not set the start flag, but use the
 *   @ref dma_start_chains(count, ...) function instead.
 *
 * @note This is not a concurrency-safe operation, and assumes one producer
 *   and one consumer per chain. All submit/start/stop/wait operations
 *   shall be serialized by the callers with explicit locking,
 *   if concurrency-safety is a must.
 ******************************************************************************/
bool dma_transmit(void *chain, const dma_sg_entry_t *sg_list, unsigned int sg_count, bool start, bool block);

/***************************************************************************//**
 * @brief
 *  Enable or disable TX level monitoring
 *
 * @param[in] chain        The TX chain to configure
 * @param[in] enable       Enable TX level sampling during @ref dma_transmit()
 *
 * @returns
 *   True if the chain is a valid TX chain.
 *
 * @note
 *   Enabling monitoring immediately attempts to populate the cache. If the
 *   asynchronous DMA state cannot be sampled coherently, the cache remains
 *   invalid until a subsequent transmission refreshes it.
 ******************************************************************************/
bool dma_chain_set_tx_monitoring(void *chain, bool enable);

/***************************************************************************//**
 * @brief
 *  Get the cached number of transfer units available to a TX channel
 *
 * @param[in]  chain       The TX chain to query
 * @param[out] level       Cached number of transfer units available to the DMA
 *
 * @returns
 *   True if a valid cached TX level is available.
 *
 * @note
 *   The cache is sampled by @ref dma_transmit() after submitting descriptors.
 *   This function does not sample the asynchronous DMA channel and returns
 *   false while TX level monitoring is disabled.
 ******************************************************************************/
bool dma_chain_get_tx_level(const void *chain, uint16_t *level);

/***************************************************************************//**
 * @brief
 *  Complete the initialization of an RX chain
 *
 * @param[in]  chain       The chain to initialize
 * @param[in]  channel     The channel to associate the chain with
 * @param[in]  src         Fixed source address to transfer from
 * @param[in]  per         Peripheral request line of the DMA
 * @param[in]  flags       Partial "constant" configuration of the given chain
 *
 * @returns
 *  Result of the operation
 *
 * @details
 *   The source address should contain an address of an RX FIFO in general,
 *   like (void *)&USART0->RXDOUBLE.
 *
 *   The peripheral request line shall contain a value defined by the LDMA
 *   peripheral, like ldmaPeripheralSignal_USART0_RXDATAV.
 *
 *   The flags define a partial "constant" configuration of the given chain and
 *   consists of the configuration of the various flags of LDMA_CHx_CTRL.
 *   The meaningful flags in this context are:
 *    - LDMA_CH_CTRL_IGNORESREQ
 *    - LDMA_CH_CTRL_SIZE_*
 *    - LDMA_CH_CTRL_DSTINC_*
 *    - LDMA_CH_CTRL_BLOCKSIZE_*
 *    - LDMA_CH_CTRL_BYTESWAP
 *    - LDMA_CH_CTRL_DONEIEN
 *
 * @note
 *   The LDMA_CH_CTRL_DONEIEN flags shall only be given if the use of callbacks
 *   in the descriptor chain is intended. In either case, if a callback is set,
 *   it will be called. The difference is when @b no callbacks are set at at all.
 *
 *   If this flag @b is specified, then the "internal" completion interrupts are
 *   suppressed until a descriptor with a callback is completed, supposedly to
 *   handle the descriptors in a group or to reduce the interrupt pressure. So
 *   if there are no callbacks at all, the "internal" completion interrupts are
 *   suppressed until the whole chain completes - which might be too late.
 *
 *   If this flag @b is @b not specified, then the "internal" completion interrupts
 *   will happen after every descriptor, even if no callbacks are set.
 *
 * @note
 *   The channel parameter is assumed to be a valid channel index of a pre-allocated
 *   channel, either provided by DMADRV_AllocateChannel() or registered as reserved
 *   by DMADRV_AllocateChannelById().
 *
 * @note
 *   To release the channel after the chain is initialized, call @ref dma_deinit_channel().
 ******************************************************************************/
bool dma_chain_init_rx(void *chain, unsigned int channel, void *src, uint32_t per, uint32_t flags);

/***************************************************************************//**
 * @brief
 *  Initialize overflow descriptor for continuous TX mode
 *
 * @param[in]  overflow_desc  The descriptor to initialize
 * @param[in]  dst            Fixed destination address to transfer to
 * @param[in]  flags          Partial "constant" configuration of the given chain
 * @param[in]  overflow_len   Length of overflow buffer in units
 *
 * @details
 *   The destination address should contain an address of a TX FIFO in general,
 *   like (void *)&USART0->TXDOUBLE.
 *
 *   The flags define a partial "constant" configuration of the given chain and
 *   consists of the configuration of the various flags of LDMA_CHx_CTRL.
 *   The meaningful flags in this context are:
 *    - LDMA_CH_CTRL_IGNORESREQ
 *    - LDMA_CH_CTRL_SIZE_*
 *    - LDMA_CH_CTRL_BLOCKSIZE_*
 *    - LDMA_CH_CTRL_BYTESWAP
 ******************************************************************************/
bool dma_init_overflow_tx(dma_descriptor_t *overflow_desc, void *dst,
                          uint32_t flags, unsigned int overflow_len);

/***************************************************************************//**
 * @brief
 *  Initialize overflow descriptor for continuous RX mode
 *
 * @param[in]  overflow_desc  The descriptor to initialize
 * @param[in]  src            Fixed source address to transfer from
 * @param[in]  flags          Partial "constant" configuration of the given chain
 * @param[in]  overflow_len   Length of overflow buffer in units
 *
 * @details
 *   The source address should contain an address of an RX FIFO in general,
 *   like (void *)&USART0->RXDOUBLE.
 *
 *   The flags define a partial "constant" configuration of the given chain and
 *   consists of the configuration of the various flags of LDMA_CHx_CTRL.
 *   The meaningful flags in this context are:
 *    - LDMA_CH_CTRL_IGNORESREQ
 *    - LDMA_CH_CTRL_SIZE_*
 *    - LDMA_CH_CTRL_BLOCKSIZE_*
 *    - LDMA_CH_CTRL_BYTESWAP
 ******************************************************************************/
bool dma_init_overflow_rx(dma_descriptor_t *overflow_desc, const void *src,
                          uint32_t flags, unsigned int overflow_len);

/***************************************************************************//**
 * @brief
 *  Complete the initialization of a TX chain in continuous TX mode
 *
 * @param[in]  chain          The chain to initialize
 * @param[in]  channel        The channel to associate the chain with
 * @param[in]  dst            Fixed destination address to transfer to
 * @param[in]  per            Peripheral request line of the DMA
 * @param[in]  flags          Partial "constant" configuration of the given chain
 * @param[in]  overflow_desc  Source of data in case of the channel is stopped
 *
 * @returns
 *  Result of the operation
 *
 * @details
 *   The destination address should contain an address of a TX FIFO in general,
 *   like (void *)&USART0->TXDOUBLE.
 *
 *   The peripheral request line shall contain a value defined by the LDMA
 *   peripheral, like ldmaPeripheralSignal_USART0_TXBL.
 *
 *   The flags define a partial "constant" configuration of the given chain and
 *   consists of the configuration of the various flags of LDMA_CHx_CTRL.
 *   The meaningful flags in this context are:
 *    - LDMA_CH_CTRL_IGNORESREQ
 *    - LDMA_CH_CTRL_SIZE_*
 *    - LDMA_CH_CTRL_SRCINC_* except LDMA_CH_CTRL_SRCINC_NONE
 *    - LDMA_CH_CTRL_BLOCKSIZE_*
 *    - LDMA_CH_CTRL_BYTESWAP
 *    - LDMA_CH_CTRL_DONEIEN
 *
 * @note
 *   This function is similar to dma_chain_init_tx(), except it requires an
 *   additional descriptor to be used as an overflow container. The purpose of
 *   this extra descriptor is to avoid a TX underflow condition on the
 *   peripheral even if the normal TX chain is empty or not present yet.
 *
 *   The overflow descriptor shall be set up by calling @ref dma_init_overflow_tx().
 *   The chain is automatically started and never stopped. All excess transfers are
 *   done to the overflow descriptor.
 *
 *   The LDMA_CH_CTRL_DONEIEN flags shall only be given if the use of callbacks
 *   in the descriptor chain is intended. In either case, if a callback is set,
 *   it will be called. The difference is when @b no callbacks are set at at all.
 *
 *   If this flag @b is specified, then the "internal" completion interrupts are
 *   suppressed until a descriptor with a callback is completed, supposedly to
 *   handle the descriptors in a group or to reduce the interrupt pressure. So
 *   if there are no callbacks at all, the "internal" completion interrupts are
 *   suppressed until the whole chain completes - which might be too late.
 *
 *   If this flag is @b not specified, then the "internal" completion interrupts
 *   will happen after every descriptor, even if no callbacks are set.
 *
 *   Unlike @ref dma_chain_init_tx() specifying LDMA_CH_CTRL_SRCINC_NONE is invalid
 *   here as it represents the overflow descriptor.
 *
 * @note
 *   The channel parameter is assumed to be a valid channel index of a pre-allocated
 *   channel, either provided by DMADRV_AllocateChannel() or registered as reserved
 *   by DMADRV_AllocateChannelById().
 *
 * @note
 *   To release the channel after the chain is initialized, call @ref dma_deinit_channel().
 ******************************************************************************/
bool dma_chain_init_tx_continuous(void *chain, unsigned int channel, void *dst, uint32_t per,
                                  uint32_t flags, const dma_descriptor_t *overflow_desc);

/***************************************************************************//**
 * @brief
 *  Complete the initialization of an RX chain in continuous RX mode
 *
 * @param[in]  chain          The chain to initialize
 * @param[in]  channel        The channel to associate the chain with
 * @param[in]  src            Fixed source address to transfer from
 * @param[in]  per            Peripheral request line of the DMA
 * @param[in]  flags          Partial "constant" configuration of the given chain
 * @param[in]  overflow_desc  Destination of data in case of the channel is stopped
 *
 * @returns
 *  Result of the operation
 *
 * @details
 *   The source address should contain an address of an RX FIFO in general,
 *   like (void *)&USART0->RXDOUBLE.
 *
 *   The peripheral request line shall contain a value defined by the LDMA
 *   peripheral, like ldmaPeripheralSignal_USART0_RXDATAV.
 *
 *   The flags define a partial "constant" configuration of the given chain and
 *   consists of the configuration of the various flags of LDMA_CHx_CTRL.
 *   The meaningful flags in this context are:
 *    - LDMA_CH_CTRL_IGNORESREQ
 *    - LDMA_CH_CTRL_SIZE_*
 *    - LDMA_CH_CTRL_DSTINC_* except LDMA_CH_CTRL_DSTINC_NONE
 *    - LDMA_CH_CTRL_BLOCKSIZE_*
 *    - LDMA_CH_CTRL_BYTESWAP
 *    - LDMA_CH_CTRL_DONEIEN
 *
 * @note
 *   This function is similar to dma_chain_init_rx(), except it requires an
 *   additional descriptor to be used as an overflow container. The purpose of
 *   this extra descriptor is to avoid an RX overflow condition on the
 *   peripheral even if the normal RX chain is full or not present yet.
 *
 *   The overflow descriptor shall be set up by calling @ref dma_init_overflow_rx().
 *   The chain is automatically started and never stopped. All excess transfers are
 *   done to the overflow descriptor.
 *
 *   The LDMA_CH_CTRL_DONEIEN flags shall only be given if the use of callbacks
 *   in the descriptor chain is intended. In either case, if a callback is set,
 *   it will be called. The difference is when @b no callbacks are set at at all.
 *
 *   If this flag @b is specified, then the "internal" completion interrupts are
 *   suppressed until a descriptor with a callback is completed, supposedly to
 *   handle the descriptors in a group or to reduce the interrupt pressure. So
 *   if there are no callbacks at all, the "internal" completion interrupts are
 *   suppressed indefinitely - as the chain never completes.
 *
 *   If this flag is @b not specified, then the "internal" completion interrupts
 *   will happen after every descriptor, even if no callbacks are set.
 *
 *   Unlike @ref dma_chain_init_rx() specifying LDMA_CH_CTRL_DSTINC_NONE is invalid
 *   here as it represents the overflow descriptor.
 *
 * @note
 *   The channel parameter is assumed to be a valid channel index of a pre-allocated
 *   channel, either provided by DMADRV_AllocateChannel() or registered as reserved
 *   by DMADRV_AllocateChannelById().
 *
 * @note
 *   To release the channel after the chain is initialized, call @ref dma_deinit_channel().
 ******************************************************************************/
bool dma_chain_init_rx_continuous(void *chain, unsigned int channel, void *src, uint32_t per,
                                  uint32_t flags, const dma_descriptor_t *overflow_desc);

/***************************************************************************//**
 * @brief
 *  Submit a reception request to an RX chain
 *
 * @param[in]  chain       The chain to submit a transfer for
 * @param[in]  data        Address of the buffer to store the received data
 * @param[in]  len         Number of transfer units to receive
 * @param[in]  cb          Callback to call after completion
 * @param[in]  userparam   User parameter to pass to the callback
 * @param[in]  start       Start the transfer immediately
 * @param[in]  block       Block until there is enough room on the chain
 *
 * @returns
 *   True if successful
 *
 * @note
 *   If several channels are meant to be received in sync (like stereo
 *   audio channels), then do not set the start flag, but use the
 *   @ref dma_start_chains(count, ...) function instead.
 *
 * @note This is not a concurrency-safe operation, and assumes one producer
 *   and one consumer per chain. All submit/start/stop/wait operations
 *   shall be serialized by the callers with explicit locking,
 *   if concurrency-safety is a must.
 ******************************************************************************/
bool dma_receive(void *chain, void *data, unsigned int len,
                 dma_callback_t cb, void *userparam,
                 bool start, bool block);

/***************************************************************************//**
 * @brief
 *  Start a single chain
 *
 * @param[in]  chain       The chain to start
 *
 * @returns
 *   True if the channel was started by this call
 *
 * @note This is not a concurrency-safe operation, and assumes one producer
 *   and one consumer per chain. All submit/start/stop/wait operations
 *   shall be serialized by the callers with explicit locking,
 *   if concurrency-safety is a must.
 ******************************************************************************/
bool dma_start_chain(void *chain);

/***************************************************************************//**
 * @brief
 *  Stop a single chain
 *
 * @param[in]  chain       The chain to stop
 *
 * @returns
 *   True if an active queued transfer was stopped by this call
 *
 * @note This is not a concurrency-safe operation, and assumes one producer
 *   and one consumer per chain. All submit/start/stop/wait operations
 *   shall be serialized by the callers with explicit locking,
 *   if concurrency-safety is a must.
 *
 * @note
 *   Callbacks still pending after the transfer is halted are called
 *   synchronously in the caller's context so their resources can be released.
 *   In continuous mode the channel is redirected to its overflow descriptor
 *   and remains active.
 ******************************************************************************/
bool dma_stop_chain(void *chain);

/***************************************************************************//**
 * @brief
 *  Check if a single chain is running
 *
 * @param[in]  chain       The chain to check
 *
 * @returns
 *   True if the channel is running
 ******************************************************************************/
bool dma_poll_chain(void *chain);

/***************************************************************************//**
 * @brief
 *  Wait until all the descriptors of a single chain are completed
 *
 * @param[in]  chain       The chain to flush
 *
 * @returns
 *   `true` when the chain became empty, `false` otherwise.
 ******************************************************************************/
bool dma_flush_chain(void *chain);

/***************************************************************************//**
 * @brief
 *  Check if a given number of descriptors are available on a chain
 *
 * @param[in]  descriptors Number of free descriptors to wait for
 * @param[in]  wait        Wait for free space
 * @param[in]  chain       The chain to wait for
 *
 * @returns
 *   `true` when enough descriptors are available, `false` otherwise.
 *
 * @note This is not a concurrency-safe operation, and assumes one producer
 *   and one consumer per chain. All submit/start/stop/wait operations
 *   shall be serialized by the callers with explicit locking,
 *   if concurrency-safety is a must.
 ******************************************************************************/
bool dma_check_chain(unsigned int descriptors, bool wait, void *chain);

/***************************************************************************//**
 * @brief
 *  Start multiple chains
 *
 * @param[in]  count       Number of chains to start
 * @param[in]  ...         The chains to start
 *
 * @returns
 *   True if all of the chains were started by this call
 *
 * @note This is not a concurrency-safe operation, and assumes one producer
 *   and one consumer per chain. All submit/start/stop/wait operations
 *   shall be serialized by the callers with explicit locking,
 *   if concurrency-safety is a must.
 *
 * @note
 *   Every chain must have at least one enqueued descriptor. A non-continuous
 *   chain's channel must be disabled when this function is called. A
 *   continuous-mode chain's channel must be positioned on its overflow
 *   descriptor.
 *
 * @note
 *   Continuous-mode channels are stopped before their overflow descriptors
 *   are replaced. The first queued descriptor is then loaded for each chain,
 *   and all channels are enabled together.
 ******************************************************************************/
bool dma_start_chains(unsigned int count, ...);

/***************************************************************************//**
 * @brief
 *  Stop multiple chains
 *
 * @param[in]  count       Number of chains to stop
 * @param[in]  ...         The chains to stop
 *
 * @returns
 *   True if all active queued transfers were stopped by this call
 *
 * @note This is not a concurrency-safe operation, and assumes one producer
 *   and one consumer per chain. All submit/start/stop/wait operations
 *   shall be serialized by the callers with explicit locking,
 *   if concurrency-safety is a must.
 *
 * @note
 *   Continuous-mode channels are redirected to their overflow descriptors and
 *   remain active. Callbacks still pending after the transfer is halted are
 *   called synchronously in the caller's context so their resources can be
 *   released.
 ******************************************************************************/
bool dma_stop_chains(unsigned int count, ...);

/***************************************************************************//**
 * @brief
 *  Check if multiple chains are running
 *
 * @param[in]  count       Number of chains to check
 * @param[in]  ...         The chains to check
 *
 * @returns
 *   True if any of the channels is running
 ******************************************************************************/
bool dma_poll_chains(unsigned int count, ...);

/***************************************************************************//**
 * @brief
 *  Wait until all the descriptors of multiple chains are completed
 *
 * @param[in]  count       Number of chains to flush
 * @param[in]  ...         The chains to flush
 *
 * @returns
 *   `true` when all the chains became empty, `false` otherwise.
 ******************************************************************************/
bool dma_flush_chains(unsigned int count, ...);

/***************************************************************************//**
 * @brief
 *  Wait until a given number of descriptors of multiple chains got freed
 *
 * @param[in]  descriptors Number of free descriptors to wait for
 * @param[in]  wait        Wait for free space
 * @param[in]  count       Number of chains to wait for
 * @param[in]  ...         The chains to wait for
 *
 * @returns
 *   `true` when enough descriptors became available on all the chains, `false` otherwise.
 *
 * @note This is not a concurrency-safe operation, and assumes one producer
 *   and one consumer per chain. All submit/start/stop/wait operations
 *   shall be serialized by the callers with explicit locking,
 *   if concurrency-safety is a must.
 ******************************************************************************/
bool dma_check_chains(unsigned int descriptors, bool wait, unsigned int count, ...);

/***************************************************************************//**
 * @brief
 *  Stop a running channel for cleanup purposes
 *
 * @param[in]  channel     Channel to stop
 *
 * @returns
 *   `true` when the channel is valid.
 *
 * @note
 *   To release the channel after the chain is initialized by any of the dma_chain_init_*
 *   functions, call this function.
 ******************************************************************************/
bool dma_deinit_channel(unsigned int channel);

/** @} (end addtogroup dma_driver) */

#endif // DMA_DRIVER__H
