/***************************************************************************//**
 * @file lqueue.c
 * @brief Optimized lockless queue
 *******************************************************************************
 * # License
 * <b>Copyright 2020 Silicon Laboratories Inc. www.silabs.com</b>
 *******************************************************************************
 *
 * SPDX-License-Identifier: LicenseRef-MSLA AND MIT
 *
 * The licensor of this software is Silicon Laboratories Inc. Your use of this
 * software is governed by the terms of Silicon Labs Master Software License
 * Agreement (MSLA) available at
 * www.silabs.com/about-us/legal/master-software-license-agreement. This
 * software is distributed to you in Source Code format and is governed by the
 * sections of the MSLA applicable to Source Code.
 *
 ******************************************************************************/

#include "lqueue.h"
#include "system.h"

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

/*
 * Index rings implement NCQ (Figure 5), with the pointer indirection from
 * Figure 4, in Ruslan Nikolaev, DISC 2019:
 * https://doi.org/10.4230/LIPIcs.DISC.2019.28
 *
 * An entry contains a generation in its high bits and an index in its low
 * bits. Publishing both with one CAS lets any producer help advance tail.
 * Consumers only advance head: there is no slot-clearing step to wait for.
 *
 * Indexes are XORed with their ring position so an all-zero free ring holds
 * indexes 0..cap-1. This also supports the static declaration initializer.
 *
 * Adapted from lfring_naive.h, Copyright (c) 2019 Ruslan Nikolaev.
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies
 * of the Software, and to permit persons to whom the Software is furnished to do
 * so, subject to the following conditions:
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */

#define LQUEUE_NO_INDEX UINT32_MAX

static bool lqueue_valid(const lqueue_base_type_t *q)
{
  return q && q->members && q->cap != 0U
         && q->cap <= UINT32_MAX / 2U
         && (q->cap & (q->cap - 1U)) == 0U;
}

static atomic_uint *lqueue_entry(lqueue_base_type_t *q, bool free_ring,
                                 uint32_t position)
{
  lqueue_slot_t *slot = &q->members[position & (q->cap - 1U)];

  return free_ring ? &slot->free_index : &slot->ready_index;
}

static bool lqueue_index_empty(lqueue_base_type_t *q, bool free_ring)
{
  lqueue_index_ring_t *ring = free_ring ? &q->free : &q->ready;
  uint32_t mask = q->cap - 1U;

  for (;; ) {
    uint32_t head = __atomic_load(&ring->head, memory_order_acquire);
    uint32_t entry = __atomic_load(lqueue_entry(q, free_ring, head),
                                   memory_order_acquire);
    uint32_t cycle = entry & ~mask;
    uint32_t head_cycle = head & ~mask;

    if (cycle == head_cycle) {
      return false;
    }
    if ((uint32_t)(cycle + q->cap) == head_cycle) {
      return true;
    }
    /* This position has already been recycled; reload the stale head. */
  }
}

static uint32_t lqueue_index_pop(lqueue_base_type_t *q, bool free_ring)
{
  lqueue_index_ring_t *ring = free_ring ? &q->free : &q->ready;
  uint32_t mask = q->cap - 1U;

  for (;; ) {
    uint32_t head = __atomic_load(&ring->head, memory_order_acquire);
    uint32_t entry = __atomic_load(lqueue_entry(q, free_ring, head),
                                   memory_order_acquire);
    uint32_t cycle = entry & ~mask;
    uint32_t head_cycle = head & ~mask;

    if (cycle != head_cycle) {
      if ((uint32_t)(cycle + q->cap) == head_cycle) {
        return LQUEUE_NO_INDEX;
      }
      continue;
    }

    if (__atomic_compare_exchange(&ring->head, &head, head + 1U, false,
                                  memory_order_acq_rel, memory_order_acquire)) {
      return (entry ^ head) & mask;
    }
  }
}

/* The caller owns an index outside this ring, so insertion cannot overfill it. */
static void lqueue_index_push(lqueue_base_type_t *q, bool free_ring, uint32_t index)
{
  lqueue_index_ring_t *ring = free_ring ? &q->free : &q->ready;
  uint32_t mask = q->cap - 1U;

  for (;; ) {
    uint32_t tail = __atomic_load(&ring->tail, memory_order_acquire);
    atomic_uint *position = lqueue_entry(q, free_ring, tail);
    uint32_t entry = __atomic_load(position, memory_order_acquire);
    uint32_t cycle = entry & ~mask;
    uint32_t tail_cycle = tail & ~mask;

    if (cycle == tail_cycle) {
      /* Publication is complete, even if its producer was interrupted. */
      (void)__atomic_compare_exchange(&ring->tail, &tail, tail + 1U, false,
                                      memory_order_acq_rel, memory_order_acquire);
      continue;
    }
    if ((uint32_t)(cycle + q->cap) != tail_cycle) {
      continue;
    }

    uint32_t published = tail_cycle | ((index ^ tail) & mask);

    if (__atomic_compare_exchange(position, &entry, published, false,
                                  memory_order_acq_rel, memory_order_acquire)) {
      /* Only a hint: later callers can perform this update on our behalf. */
      (void)__atomic_compare_exchange(&ring->tail, &tail, tail + 1U, false,
                                      memory_order_acq_rel, memory_order_acquire);
      return;
    }
  }
}

bool lqueue_init(void *queue)
{
  lqueue_base_type_t *q = queue;

  if (unlikely(!lqueue_valid(q))) {
    printf("%s: Called with invalid parameters.\n", __func__);
    return false;
  }

  for (uint32_t i = 0; i < q->cap; i++) {
    __atomic_store(&q->members[i].free_index, 0U, memory_order_relaxed);
    __atomic_store(&q->members[i].ready_index, 0U, memory_order_relaxed);
    q->members[i].value = NULL;
  }
  __atomic_store(&q->free.head, 0U, memory_order_relaxed);
  __atomic_store(&q->free.tail, q->cap, memory_order_relaxed);
  __atomic_store(&q->ready.head, q->cap, memory_order_relaxed);
  __atomic_store(&q->ready.tail, q->cap, memory_order_relaxed);
  return true;
}

bool lqueue_push(void *queue, void *elem, bool blocking)
{
  lqueue_base_type_t *q = queue;

  if (unlikely(!lqueue_valid(q) || !elem)) {
    printf("%s: Called with invalid parameters.\n", __func__);
    return false;
  }

  uint32_t index;

  do {
    index = lqueue_index_pop(q, true);
    if (index == LQUEUE_NO_INDEX && !blocking) {
      return false;
    }
  } while (index == LQUEUE_NO_INDEX);

  q->members[index].value = elem;
  lqueue_index_push(q, false, index);
  return true;
}

bool lqueue_full(void *queue)
{
  lqueue_base_type_t *q = queue;

  if (unlikely(!lqueue_valid(q))) {
    printf("%s: Called with invalid parameters.\n", __func__);
    return false;
  }

  return lqueue_index_empty(q, true);
}

void *lqueue_pop(void *queue, bool blocking)
{
  lqueue_base_type_t *q = queue;

  if (unlikely(!lqueue_valid(q))) {
    printf("%s: Called with invalid parameters.\n", __func__);
    return NULL;
  }

  uint32_t index;

  do {
    index = lqueue_index_pop(q, false);
    if (index == LQUEUE_NO_INDEX && !blocking) {
      return NULL;
    }
  } while (index == LQUEUE_NO_INDEX);

  void *value = q->members[index].value;

  /* Reading the pointer precedes handing its data slot to another producer. */
  lqueue_index_push(q, true, index);
  return value;
}

bool lqueue_empty(void *queue)
{
  lqueue_base_type_t *q = queue;

  if (unlikely(!lqueue_valid(q))) {
    printf("%s: Called with invalid parameters.\n", __func__);
    return false;
  }

  return lqueue_index_empty(q, false);
}

void lqueue_discard(void *queue)
{
  /* Like initialization, discard requires all queue users to be stopped. */
  (void)lqueue_init(queue);
}
