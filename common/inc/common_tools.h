/***************************************************************************//**
 * @file common_tools.h
 * @brief Shared utility helpers used by the demo applications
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

#ifndef COMMON_TOOLS__H
#define COMMON_TOOLS__H

#include "radio.h"

#include <sl_compiler.h>
#include <sl_status.h>
#include <sl_clock_manager.h>
#include <sl_device_peripheral.h>
#include <sl_hal_eusart.h>

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Default OFDM MCS used by the walkie-talkie preset PHY profile. */
#define WALKIETALKIE_OFDM_MCS                   2U
/** @brief Default OFDM scrambler index used by the walkie-talkie preset PHY profile. */
#define WALKIETALKIE_OFDM_SCRAMBLER             1U

#define MIN_TX_POWER_cBm                        (-1279) ///< The minimum theoretical power supported by the hardware.
#define MAX_TX_POWER_cBm                        200     ///< The maximum theoretical power supported by the hardware.
#define TX_POWER_cBm_INVALID                    (-1280) ///< Value to indicate invalid power levels or an error.

/***************************************************************************//**
 * @addtogroup common Common functions and macros
 * @{
 ******************************************************************************/

/** @brief Multiplier used when converting fractional values to tenths. */
#define TENTH_CONVERSION                        10
/** @brief Multiplier used when converting fractional values to hundredths. */
#define HUNDREDTH_CONVERSION                    100
/** @brief Quarter-dB unit expressed in hundredths of a dB. */
#define QUARTER_CONVERSION                      25

/***************************************************************************//**
 * @addtogroup connect_ofdm Properties of the underlying Connect OFDM protocol
 * @{
 ******************************************************************************/

#define SLSR_OFDM_PHR_RATE_SHIFT                19U
#define SLSR_OFDM_PHR_RATE_LENGTH               5U
#define SLSR_OFDM_PHR_RATE_MASK                 0x1FU

#define SLSR_OFDM_PHR_FRAME_LENGTH_SHIFT        7U
#define SLSR_OFDM_PHR_FRAME_LENGTH_LENGTH       11U
#define SLSR_OFDM_PHR_FRAME_LENGTH_MASK         0x7FFU

#define SLSR_OFDM_PHR_SCRAMBLER_SHIFT           3U
#define SLSR_OFDM_PHR_SCRAMBLER_LENGTH          2U
#define SLSR_OFDM_PHR_SCRAMBLER_MASK            0x3U

#define SLSR_OQPSK_PHR_SPREADING_MODE_SHIFT     15U
#define SLSR_OQPSK_PHR_SPREADING_MODE_LENGTH    1U
#define SLSR_OQPSK_PHR_SPREADING_MODE_MASK      0x01U

#define SLSR_OQPSK_PHR_RATE_SHIFT               13U
#define SLSR_OQPSK_PHR_RATE_LENGTH              2U
#define SLSR_OQPSK_PHR_RATE_MASK                0x03U

#define SLSR_FSK_PHR_FCS_TYPE_SHIFT             12U
#define SLSR_FSK_PHR_FCS_TYPE_LENGTH            1U
#define SLSR_FSK_PHR_FCS_TYPE_MASK              0x01U

#define SLSR_FSK_PHR_WHITENING_SHIFT            11U
#define SLSR_FSK_PHR_WHITENING_LENGTH           1U
#define SLSR_FSK_PHR_WHITENING_MASK             0x01U

#define SLSR_FSK_PSEUDO_PHR_SHIFT               16U

#define SLSR_OFDM_HEADER_LENGTH                 4U
#define SLSR_OFDM_CRC_LENGTH                    4U

#define SLSR_OQPSK_HEADER_LENGTH                4U
#define SLSR_OQPSK_CRC_LENGTH                   4U

#define SLSR_FSK_HEADER_LENGTH                  2U
#define SLSR_FSK_CRC_LENGTH_4B                  4U
#define SLSR_FSK_CRC_LENGTH_2B                  2U

/** @} (end addtogroup connect_ofdm) */

#define SLSR_LEGACY_HEADER_LENGTH               1U
#define SLSR_LEGACY_CRC_LENGTH                  2U

/** @brief Global stop flag used by long-running CLI demo loops. */
extern bool common_stop;

/***************************************************************************//**
 * @brief Default TX callback that safely discards the packet.
 *
 * @param[in] result Radio result code associated with the completed TX event.
 * @param[in] buf Packet buffer to release (may be NULL).
 *
 * This helper is used as a no-op callback and always releases @p buf when
 * provided.
 ******************************************************************************/
void dummy_radio_packet_sent(slsr_radio_result_t result, slsr_pkbuff_t *buf);

/***************************************************************************//**
 * @brief Default RX callback that safely discards the packet.
 *
 * @param[in] result Radio result code associated with the completed RX event.
 * @param[in] buf Packet buffer to release (may be NULL).
 *
 * This helper is used as a no-op callback and always releases @p buf when
 * provided.
 ******************************************************************************/
void dummy_radio_packet_received(slsr_radio_result_t result, slsr_pkbuff_t *buf);

/***************************************************************************//**
 * @brief Active TX callback used by the radio event bridge.
 *
 * Points to the currently installed TX completion callback.
 ******************************************************************************/
extern void (*real_radio_packet_sent)(slsr_radio_result_t result, slsr_pkbuff_t *buf);

/***************************************************************************//**
 * @brief Active RX callback used by the radio event bridge.
 *
 * Points to the currently installed RX completion callback.
 ******************************************************************************/
extern void (*real_radio_packet_received)(slsr_radio_result_t result, slsr_pkbuff_t *buf);

/***************************************************************************//**
 * @brief Enable both TX and RX paths of an EUSART instance.
 *
 * @param[in] eusart EUSART peripheral instance to enable.
 ******************************************************************************/
__STATIC_INLINE void sl_hal_eusart_enable_txrx(EUSART_TypeDef *eusart)
{
  // Make sure the module exists on the selected chip.
  EFM_ASSERT(SL_HAL_EUSART_REF_VALID(eusart));

  // Wait for synchronization to complete.
  sl_hal_eusart_wait_sync(eusart, _EUSART_SYNCBUSY_MASK);
  eusart->CMD_SET = EUSART_CMD_TXEN | EUSART_CMD_RXEN;
}

/***************************************************************************//**
 * @brief Disable both TX and RX paths of an EUSART instance.
 *
 * @param[in] eusart EUSART peripheral instance to disable.
 ******************************************************************************/
__STATIC_INLINE void sl_hal_eusart_disable_txrx(EUSART_TypeDef *eusart)
{
  // Make sure the module exists on the selected chip.
  EFM_ASSERT(SL_HAL_EUSART_REF_VALID(eusart));

  // Wait for synchronization to complete.
  sl_hal_eusart_wait_sync(eusart, _EUSART_SYNCBUSY_MASK);
  eusart->CMD_SET = EUSART_CMD_TXDIS | EUSART_CMD_RXDIS;
}

/***************************************************************************//**
 * @brief Enable the bus clock for a peripheral.
 *
 * @param[in] peripheral Peripheral descriptor.
 *
 * @return Status returned by the clock manager call.
 ******************************************************************************/
__STATIC_INLINE sl_status_t sl_device_peripheral_enable_bus_clock(const sl_peripheral_t peripheral)
{
  return sl_clock_manager_enable_bus_clock(peripheral->bus_clock);
}

/***************************************************************************//**
 * @brief Disable the bus clock for a peripheral.
 *
 * @param[in] peripheral Peripheral descriptor.
 *
 * @return Status returned by the clock manager call.
 ******************************************************************************/
__STATIC_INLINE sl_status_t sl_device_peripheral_disable_bus_clock(const sl_peripheral_t peripheral)
{
  return sl_clock_manager_disable_bus_clock(peripheral->bus_clock);
}

/***************************************************************************//**
 * @brief Get the clock frequency of a peripheral clock branch.
 *
 * @param[in] peripheral Peripheral descriptor.
 * @param[out] frequency Pointer to destination for frequency in Hz.
 *
 * @return Status returned by the clock manager call.
 ******************************************************************************/
__STATIC_INLINE sl_status_t sl_device_peripheral_get_clock_frequency(const sl_peripheral_t peripheral,
                                                                     uint32_t *frequency)
{
  return sl_clock_manager_get_clock_branch_frequency(peripheral->clk_branch, frequency);
}

/***************************************************************************//**
 * @brief Pause CLI console RX processing.
 *
 * Pauses DMA-backed console reception and drains pending bytes from the UART RX
 * FIFO to prevent stale console activity from ending a running mainloop.
 ******************************************************************************/
void common_pause_console(void);

/***************************************************************************//**
 * @brief Resume CLI console RX processing.
 *
 * Drains remaining UART RX bytes, then resumes DMA-backed console reception.
 ******************************************************************************/
void common_resume_console(void);

/***************************************************************************//**
 * @brief Check whether console input is currently inactive.
 *
 * @return `true` when no stop request is pending and no RX byte is waiting on
 *         the console UART; `false` otherwise.
 ******************************************************************************/
bool common_console_inactive(void);

#ifdef __cplusplus
}
#endif

#endif
