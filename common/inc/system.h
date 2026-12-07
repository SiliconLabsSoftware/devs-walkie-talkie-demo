/***************************************************************************//**
 * @file system.h
 * @brief Common low-level tools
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

#ifndef SYSTEM__H
#define SYSTEM__H

#include <sl_core.h>

#include <stdatomic.h>

#ifdef __cplusplus
extern "C" {
#endif

/***************************************************************************//**
 * @addtogroup system Common Low-level Tools
 * @{
 ******************************************************************************/

#if !defined(SI_MEGA)
#define SI_MEGA                             1000000
#endif

#if !defined(SI_KILO)
#define SI_KILO                             1000
#endif

#if !defined(SI_DECI_TO_CENTI)
#define SI_DECI_TO_CENTI                   10
#endif

#if !defined(BITS_PER_BYTE)
#define BITS_PER_BYTE                       8U
#endif

#if !defined(MSECS_PER_SEC)
#define MSECS_PER_SEC                       1000
#endif

#if !defined(NSECS_PER_SEC)
#define NSECS_PER_SEC                       1000000000
#endif

#if !defined(NSECS_PER_MSEC)
#define NSECS_PER_MSEC                      1000000
#endif

#if !defined(USECS_PER_SEC)
#define USECS_PER_SEC                       1000000
#endif

#if !defined(likely) && !defined(unlikely)
#define likely(x)                         __builtin_expect(!!(x), 1)
#define unlikely(x)                       __builtin_expect(!!(x), 0)
#endif

#if !defined(__CORE_ENTER_CRITICAL)

// (void)irqState is present to enforce a subsequent ;
// otherwise the tools are going to complain about it being superfluous

#define __CORE_ENTER_CRITICAL() \
  {                             \
    irqState = __get_PRIMASK(); \
    __disable_irq();            \
  }                             \
  (void)irqState

#define __CORE_EXIT_CRITICAL() \
  {                            \
    if (irqState == 0U)        \
    {                          \
      __enable_irq();          \
    }                          \
  }                            \
  (void)irqState

#define __CORE_YIELD_CRITICAL()       \
  {                                   \
    if ((__get_PRIMASK() & 1U) != 0U) \
    {                                 \
      __enable_irq();                 \
      __ISB();                        \
      __disable_irq();                \
    }                                 \
  }                                   \
  (void)irqState

#endif

#if defined(__IAR__)

#define __atomic_add_fetch(ptr, val, memorder) \
  __iar_atomic_add_fetch(ptr, val, memorder)

#define __atomic_sub_fetch(ptr, val, memorder) \
  __iar_atomic_sub_fetch(ptr, val, memorder)

#define __atomic_or_fetch(ptr, val, memorder) \
  __iar_atomic_or_fetch(ptr, val, memorder)

#define __atomic_and_fetch(ptr, val, memorder) \
  __iar_atomic_and_fetch(ptr, val, memorder)

#define __atomic_compare_exchange(ptr, oldptr, newval, weak, success_memorder, failure_memorder) \
  ((weak)                                                                                        \
   ? __iar_atomic_compare_exchange_weak(ptr, oldptr, newval, success_memorder, failure_memorder) \
   : __iar_atomic_compare_exchange_strong(ptr, oldptr, newval, success_memorder, failure_memorder))

#define __atomic_load(ptr, memorder) \
  __iar_atomic_load(ptr, memorder)

#define __atomic_store(ptr, val, memorder) \
  __iar_atomic_store(ptr, val, memorder)

#define __atomic_exchange(ptr, val, memorder) \
  __iar_atomic_exchange(ptr, val, memorder)

#define __atomic_fetch_or(ptr, val, memorder) \
  __iar_atomic_fetch_or(ptr, val, memorder)

#define __atomic_fetch_and(ptr, val, memorder) \
  __iar_atomic_fetch_and(ptr, val, memorder)

#define __atomic_fetch_add(ptr, val, memorder) \
  __iar_atomic_fetch_add(ptr, val, memorder)

#define __atomic_fetch_sub(ptr, val, memorder) \
  __iar_atomic_fetch_sub(ptr, val, memorder)

#elif defined(__CLANG_ATOMICS)

// BUG IN CLANG: __c11_atomic_add_fetch is not implemented but should have been...
#define __atomic_add_fetch(ptr, val, memorder) \
  __atomic_add_fetch((unsigned int *)(ptr), val, memorder)

// BUG IN CLANG: __c11_atomic_sub_fetch is not implemented but should have been...
#define __atomic_sub_fetch(ptr, val, memorder) \
  __atomic_sub_fetch((unsigned int *)(ptr), val, memorder)

// BUG IN CLANG: __c11_atomic_or_fetch is not implemented but should have been...
#define __atomic_or_fetch(ptr, val, memorder) \
  __atomic_or_fetch((unsigned int *)(ptr), val, memorder)

// BUG IN CLANG: __c11_atomic_and_fetch is not implemented but should have been...
#define __atomic_and_fetch(ptr, val, memorder) \
  __atomic_and_fetch((unsigned int *)(ptr), val, memorder)

#define __atomic_compare_exchange(ptr, oldptr, newval, weak, success_memorder, failure_memorder) \
  ((weak)                                                                                        \
   ? __c11_atomic_compare_exchange_weak(ptr, oldptr, newval, success_memorder, failure_memorder) \
   : __c11_atomic_compare_exchange_strong(ptr, oldptr, newval, success_memorder, failure_memorder))

#define __atomic_load(ptr, memorder) \
  __c11_atomic_load(ptr, memorder)

#define __atomic_store(ptr, val, memorder) \
  __c11_atomic_store(ptr, val, memorder)

#define __atomic_exchange(ptr, val, memorder) \
  __c11_atomic_exchange(ptr, val, memorder)

#define __atomic_fetch_or(ptr, val, memorder) \
  __c11_atomic_fetch_or(ptr, val, memorder)

#define __atomic_fetch_and(ptr, val, memorder) \
  __c11_atomic_fetch_and(ptr, val, memorder)

#define __atomic_fetch_add(ptr, val, memorder) \
  __c11_atomic_fetch_add(ptr, val, memorder)

#define __atomic_fetch_sub(ptr, val, memorder) \
  __c11_atomic_fetch_sub(ptr, val, memorder)

#else

#define __atomic_add_fetch(ptr, val, memorder) \
  __atomic_add_fetch(ptr, val, memorder)

#define __atomic_sub_fetch(ptr, val, memorder) \
  __atomic_sub_fetch(ptr, val, memorder)

#define __atomic_compare_exchange(ptr, oldptr, newval, weak, success_memorder, failure_memorder) \
  __atomic_compare_exchange_n(ptr, oldptr, newval, weak, success_memorder, failure_memorder)

#define __atomic_load(ptr, memorder) \
  __atomic_load_n(ptr, memorder)

#define __atomic_store(ptr, val, memorder) \
  __atomic_store_n(ptr, val, memorder)

#define __atomic_exchange(ptr, val, memorder) \
  __atomic_exchange_n(ptr, val, memorder)

#endif /* __IAR__ */

#define __atomic_fetch_and_clear_masked(ptr, mask, memorder) \
  (__atomic_fetch_and(ptr, ~(mask), memorder) & (mask))

/** @} (end addtogroup system) */

#ifdef __cplusplus
}
#endif

#endif
