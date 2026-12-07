/***************************************************************************//**
 * @file buf.h
 * @brief Helper functions for buffer handling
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

#ifndef BUF__H
#define BUF__H

#include <sl_compiler.h>

#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/***************************************************************************//**
 * @addtogroup helper_buf Helper functions for buffer handling
 *
 * These helpers operate on cursor pointers and update them in place after each
 * read/write operation.
 *
 * @note None of the functions in this module performs bounds checking. Callers
 * must guarantee that enough bytes are available for pop operations and enough
 * space is available for push/copy operations.
 * @{
 ******************************************************************************/

// NOLINTBEGIN(cppcoreguidelines-avoid-magic-numbers,readability-magic-numbers)

/***************************************************************************//**
 * @brief
 *  Pop a byte from a packed buffer
 *
 * @param[in] ptr
 *  Cursor to the packed buffer, updated automatically
 *
 * @return
 *  The byte
 ******************************************************************************/
__STATIC_FORCEINLINE uint8_t buf_pop_u8(const uint8_t **ptr)
{
  uint8_t result;

  result = *(*ptr + 0);
  *ptr += 1;

  return result;
}

/***************************************************************************//**
 * @brief
 *  Pop a little-endian 16-bit word from a packed buffer
 *
 * @param[in] ptr
 *  Cursor to the packed buffer, updated automatically
 *
 * @return
 *  The 16-bit word
 ******************************************************************************/
__STATIC_FORCEINLINE uint16_t buf_pop_le16(const uint8_t **ptr)
{
  uint16_t result;

  result = (uint16_t)((((uint32_t)*(*ptr + 0)) << 0U)
                      | (((uint32_t)*(*ptr + 1)) << 8U));
  *ptr += 2;

  return result;
}

/***************************************************************************//**
 * @brief
 *  Pop a little-endian 24-bit word from a packed buffer
 *
 * @param[in] ptr
 *  Cursor to the packed buffer, updated automatically
 *
 * @return
 *  The 24-bit word
 ******************************************************************************/
__STATIC_FORCEINLINE uint32_t buf_pop_le24(const uint8_t **ptr)
{
  uint32_t result;

  result = (((uint32_t)*(*ptr + 0)) <<  0U) | (((uint32_t)*(*ptr + 1)) <<  8U)
           | (((uint32_t)*(*ptr + 2)) << 16U);
  *ptr += 3;

  return result;
}

/***************************************************************************//**
 * @brief
 *  Pop a little-endian 32-bit word from a packed buffer
 *
 * @param[in] ptr
 *  Cursor to the packed buffer, updated automatically
 *
 * @return
 *  The 32-bit word
 ******************************************************************************/
__STATIC_FORCEINLINE uint32_t buf_pop_le32(const uint8_t **ptr)
{
  uint32_t result;

  result = (((uint32_t)*(*ptr + 0)) <<  0U) | (((uint32_t)*(*ptr + 1)) <<  8U)
           | (((uint32_t)*(*ptr + 2)) << 16U) | (((uint32_t)*(*ptr + 3)) << 24U);
  *ptr += 4;

  return result;
}

/***************************************************************************//**
 * @brief
 *  Pop a little-endian 64-bit word from a packed buffer
 *
 * @param[in] ptr
 *  Cursor to the packed buffer, updated automatically
 *
 * @return
 *  The 64-bit word
 ******************************************************************************/
__STATIC_FORCEINLINE uint64_t buf_pop_le64(const uint8_t **ptr)
{
  uint64_t result;

  result = (((uint64_t)*(*ptr + 0)) <<  0U) | (((uint64_t)*(*ptr + 1)) <<  8U)
           | (((uint64_t)*(*ptr + 2)) << 16U) | (((uint64_t)*(*ptr + 3)) << 24U)
           | (((uint64_t)*(*ptr + 4)) << 32U) | (((uint64_t)*(*ptr + 5)) << 40U)
           | (((uint64_t)*(*ptr + 6)) << 48U) | (((uint64_t)*(*ptr + 7)) << 56U);
  *ptr += 8;

  return result;
}

/***************************************************************************//**
 * @brief
 *  Push a byte to a packed buffer
 *
 * @param[in] ptr
 *  Cursor to the packed buffer, updated automatically
 *
 * @param[in] val
 *  The byte to push
 ******************************************************************************/
__STATIC_FORCEINLINE void buf_push_u8(uint8_t **ptr, uint8_t val)
{
  *(*ptr + 0) = val;
  *ptr += 1;
}

/***************************************************************************//**
 * @brief
 *  Push a 16-bit word to a packed buffer in little-endian order
 *
 * @param[in] ptr
 *  Cursor to the packed buffer, updated automatically
 *
 * @param[in] val
 *  The 16-bit word to push
 ******************************************************************************/
__STATIC_FORCEINLINE void buf_push_le16(uint8_t **ptr, uint16_t val)
{
  *(*ptr + 0) = (uint8_t)((uint32_t)val >> 0U);
  *(*ptr + 1) = (uint8_t)((uint32_t)val >> 8U);
  *ptr += 2;
}

/***************************************************************************//**
 * @brief
 *  Push a 24-bit word to a packed buffer in little-endian order
 *
 * @param[in] ptr
 *  Cursor to the packed buffer, updated automatically
 *
 * @param[in] val
 *  The 24-bit word to push
 ******************************************************************************/
__STATIC_FORCEINLINE void buf_push_le24(uint8_t **ptr, uint32_t val)
{
  *(*ptr + 0) = (uint8_t)(val >>  0U);
  *(*ptr + 1) = (uint8_t)(val >>  8U);
  *(*ptr + 2) = (uint8_t)(val >> 16U);
  *ptr += 3;
}

/***************************************************************************//**
 * @brief
 *  Push a 32-bit word to a packed buffer in little-endian order
 *
 * @param[in] ptr
 *  Cursor to the packed buffer, updated automatically
 *
 * @param[in] val
 *  The 32-bit word to push
 ******************************************************************************/
__STATIC_FORCEINLINE void buf_push_le32(uint8_t **ptr, uint32_t val)
{
  *(*ptr + 0) = (uint8_t)(val >>  0U);
  *(*ptr + 1) = (uint8_t)(val >>  8U);
  *(*ptr + 2) = (uint8_t)(val >> 16U);
  *(*ptr + 3) = (uint8_t)(val >> 24U);
  *ptr += 4;
}

/***************************************************************************//**
 * @brief
 *  Push a 64-bit word to a packed buffer in little-endian order
 *
 * @param[in] ptr
 *  Cursor to the packed buffer, updated automatically
 *
 * @param[in] val
 *  The 64-bit word to push
 ******************************************************************************/
__STATIC_FORCEINLINE void buf_push_le64(uint8_t **ptr, uint64_t val)
{
  *(*ptr + 0) = (uint8_t)(val >>  0U);
  *(*ptr + 1) = (uint8_t)(val >>  8U);
  *(*ptr + 2) = (uint8_t)(val >> 16U);
  *(*ptr + 3) = (uint8_t)(val >> 24U);
  *(*ptr + 4) = (uint8_t)(val >> 32U);
  *(*ptr + 5) = (uint8_t)(val >> 40U);
  *(*ptr + 6) = (uint8_t)(val >> 48U);
  *(*ptr + 7) = (uint8_t)(val >> 56U);
  *ptr += 8;
}

/***************************************************************************//**
 * @brief
 *  Pop a big-endian 16-bit word from a packed buffer
 *
 * @param[in] ptr
 *  Cursor to the packed buffer, updated automatically
 *
 * @return
 *  The 16-bit word
 ******************************************************************************/
__STATIC_FORCEINLINE uint16_t buf_pop_be16(const uint8_t **ptr)
{
  uint16_t result;

  result = (uint16_t)((((uint32_t)*(*ptr + 0)) << 8U)
                      | (((uint32_t)*(*ptr + 1)) << 0U));
  *ptr += 2;

  return result;
}

/***************************************************************************//**
 * @brief
 *  Pop a big-endian 24-bit word from a packed buffer
 *
 * @param[in] ptr
 *  Cursor to the packed buffer, updated automatically
 *
 * @return
 *  The 24-bit word
 ******************************************************************************/
__STATIC_FORCEINLINE uint32_t buf_pop_be24(const uint8_t **ptr)
{
  uint32_t result;

  result = (((uint32_t)*(*ptr + 0)) << 16U) | (((uint32_t)*(*ptr + 1)) <<  8U)
           | (((uint32_t)*(*ptr + 2)) <<  0U);
  *ptr += 3;

  return result;
}

/***************************************************************************//**
 * @brief
 *  Pop a big-endian 32-bit word from a packed buffer
 *
 * @param[in] ptr
 *  Cursor to the packed buffer, updated automatically
 *
 * @return
 *  The 32-bit word
 ******************************************************************************/
__STATIC_FORCEINLINE uint32_t buf_pop_be32(const uint8_t **ptr)
{
  uint32_t result;

  result = (((uint32_t)*(*ptr + 0)) << 24U) | (((uint32_t)*(*ptr + 1)) << 16U)
           | (((uint32_t)*(*ptr + 2)) <<  8U) | (((uint32_t)*(*ptr + 3)) <<  0U);
  *ptr += 4;

  return result;
}

/***************************************************************************//**
 * @brief
 *  Pop a big-endian 64-bit word from a packed buffer
 *
 * @param[in] ptr
 *  Cursor to the packed buffer, updated automatically
 *
 * @return
 *  The 64-bit word
 ******************************************************************************/
__STATIC_FORCEINLINE uint64_t buf_pop_be64(const uint8_t **ptr)
{
  uint64_t result;

  result = (((uint64_t)*(*ptr + 0)) << 56U) | (((uint64_t)*(*ptr + 1)) << 48U)
           | (((uint64_t)*(*ptr + 2)) << 40U) | (((uint64_t)*(*ptr + 3)) << 32U)
           | (((uint64_t)*(*ptr + 4)) << 24U) | (((uint64_t)*(*ptr + 5)) << 16U)
           | (((uint64_t)*(*ptr + 6)) <<  8U) | (((uint64_t)*(*ptr + 7)) <<  0U);
  *ptr += 8;

  return result;
}

/***************************************************************************//**
 * @brief
 *  Push a 16-bit word to a packed buffer in big-endian order
 *
 * @param[in] ptr
 *  Cursor to the packed buffer, updated automatically
 *
 * @param[in] val
 *  The 16-bit word to push
 ******************************************************************************/
__STATIC_FORCEINLINE void buf_push_be16(uint8_t **ptr, uint16_t val)
{
  *(*ptr + 0) = (uint8_t)((uint32_t)val >> 8U);
  *(*ptr + 1) = (uint8_t)((uint32_t)val >> 0U);
  *ptr += 2;
}

/***************************************************************************//**
 * @brief
 *  Push a 24-bit word to a packed buffer in big-endian order
 *
 * @param[in] ptr
 *  Cursor to the packed buffer, updated automatically
 *
 * @param[in] val
 *  The 24-bit word to push
 ******************************************************************************/
__STATIC_FORCEINLINE void buf_push_be24(uint8_t **ptr, uint32_t val)
{
  *(*ptr + 0) = (uint8_t)(val >> 16U);
  *(*ptr + 1) = (uint8_t)(val >>  8U);
  *(*ptr + 2) = (uint8_t)(val >>  0U);
  *ptr += 3;
}

/***************************************************************************//**
 * @brief
 *  Push a 32-bit word to a packed buffer in big-endian order
 *
 * @param[in] ptr
 *  Cursor to the packed buffer, updated automatically
 *
 * @param[in] val
 *  The 32-bit word to push
 ******************************************************************************/
__STATIC_FORCEINLINE void buf_push_be32(uint8_t **ptr, uint32_t val)
{
  *(*ptr + 0) = (uint8_t)(val >> 24U);
  *(*ptr + 1) = (uint8_t)(val >> 16U);
  *(*ptr + 2) = (uint8_t)(val >>  8U);
  *(*ptr + 3) = (uint8_t)(val >>  0U);
  *ptr += 4;
}

/***************************************************************************//**
 * @brief
 *  Push a 64-bit word to a packed buffer in big-endian order
 *
 * @param[in] ptr
 *  Cursor to the packed buffer, updated automatically
 *
 * @param[in] val
 *  The 64-bit word to push
 ******************************************************************************/
__STATIC_FORCEINLINE void buf_push_be64(uint8_t **ptr, uint64_t val)
{
  *(*ptr + 0) = (uint8_t)(val >> 56U);
  *(*ptr + 1) = (uint8_t)(val >> 48U);
  *(*ptr + 2) = (uint8_t)(val >> 40U);
  *(*ptr + 3) = (uint8_t)(val >> 32U);
  *(*ptr + 4) = (uint8_t)(val >> 24U);
  *(*ptr + 5) = (uint8_t)(val >> 16U);
  *(*ptr + 6) = (uint8_t)(val >>  8U);
  *(*ptr + 7) = (uint8_t)(val >>  0U);
  *ptr += 8;
}

/***************************************************************************//**
 * @brief
 *  Append bytes to a packed buffer
 *
 * @param[in] ptr
 *  Cursor to the packed buffer destination, updated automatically
 *
 * @param[in] src
 *  Byte buffer to copy from
 *
 * @param[in] length
 *  Number of bytes to copy
 ******************************************************************************/
__STATIC_FORCEINLINE void buf_copy(uint8_t **ptr, const uint8_t *src,
                                   unsigned int length)
{
  uint8_t *p;

  p = *ptr;
  *ptr += length;

  while (length--) {
    *p++ = *src++;
  }
}

// NOLINTEND(cppcoreguidelines-avoid-magic-numbers,readability-magic-numbers)

/** @} (end addtogroup helper_buf) */

#ifdef __cplusplus
}
#endif

#endif
