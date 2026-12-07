/***************************************************************************//**
 * @file lqueue.h
 * @brief Optimized lockless queue
 *******************************************************************************
 * # License
 * <b>Copyright 2020 Silicon Laboratories Inc. www.silabs.com</b>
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

#ifndef LQUEUE__H
#define LQUEUE__H

#include <stdbool.h>
#include <stdint.h>
#include <stdatomic.h>

#if defined(__cplusplus)
extern "C" {
#endif

/**
 * @addtogroup LQUEUE Optimized Lockless Queue
 * @{
 */

/**
 * The members of the queue are stored in an array with a given capacity
 * being a power of 2. Any pointer can be stored except NULL, but keeping
 * them alive is the responsibility of the caller.
 * Both main/ISR and task/ISR producers and consumers can make progress when
 * another operation is preempted. No interrupt masking or heap is used.
 * Individual calls can retry under contention: this queue is lock-free, not
 * wait-free. Blocking mode additionally waits for a free slot or published data.
 *
 * Generation arithmetic supports counter rollover. An operation must not stay
 * suspended across 2^32 advances of either ring position it has sampled.
 * Initialization and discard require exclusive access. Initialized queues
 * contain a pointer to their own storage and must not be copied or moved.
 *
 * For the best practice in embedded systems, use a fixed-size array:
 *
 * #define MY_SIZE    128
 *
 * struct my_type {
 *   ...
 * };
 *
 * static struct my_type my_data[MY_SIZE];
 * static DECLARE_LQUEUE(my_queue_free, MY_SIZE);
 * static DECLARE_LQUEUE(my_queue_used, MY_SIZE);
 *
 * // - add all slots to the freelist
 * for (unsigned int i = 0; i < MY_SIZE; i++)
 * {
 *   lqueue_push(&my_queue_free, &my_data[i], false);
 * }
 *
 * // - producer, take from freelist, add to usedlist
 * struct my_type *data = lqueue_pop(&my_queue_free, false);
 * ...
 * lqueue_push(&my_queue_used, data, false);
 *
 * // - consumer, take from usedlist, add to freelist
 * struct my_type *data = lqueue_pop(&my_queue_used, false);
 * ...
 * lqueue_push(&my_queue_free, data, false);
 *
 * // - queue as struct member
 * struct my_things {
 *   ...
 *   DEFINE_LQUEUE(my_queue, MY_SIZE);
 *   ...
 * }
 *
 * void my_things_init(struct my_things *m)
 * {
 *   ...
 *   LQUEUE_INIT(m->my_queue);
 *   ...
 * }
 *
 * void my_things_add_to_queue(struct my_things *m, void *data)
 * {
 *   ...
 *   lqueue_push(&m->my_queue, data, true);
 *   ...
 * }
 */

/** Retained for callers using the queue's pointer atomic type. */
typedef _Atomic (void *) atomic_void_ptr_t;

/** Positions in a ring of generation-tagged data-slot indexes. */
typedef struct lqueue_index_ring {
  atomic_uint head;
  atomic_uint tail;
} lqueue_index_ring_t;

/** One reusable pointer slot and the two index-ring entries at this position. */
typedef struct lqueue_slot {
  atomic_uint free_index;
  atomic_uint ready_index;
  void *value;
} lqueue_slot_t;

/** Queue header; backing slots belong to its enclosing declaration. */
typedef struct lqueue_base_type {
  lqueue_index_ring_t free;
  lqueue_index_ring_t ready;
  uint32_t cap;
  lqueue_slot_t *members;
} lqueue_base_type_t;

_Static_assert(sizeof(unsigned int) == sizeof(uint32_t)
               && ATOMIC_INT_LOCK_FREE == 2,
               "LQUEUE requires native lock-free 32-bit unsigned atomics");

/** Number of data slots in a queue declaration. */
#define LQUEUE_CAPACITY(name) (sizeof((name).members) / sizeof((name).members[0]))

/** Static initializer; a declared queue is immediately usable. */
#define LQUEUE_TYPE_INITIALIZER(name)        \
  {                                          \
    .base = {                                \
      .free = { 0U, LQUEUE_CAPACITY(name) }, \
      .ready = { LQUEUE_CAPACITY(name),      \
                 LQUEUE_CAPACITY(name) },    \
      .cap = LQUEUE_CAPACITY(name),          \
      .members = (name).members,             \
    },                                       \
  }

#define LQUEUE_STORAGE(name, capacity) \
  struct lqueue_type_ ## name {        \
    lqueue_base_type_t base;           \
    lqueue_slot_t members[(capacity)]; \
  } name

#define LQUEUE_CHECK_CAPACITY(capacity)                             \
  _Static_assert(((capacity) != 0U)                                 \
                 && ((capacity) <= UINT32_MAX / 2U)                 \
                 && (((capacity) & ((capacity) - 1U)) == 0U),       \
                 "LQUEUE capacity must be a non-zero power of two " \
                 "below 2^31")

/**
 * @brief Declare a statically initialized queue in local or global scope.
 * @param name Name of the queue.
 * @param capacity Number of data slots; a non-zero power of two below 2^31.
 * @note Do not copy or move the initialized queue: its header points to its slots.
 */
#define DECLARE_LQUEUE(name, capacity)                            \
  LQUEUE_STORAGE(name, capacity) = LQUEUE_TYPE_INITIALIZER(name); \
  LQUEUE_CHECK_CAPACITY(capacity)

/**
 * @brief Define queue storage inside an aggregate.
 * @param name Name of the queue member.
 * @param capacity Number of data slots; a non-zero power of two below 2^31.
 * @note Initialize with LQUEUE_INIT() before use.
 */
#define DEFINE_LQUEUE(name, capacity) \
  LQUEUE_STORAGE(name, capacity);     \
  LQUEUE_CHECK_CAPACITY(capacity)

/** Initialize an aggregate's queue member while all users are stopped. */
#define LQUEUE_INIT(name)                    \
  do {                                       \
    (name).base.cap = LQUEUE_CAPACITY(name); \
    (name).base.members = (name).members;    \
    (void)lqueue_init(&(name));              \
  } while (0)

/**
 * @brief Initialize or reset a queue to empty.
 * @param queue Queue declared by DECLARE_LQUEUE or prepared by LQUEUE_INIT.
 * @returns true on success, false for an invalid queue.
 * @pre All producers, consumers, and status queries must be stopped.
 */
bool lqueue_init(void *queue);

/**
 * @brief Push a non-NULL pointer in FIFO order.
 * @param queue Queue to push into.
 * @param elem Pointer to enqueue; remains owned by the caller on failure.
 * @param blocking true to busy-wait for a free data slot.
 * @returns true after publication, false for invalid arguments or no free slot
 *          in nonblocking mode. Atomic contention is retried in both modes.
 * @note In-flight pushes and pops reserve data slots until they publish or
 *       recycle them. These reservations count against capacity.
 * @warning A blocking caller must allow the producer/consumer needed to make
 *          progress to run. ISR callers should use nonblocking mode.
 */
bool lqueue_push(void *queue, void *elem, bool blocking);

/**
 * @brief Check whether all data slots are occupied or reserved.
 * @param queue Queue to inspect.
 * @returns true when no free slot is available, false for an invalid queue.
 * @note This is a momentary observation, not a reservation.
 */
bool lqueue_full(void *queue);

/**
 * @brief Pop the oldest published pointer.
 * @param queue Queue to pop from.
 * @param blocking true to busy-wait for a published pointer.
 * @returns Popped pointer, or NULL for an invalid queue or an empty queue in
 *          nonblocking mode. Atomic contention is retried in both modes.
 * @note A push interrupted before publishing may complete after a later push;
 *       overlapping operations take FIFO order at their atomic publication.
 * @warning A blocking caller must allow the producer/consumer needed to make
 *          progress to run. ISR callers should use nonblocking mode.
 */
void *lqueue_pop(void *queue, bool blocking);

/**
 * @brief Check whether there are no published pointers.
 * @param queue Queue to inspect.
 * @returns true for an empty queue, false for an invalid queue.
 * @note This is a momentary observation, not a reservation.
 */
bool lqueue_empty(void *queue);

/**
 * @brief Reset a queue, discarding queued pointers without freeing them.
 * @param queue Queue to reset.
 * @pre All producers, consumers, and status queries must be stopped.
 */
void lqueue_discard(void *queue);

/** @} */ // end of group LQUEUE

#if defined(__cplusplus)
}
#endif

#endif /* LQUEUE__H */
