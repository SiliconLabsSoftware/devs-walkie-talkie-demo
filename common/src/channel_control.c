/***************************************************************************//**
 * @file channel_control.c
 * @brief PTT channel selection implementation
 *******************************************************************************
 * # License
 * <b>Copyright 2026 Silicon Laboratories Inc. www.silabs.com</b>
 *******************************************************************************
 *
 * SPDX-License-Identifier: LicenseRef-MSLA
 *
 ******************************************************************************/

#include "channel_control.h"

#include "phy.h"
#include "system.h"

#include <limits.h>
#include <stddef.h>

#define CHANNEL_PENDING_MASK                (UINT_MAX - (UINT_MAX >> 1U))
#define CHANNEL_VALUE_MASK                  (~CHANNEL_PENDING_MASK)

/*
 * Keep the pending flag and selected channel in one atomic word so an
 * immediate CLI channel change cannot overwrite a concurrently queued button
 * selection.
 */
static atomic_uint channel_state = ATOMIC_VAR_INIT(0U);
static atomic_uint channel_high_limit = ATOMIC_VAR_INIT(0U);
static atomic_uint channel_session_depth = ATOMIC_VAR_INIT(0U);
static channel_control_update_hook_t channel_update_hook = NULL;

static void channel_notify_update(void)
{
  unsigned int state;

  /*
   * A callback can update channel_state between these
   * operations. Retry until the reported value came from a stable snapshot
   * so an older applied channel cannot overwrite a newer pending selection.
   */
  do {
    channel_control_update_hook_t hook;

    state = __atomic_load(&channel_state, memory_order_acquire);
    hook = channel_update_hook;
    if (hook != NULL) {
      hook(state & CHANNEL_VALUE_MASK);
    }
  } while (state != __atomic_load(&channel_state, memory_order_acquire));
}

unsigned int channel_control_get_channel(void)
{
  return __atomic_load(&channel_state, memory_order_acquire) & CHANNEL_VALUE_MASK;
}

bool channel_control_has_pending(void)
{
  return (__atomic_load(&channel_state, memory_order_acquire) & CHANNEL_PENDING_MASK) != 0U;
}

void channel_control_step(int amount)
{
  if (amount == 0) {
    return;
  }

  unsigned int state = __atomic_load(&channel_state, memory_order_acquire);
  unsigned int high_limit = __atomic_load(&channel_high_limit, memory_order_acquire);
  unsigned int channel;
  unsigned int new_channel;
  unsigned int new_state;

  do {
    channel = state & CHANNEL_VALUE_MASK;

    if (amount > 0) {
      if (channel >= high_limit) {
        return;
      }

      new_channel = channel + 1U;
    } else {
      if (channel == 0U) {
        return;
      }

      new_channel = channel - 1U;
    }

    new_state = CHANNEL_PENDING_MASK | new_channel;
  } while (!__atomic_compare_exchange(&channel_state,
                                      &state,
                                      new_state,
                                      false,
                                      memory_order_acq_rel,
                                      memory_order_acquire));

  channel_notify_update();
}

bool channel_control_set_channel(unsigned int channel)
{
  unsigned int state = __atomic_load(&channel_state, memory_order_acquire);
  unsigned int high_limit = __atomic_load(&channel_high_limit, memory_order_acquire);
  unsigned int new_state;

  if (channel > CHANNEL_VALUE_MASK || channel > high_limit) {
    return false;
  }

  new_state = CHANNEL_PENDING_MASK | channel;
  while (!__atomic_compare_exchange(&channel_state,
                                    &state,
                                    new_state,
                                    false,
                                    memory_order_acq_rel,
                                    memory_order_acquire)) {
  }

  channel_notify_update();

  return true;
}

void channel_control_reset(unsigned int channels)
{
  unsigned int high_limit = (channels > 0U) ? (channels - 1U) : 0U;

  __atomic_store(&channel_high_limit, high_limit, memory_order_release);
  __atomic_store(&channel_state, 0U, memory_order_release);

  channel_notify_update();
}

void channel_control_channel_applied(unsigned int channel)
{
  unsigned int state = __atomic_load(&channel_state, memory_order_acquire);

  if (channel > CHANNEL_VALUE_MASK) {
    return;
  }

  while (!(state & CHANNEL_PENDING_MASK)) {
    if ((state & CHANNEL_VALUE_MASK) == channel) {
      break;
    }

    if (__atomic_compare_exchange(&channel_state,
                                  &state,
                                  channel,
                                  false,
                                  memory_order_acq_rel,
                                  memory_order_acquire)) {
      break;
    }
  }

  channel_notify_update();
}

bool channel_control_apply_pending(void)
{
  unsigned int state;

  for (;; ) {
    unsigned int channel;
    unsigned int current_channel;

    state = __atomic_load(&channel_state, memory_order_acquire);
    if (!(state & CHANNEL_PENDING_MASK)) {
      return true;
    }

    channel = state & CHANNEL_VALUE_MASK;
    current_channel = phy_get_channel();

    if (channel != current_channel && !phy_set_channel(channel)) {
      unsigned int expected = state;

      current_channel = phy_get_channel();
      __atomic_compare_exchange(&channel_state,
                                &expected,
                                current_channel,
                                false,
                                memory_order_acq_rel,
                                memory_order_acquire);
      channel_notify_update();

      return false;
    }

    if (__atomic_compare_exchange(&channel_state,
                                  &state,
                                  channel,
                                  false,
                                  memory_order_acq_rel,
                                  memory_order_acquire)) {
      /*
       * An immediate CLI write may have won while this selection was pending.
       * Resynchronize only after clearing the pending bit so that write can
       * become the baseline for the next button step.
       */
      channel_control_channel_applied(phy_get_channel());
    }
  }
}

bool channel_control_service(void)
{
  if (__atomic_load(&channel_session_depth, memory_order_acquire) != 0U) {
    return true;
  }

  return channel_control_apply_pending();
}

void channel_control_session_begin(void)
{
  if (__atomic_load(&channel_session_depth, memory_order_acquire) == 0U) {
    (void)channel_control_apply_pending();
  }

  __atomic_add_fetch(&channel_session_depth, 1U, memory_order_acq_rel);
}

void channel_control_session_end(void)
{
  unsigned int depth = __atomic_load(&channel_session_depth, memory_order_acquire);

  while (depth != 0U) {
    if (__atomic_compare_exchange(&channel_session_depth,
                                  &depth,
                                  depth - 1U,
                                  false,
                                  memory_order_acq_rel,
                                  memory_order_acquire)) {
      if (depth == 1U) {
        (void)channel_control_service();
      }

      return;
    }
  }
}

void channel_control_set_update_hook(channel_control_update_hook_t hook)
{
  channel_update_hook = hook;
  channel_notify_update();
}
