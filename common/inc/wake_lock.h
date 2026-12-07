/***************************************************************************//**
 * @file wake_lock.h
 * @brief Wake lock implementation
 *******************************************************************************
 * # License
 * <b>Copyright 2024 Silicon Laboratories Inc. www.silabs.com</b>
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

#ifndef WAKE_LOCK__H
#define WAKE_LOCK__H

#include "system.h"

#include <sl_compiler.h>

#include "wake_lock_config.h"
#include "pin_config.h"

#if defined(SL_COMPONENT_CATALOG_PRESENT)
#include "sl_component_catalog.h"
#endif

#if defined(SL_CATALOG_POWER_MANAGER_PRESENT)
#include <sl_power_manager.h>
#endif

#include <stdbool.h>
#include <stdint.h>
#include <limits.h>
#include <sl_assert.h>

#ifndef WAKE_LOCK_ENABLE
#define WAKE_LOCK_ENABLE                  0
#endif

#ifdef __cplusplus
extern "C" {
#endif

/***************************************************************************//**
 * @addtogroup wakelock Wake Locks
 * @{
 ******************************************************************************/

#if defined(SL_CATALOG_POWER_MANAGER_PRESENT)
typedef volatile unsigned int subsys_wake_lock_t;
extern volatile unsigned int wake_lock_cnt;
#else
typedef atomic_uint subsys_wake_lock_t;
extern atomic_uint wake_lock_cnt;
#endif

void wake_lock_init(void);

#if !WAKE_LOCK_ENABLE

#define wake_lock()
#define wake_unlock()
#define subsys_wake_lock(lock)            (void)(lock)
#define subsys_wake_unlock(lock)          (void)(lock)
#define subsys_wake_unlock_all(lock)      (void)(lock)

#else

/***************************************************************************//**
 * @brief
 *  Increase the global wake lock count
 *
 * @note
 *  The system is not allowed to sleep in EM2/EM4 while the global wake lock count
 *  is greater than 0.
 ******************************************************************************/
__STATIC_INLINE void wake_lock(void)
{
#if defined(SL_CATALOG_POWER_MANAGER_PRESENT)
  CORE_DECLARE_IRQ_STATE;

  __CORE_ENTER_CRITICAL();
  unsigned int temp = wake_lock_cnt;

  if (temp < UINT_MAX) {
    wake_lock_cnt = ++temp;
    if (temp == 1U) {
      sl_power_manager_add_em_requirement(SL_POWER_MANAGER_EM1);
    }
  } else {
    EFM_ASSERT(false);
  }
  __CORE_EXIT_CRITICAL();
#else
  unsigned int temp;

  temp = __atomic_load(&wake_lock_cnt, memory_order_acquire);

  do {
    if (unlikely(temp == UINT_MAX)) {
      EFM_ASSERT(false);
      return;
    }
  } while (!__atomic_compare_exchange(&wake_lock_cnt, &temp, temp + 1U, false,
                                      memory_order_acq_rel, memory_order_acquire));
#endif
}

/***************************************************************************//**
 * @brief
 *  Decrease the global wake lock count
 *
 * @note
 *  The system is not allowed to sleep in EM2/EM4 while the wake lock count is
 *  greater than 0.
 ******************************************************************************/
__STATIC_INLINE void wake_unlock(void)
{
#if defined(SL_CATALOG_POWER_MANAGER_PRESENT)
  CORE_DECLARE_IRQ_STATE;

  __CORE_ENTER_CRITICAL();
  unsigned int temp = wake_lock_cnt;

  if (temp > 0U) {
    wake_lock_cnt = --temp;
    if (temp == 0U) {
      sl_power_manager_remove_em_requirement(SL_POWER_MANAGER_EM1);
    }
  } else {
    EFM_ASSERT(false);
  }
  __CORE_EXIT_CRITICAL();
#else
  unsigned int temp;

  temp = __atomic_load(&wake_lock_cnt, memory_order_acquire);

  do {
    if (unlikely(temp == 0U)) {
      EFM_ASSERT(false);
      return;
    }
  } while (!__atomic_compare_exchange(&wake_lock_cnt, &temp, temp - 1U, false,
                                      memory_order_acq_rel, memory_order_acquire));
#endif
}

/***************************************************************************//**
 * @brief
 *  Increase the lock count of a subsystem
 *
 * @param[in] lock
 *  Subsystem wake lock to increment
 *
 * @note
 *  The subsystem wake lock shall be countered by subsys_wake_unlock() to
 *  release just one instance, orsubsys_wake_unlock_all() to release
 *  all instances (in case of the subsystem has been reset, etc...)
 *
 * @note
 *  The call increments both the global and the subsystem wake lock count by 1.
 ******************************************************************************/
__STATIC_INLINE void subsys_wake_lock(subsys_wake_lock_t *lock)
{
  if (!lock) {
    EFM_ASSERT(false);
    return;
  }
#if defined(SL_CATALOG_POWER_MANAGER_PRESENT)
  CORE_DECLARE_IRQ_STATE;

  __CORE_ENTER_CRITICAL();
  unsigned int lc = *lock;
  unsigned int gc = wake_lock_cnt;

  if (lc < UINT_MAX && gc < UINT_MAX) {
    *lock = ++lc;
    wake_lock_cnt = ++gc;
    if (gc == 1U) {
      sl_power_manager_add_em_requirement(SL_POWER_MANAGER_EM1);
    }
  } else {
    EFM_ASSERT(false);
  }
  __CORE_EXIT_CRITICAL();
#else
  unsigned int temp = __atomic_load(&wake_lock_cnt, memory_order_acquire);

  do {
    if (unlikely(temp == UINT_MAX)) {
      EFM_ASSERT(false);
      return;
    }
  } while (!__atomic_compare_exchange(&wake_lock_cnt, &temp, temp + 1U, false,
                                      memory_order_acq_rel, memory_order_acquire));

  temp = __atomic_load(lock, memory_order_acquire);
  do {
    if (unlikely(temp == UINT_MAX)) {
      EFM_ASSERT(false);
      __atomic_sub_fetch(&wake_lock_cnt, 1U, memory_order_acq_rel);
      return;
    }
  } while (!__atomic_compare_exchange(lock, &temp, temp + 1U, false,
                                      memory_order_acq_rel, memory_order_acquire));
#endif
}

/***************************************************************************//**
 * @brief
 *  Decrease the wake lock count of a subsystem
 *
 * @param[in] lock
 *  Subsystem wake lock to decrement
 *
 * @note
 *  Shall be called in pair with subsys_wake_lock().
 *
 * @note
 *  The wake lock count of the given subsystem is safely decremented by 1,
 *  releasing one level of the global wake lock.
 *  In case of the subsystem wake lock count is already 0, the global wake lock
 *  count is not affected.
 ******************************************************************************/
__STATIC_INLINE void subsys_wake_unlock(subsys_wake_lock_t *lock)
{
  if (!lock) {
    EFM_ASSERT(false);
    return;
  }
#if defined(SL_CATALOG_POWER_MANAGER_PRESENT)
  CORE_DECLARE_IRQ_STATE;

  __CORE_ENTER_CRITICAL();
  unsigned int lc = *lock;
  unsigned int gc = wake_lock_cnt;

  if (lc > 0U && gc > 0U) {
    *lock = --lc;
    wake_lock_cnt = --gc;
    if (gc == 0U) {
      sl_power_manager_remove_em_requirement(SL_POWER_MANAGER_EM1);
    }
  } else {
    EFM_ASSERT(false);
  }
  __CORE_EXIT_CRITICAL();
#else
  unsigned int temp;

  temp = __atomic_load(lock, memory_order_acquire);
  do {
    if (unlikely(temp == 0U)) {
      EFM_ASSERT(false);
      return;
    }
  } while (!__atomic_compare_exchange(lock, &temp, temp - 1U, false,
                                      memory_order_acq_rel, memory_order_acquire));

  temp = __atomic_load(&wake_lock_cnt, memory_order_acquire);
  do {
    if (unlikely(temp == 0U)) {
      EFM_ASSERT(false);
      __atomic_add_fetch(lock, 1U, memory_order_acq_rel);
      return;
    }
  } while (!__atomic_compare_exchange(&wake_lock_cnt, &temp, temp - 1U, false,
                                      memory_order_acq_rel, memory_order_acquire));
#endif
}

/***************************************************************************//**
 * @brief
 *  Release all wake locks of a subsystem
 *
 * @param[in] lock
 *  Subsystem wake lock to reset
 *
 * @note
 *  Safely releases all wake locks of a subsystem, decrementing the global wake
 *  lock count by the subsystem wake lock count.
 *  In case of the subsystem wake lock count is already 0, the global wake lock
 *  count is not affected.
 ******************************************************************************/
__STATIC_INLINE void subsys_wake_unlock_all(subsys_wake_lock_t *lock)
{
  if (!lock) {
    EFM_ASSERT(false);
    return;
  }
#if defined(SL_CATALOG_POWER_MANAGER_PRESENT)
  CORE_DECLARE_IRQ_STATE;

  __CORE_ENTER_CRITICAL();
  unsigned int lc = *lock;
  unsigned int gc = wake_lock_cnt;

  if (lc > 0U) {
    if (gc >= lc) {
      *lock = 0U;
      gc -= lc;
      wake_lock_cnt = gc;
      if (gc == 0U) {
        sl_power_manager_remove_em_requirement(SL_POWER_MANAGER_EM1);
      }
    } else {
      EFM_ASSERT(false);
    }
  }
  __CORE_EXIT_CRITICAL();
#else
  unsigned int temp, count;

  count = __atomic_load(lock, memory_order_acquire);

  do {
    if (unlikely(count == 0U)) {
      // not an error
      return;
    }
  } while (!__atomic_compare_exchange(lock, &count, 0, false,
                                      memory_order_acq_rel, memory_order_acquire));

  // this shall be greater than or equal to count
  temp = __atomic_load(&wake_lock_cnt, memory_order_acquire);

  do {
    if (unlikely(count > temp)) {
      EFM_ASSERT(false);
      __atomic_add_fetch(lock, count, memory_order_acq_rel);
      return;
    }
  } while (!__atomic_compare_exchange(&wake_lock_cnt, &temp, temp - count, false,
                                      memory_order_acq_rel, memory_order_acquire));
#endif
}

#endif

/** @} (end addtogroup wakelock) */

#ifdef __cplusplus
}
#endif

#endif
