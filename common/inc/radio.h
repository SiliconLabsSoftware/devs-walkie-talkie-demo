/***************************************************************************//**
 * @file radio.h
 * @brief Low-level radio driver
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

#ifndef SLSR_RADIO__H
#define SLSR_RADIO__H

#include "sl_compiler.h"
#include <em_ramfunc.h>

#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/***************************************************************************//**
 * @addtogroup radio Radio Stack
 * @{
 ******************************************************************************/

/** @brief If this is set, slsr_start_tx() calls sl_rail_start_tx(), otherwise a scheduled transmission with a delay of 0 is implied. */
#define SLSR_PREFER_IMMEDIATE_TX                0

/** @brief Maximum number of low-level packets to handle. */
#define SLSR_RX_PACKET_QUEUE_LENGTH             16U

/** @brief Maximum number of pending received packets to handle. */
#define SLSR_RX_COMPLETION_QUEUE_LENGTH         8U

/** @brief Size of the RX FIFO. */
#define SLSR_RX_FIFO_SIZE                       4096UL

/** @brief Size of the TX FIFO. */
#define SLSR_TX_FIFO_SIZE                       4096UL

#define SLSR_TX_OPTIONS                         (SL_RAIL_TX_OPTIONS_DEFAULT)
// INFO: SL_RAIL_RX_OPTION_STORE_CRC is experimental here, but should not cause problems
// (needed for calculating the packet length properly, the other option would be parsing the radio config, which is crazy)
#define SLSR_RX_OPTIONS                         (SL_RAIL_RX_OPTIONS_DEFAULT | SL_RAIL_RX_OPTION_STORE_CRC)
#define SLSR_CRC_BYTES                          0

#define SLSR_TX_TRANSITION_ERROR                SL_RAIL_RF_STATE_IDLE
#define SLSR_TX_TRANSITION_SUCCESS              SL_RAIL_RF_STATE_IDLE
#define SLSR_RX_TRANSITION_ERROR                SL_RAIL_RF_STATE_IDLE
#define SLSR_RX_TRANSITION_SUCCESS              SL_RAIL_RF_STATE_IDLE

#define SLSR_PTI_BAUD_RATE                      2000000U

#define SLSR_DEFAULT_POWER                      100U

// XXX: It's assumed that the STF is 4 symbols long and the LTF is
// 2 symbols long, giving a leading time of (4+2)*120=720 usecs.
#define SLSR_OFDM_LEADING_TIME                  720U

#define SLSR_INVALID_RSSI                       (-128)            ///< Indicates that some error happened during RSSI measurement or no value is ready at this time.

/***************************************************************************//**
 * @anchor slsr_radio_results
 * @name Results
 * Radio-specific results
 ******************************************************************************/
///@{

/***************************************************************************//**
 * @brief
 *  RADIO result type. (see @ref slsr_radio_results "Results" for the list)
 ******************************************************************************/
typedef unsigned int slsr_radio_result_t;

#define SLSR_RADIO_INVALID                      0x00U       ///< The command or some of its parameters are invalid.
#define SLSR_RADIO_SUCCESS                      0x01U       ///< The command has executed successfully.
#define SLSR_RADIO_READY                        0x02U       ///< Internal status, mostly for timeout detection.
#define SLSR_RADIO_ERROR_GENERAL                0x03U       ///< Some general error has happened.
#define SLSR_RADIO_ERROR_BUSY                   0x04U       ///< The radio is busy.
#define SLSR_RADIO_ERROR_CHANNEL                0x05U       ///< The specified channel is invalid.
#define SLSR_RADIO_ERROR_CHANNEL_TIME           0x06U       ///< The specified channel is invalid or it's already too late for scheduling.
#define SLSR_RADIO_ERROR_RX_FILTERED            0x07U       ///< An incoming packet has been filtered.
#define SLSR_RADIO_ERROR_RX_OVERFLOW            0x08U       ///< The RX FIFO has overflowed.
#define SLSR_RADIO_ERROR_RX_FRAME               0x09U       ///< An incoming packet is corrupted.
#define SLSR_RADIO_ERROR_RX_ABORTED             0x0AU       ///< An incoming packet was aborted.
#define SLSR_RADIO_ERROR_RX_MISSED              0x0BU       ///< Failed to receive a packet.
#define SLSR_RADIO_ERROR_RX_TIMEOUT             0x0CU       ///< Failed to receive a packet.
#define SLSR_RADIO_ERROR_RX_WINDOW              0x0DU       ///< Failed to receive a packet.
#define SLSR_RADIO_ERROR_TX_UNDERFLOW           0x0EU       ///< The outgoing packet is truncated.
#define SLSR_RADIO_ERROR_TX_ABORTED             0x0FU       ///< An outgoing packet was aborted.
#define SLSR_RADIO_ERROR_TX_BLOCKED             0x10U       ///< Failed to transmit a packet (a reception is ongoing).
#define SLSR_RADIO_ERROR_TX_MISSED              0x11U       ///< Failed to transmit a packet.
#define SLSR_RADIO_ERROR_TX_OVERFLOW            0x12U       ///< There is no more room in the TX FIFO while no TX operation is ongoing.
#define SLSR_RADIO_SUCCESS_CRC_ERROR            0x13U       ///< Received something but the CRC check failed.
#define SLSR_RADIO_ERROR_INTERNAL               0x80U       ///< An internal error happened, the stack shall be reset using @ref slsr_radio_reset().
#define SLSR_RADIO_PACKET_DROPPED               0x81U       ///< A packet has been dropped. This error is for internal use only, shall not be propagated to the application.
#define SLSR_RADIO_PENDING                      0xFFU       ///< Internal status bit representing that a response for a command has been scheduled.
#define SLSR_RADIO_EXTENDED_MASK                0xFF00U     ///< Indicates that the value is not a length, but an embedded status code.
#define SLSR_RADIO_PENDING_EXTENDED             (SLSR_RADIO_EXTENDED_MASK | SLSR_RADIO_PENDING)

///@}

/***************************************************************************//**
 * @addtogroup slsr_radio_interrupts Radio interrupts
 * @{
 ******************************************************************************/

/***************************************************************************//**
 * @brief
 *  Radio interrupt type
 ******************************************************************************/

#define SLSR_RX_COMPLETE                        (1U << 1U)  ///< An incoming packet has completed, ready to provide RX status.
#define SLSR_TX_COMPLETE                        (1U << 2U)  ///< An outgoing packet has completed, ready to provide TX status.
#define SLSR_NEED_CALIB                         (1U << 3U)  ///< Calibration is required.

/** @} (end addtogroup slsr_radio_interrupts) */

#define SLSR_PKBUFF_HEADROOM                    24U         ///< Maximum header length to be handled, including the PHR and the application header.
#define SLSR_PKBUFF_MAX_PAYLOAD                 255U        ///< Maximum payload size to be handled. The complete packet must still fit in the limit implied by the PHR.
#define SLSR_PKBUFF_ENTRIES                     16U         ///< Maximum number of packet buffers to handle.

#define SLSR_PKBUFF_MAX_LENGTH                  (SLSR_PKBUFF_HEADROOM + SLSR_PKBUFF_MAX_PAYLOAD)

typedef struct slsr_pkbuff {
  uint8_t *buf;
  uint16_t head;
  uint16_t tail;
  uint32_t start_ts;
  uint32_t end_ts;
  uint32_t dur;
  slsr_radio_result_t result;
  int8_t rssi;
  uint8_t lqi;
} slsr_pkbuff_t;

/***************************************************************************//**
 * @brief
 *  Test stream modes
 ******************************************************************************/
typedef enum slsr_test_stream {
  SLSR_TEST_STREAM_CW,                                      ///< An unmodulated carrier wave.
  SLSR_TEST_STREAM_PN9,                                     ///< PN9 byte sequence.
  SLSR_TEST_STREAM_10101010,                                ///< 10101010 sequence.
  SLSR_TEST_STREAM_CW_PHASENOISE,                           ///< An unmodulated carrier wave with no change to PLL BW.
  SLSR_TEST_STREAM_RAMP,                                    ///< Ramp sequence starting at a different offset for consecutive packets. Only available for some modulations. Fall back to @ref SLSR_TEST_STREAM_PN9 if not available.
  SLSR_TEST_STREAM_CW_SHIFTED,                              ///< An unmodulated carrier wave not centered on DC but shifted roughly by channel_bandwidth/6 allowing an easy check of the residual DC. Only available for OFDM PA. Fall back to @ref SLSR_TEST_STREAM_CW_PHASENOISE if not available.
  SLSR_TEST_STREAM_10001000,                                ///< 10001000 sequence.

  SLSR_TEST_STREAM_LAST,                                    ///< Number of supported test stream modes.
} slsr_test_stream_t;

/***************************************************************************//**
 * @brief
 *  LNA State
 ******************************************************************************/
typedef enum slsr_lna_state {
  SLSR_LNA_OFF = 0,                                         ///< Keep LNA disabled.
  SLSR_LNA_ON,                                              ///< Keep LNA enabled.
  SLSR_LNA_AUTO,                                            ///< Let the radio stack manage LNA state automatically.
} slsr_lna_state_t;

/***************************************************************************//**
 * @brief
 *  Supported PA types
 ******************************************************************************/
typedef enum slsr_pa_type {
  SLSR_PA_TYPE_NONE,                                        ///< No PA available.
  SLSR_PA_TYPE_SUBGHZ,                                      ///< Sub-GHz PA path.
  SLSR_PA_TYPE_2P4GHZ,                                      ///< 2.4 GHz PA path.
  SLSR_PA_TYPE_OFDM,                                        ///< OFDM-capable PA path.

  SLSR_PA_TYPE_LAST,                                        ///< Number of supported PA types.
} slsr_pa_type_t;

/***************************************************************************//**
 * @brief
 *  Information about a supported PA.
 ******************************************************************************/
typedef struct slsr_pa_info {
  slsr_pa_type_t pa_type;                                   ///< Type of the given PA.
  int16_t min_power;                                        ///< Minimum power supported by the given PA.
  int16_t max_power;                                        ///< Maximum power supported by the given PA.
} slsr_pa_info_t;

/***************************************************************************//**
 * @brief
 *  Names of the supported PAs.
 ******************************************************************************/
extern const char * const slsr_pa_names[SLSR_PA_TYPE_LAST];

extern volatile int16_t radio_tx_power;                     ///< Current TX power.

/***************************************************************************//**
 * @brief
 *  Initialize the RADIO module
 *
 * @return
 *  Result of the operation.
 ******************************************************************************/
slsr_radio_result_t slsr_radio_init(void);

/***************************************************************************//**
 * @brief
 *  Calibrate the radio hardware
 *
 * @return
 *  Result of the operation.
 ******************************************************************************/
SL_RAMFUNC_DECLARATOR
slsr_radio_result_t slsr_radio_calibrate(void);

/***************************************************************************//**
 * @brief
 *  Reset the radio stack
 *
 * @return
 *  The result of the command execution
 *
 * @note
 *  This is not a full HW reset, but just tries to get the radio stack into
 *  a functional state after something went wrong.
 ******************************************************************************/
slsr_radio_result_t slsr_radio_reset(void);

/***************************************************************************//**
 * @brief
 *  Switch to a channel
 *
 * @param[in] phy
 *  PHY to switch to
 *
 * @param[in] channel
 *  Channel number to switch to
 *
 * @return
 *  The result of the command execution
 *
 * @note
 *  Switching channel may trigger a calibration flow depending on radio state.
 ******************************************************************************/
SL_RAMFUNC_DECLARATOR slsr_radio_result_t slsr_set_channel(uint8_t phy,
                                                           uint16_t channel);

/***************************************************************************//**
 * @brief
 *  Get the radio into idle state, optionally aborting any ongoing operations
 *
 * @param[in] abort
 *  true if abort is requested
 *
 * @return
 *  The result of the command execution
 ******************************************************************************/
slsr_radio_result_t slsr_radio_idle(bool abort);

/***************************************************************************//**
 * @brief
 *  Set TX power.
 *
 * @param[in] power
 *  Power in cBm (0.1 dBm)
 *
 * @return
 *  The result of the command execution
 ******************************************************************************/
slsr_radio_result_t slsr_set_tx_power(int power);

/***************************************************************************//**
 * @brief
 *  Get TX power.
 *
 * @param[out] power
 *  Power in cBm (0.1 dBm)
 *
 * @return
 *  The result of the command execution
 ******************************************************************************/
slsr_radio_result_t slsr_get_tx_power(int *power);

/***************************************************************************//**
 * @brief
 *  Return the TX power limits.
 *
 * @param[inout] pa_count
 *  Number of PAs supported
 *
 * @param[out] pa_info
 *  Info about the supported PAs.
 *
 * @return
 *  The result of the command execution
 *
 * @note
 *  On function call, the pa_count shall contain the maximum number of PAs the
 *  pa_info array can hold.
 ******************************************************************************/
slsr_radio_result_t slsr_tx_power_limits(unsigned int *pa_count, slsr_pa_info_t *pa_info);

/***************************************************************************//**
 * @brief
 *  Start transmitting a static packet immediately
 *
 * @param[in] payload
 *  Pointer to the payload to transmit
 *
 * @param[in] length
 *  Length of the payload to transmit
 *
 * @return
 *  The result of the command execution
 *
 * @note
 *  Static packet transmission uses a single statically allocated global FIFO.
 *
 *  The packet might be empty (payload = NULL and length = 0) in case of some
 *  data has already been preloaded by @ref slsr_load_data().
 *  The result of the transmission is reported to the application via the
 *  @ref slsr_static_packet_sent() callback.
 ******************************************************************************/
SL_RAMFUNC_DECLARATOR slsr_radio_result_t slsr_start_tx_static(const uint8_t *payload, uint16_t length);

/***************************************************************************//**
 * @brief
 *  Schedule a static packet for transmission
 *
 * @param[in] payload
 *  Pointer to the payload to transmit
 *
 * @param[in] length
 *  Length of the payload to transmit
 *
 * @param[in] ts
 *  Timestamp to start the transmission
 *
 * @return
 *  The result of the command execution
 *  @ref SLSR_RADIO_ERROR_CHANNEL_TIME usually means that the specified timestamp has
 *  already passed or it's too late to configure the scheduling.
 *
 * @note
 *  Static packet transmission uses a single statically allocated global FIFO.
 *
 *  The packet might be empty (payload = NULL and length = 0) in case of some
 *  data has already been preloaded by @ref slsr_load_data().
 *  The result of the transmission is reported to the application via the
 *  @ref slsr_static_packet_sent() callback.
 ******************************************************************************/
SL_RAMFUNC_DECLARATOR slsr_radio_result_t slsr_schedule_tx_static(const uint8_t *payload, uint16_t length, uint32_t ts);

/***************************************************************************//**
 * @brief
 *  Start transmitting a packet immediately in direct mode
 *
 * @param[in] buf
 *  Pointer to the packet buffer to transmit
 *
 * @return
 *  The result of the command execution
 *
 * @note
 *  The packet is sent by overriding the default collecting TX FIFO.
 *  Once this function is called, it is illegal to call the static TX variants and
 *  @ref slsr_load_data() until the stack has been reset.
 *  The result of the transmission is reported to the application via the
 *  @ref slsr_packet_sent() callback.
 ******************************************************************************/
SL_RAMFUNC_DECLARATOR slsr_radio_result_t slsr_start_tx(slsr_pkbuff_t *buf);

/***************************************************************************//**
 * @brief
 *  Schedule a packet for transmission in direct mode
 *
 * @param[in] buf
 *  Pointer to the packet buffer to transmit
 *
 * @param[in] ts
 *  Timestamp to start the transmission
 *
 * @return
 *  The result of the command execution
 *  @ref SLSR_RADIO_ERROR_CHANNEL_TIME usually means that the specified timestamp has
 *  already passed or it's too late to configure the scheduling.
 *
 * @note
 *  The packet is sent by overriding the default collecting TX FIFO.
 *  Once this function is called, it is illegal to call the static TX variants and
 *  @ref slsr_load_data() until the stack has been reset.
 *  The result of the transmission is reported to the application via the
 *  @ref slsr_packet_sent() callback.
 ******************************************************************************/
SL_RAMFUNC_DECLARATOR slsr_radio_result_t slsr_schedule_tx(slsr_pkbuff_t *buf, uint32_t ts);

/***************************************************************************//**
 * @brief
 *  Preload or append data to the TX FIFO
 *
 * @param[in] payload
 *  Pointer to the payload to preload/append
 *
 * @param[in] length
 *  Length of the payload to preload/append
 *
 * @return
 *  The result of the command execution
 *
 * @note
 *  If it's already too late append the data, an error is going to be returned.
 ******************************************************************************/
SL_RAMFUNC_DECLARATOR slsr_radio_result_t slsr_load_data(const uint8_t *payload, uint16_t length);

/***************************************************************************//**
 * @brief
 *  Start packet reception immediately
 *
 * @return
 *  The result of the command execution
 *
 * @note
 *  Received packets are reported to the application via the
 *  @ref slsr_packet_received() callback.
 ******************************************************************************/
SL_RAMFUNC_DECLARATOR slsr_radio_result_t slsr_start_rx(void);

/***************************************************************************//**
 * @brief
 *  Open an RX window for packet reception at a specified time
 *
 * @param[in] ts
 *  Radio timestamp to open the window at
 *
 * @param[in] window
 *  Width of the RX window in radio ticks
 *
 * @return
 *  The result of the command execution
 *
 * @note
 *  The given start time and window width are radio time,
 *  not to be confused by the local time. A reference time could be acquired
 *  from the radio callbacks (received/transmitted packets' start and end times).
 *  The start time and window width shall take the time skew between the
 *  transmitter's and the receiver's clock into consideration.
 *  The initial window must be wide enough to the receive the preamble and the
 *  syncword of an incoming packet to keep the window open for receiving the
 *  rest of the packet.
 *  Received packets are reported to the application through the
 *  @ref slsr_packet_received() callback.
 ******************************************************************************/
SL_RAMFUNC_DECLARATOR slsr_radio_result_t slsr_schedule_rx(uint32_t ts, uint32_t window);

/***************************************************************************//**
 * @brief
 *  Open an RX window for packet reception immediately
 *
 * @param[in] timeout
 *  Width of the RX window in radio ticks
 *
 * @return
 *  The result of the command execution
 *
 * @note
 *  The window width shall take the time skew between the transmitter's and
 *  the receiver's clock into consideration.
 *  The initial window must be wide enough to the receive the preamble and the
 *  syncword of an incoming packet to keep the window open for receiving the
 *  rest of the packet.
 *  Received packets are reported to the application through the
 *  @ref slsr_packet_received() callback.
 ******************************************************************************/
SL_RAMFUNC_DECLARATOR slsr_radio_result_t slsr_start_rx_timeout(uint32_t timeout);

/***************************************************************************//**
 * @brief
 *  Set a timeout for normal packet reception
 *
 * @param[in] timeout
 *  The requested timeout in radio ticks
 *
 * @return
 *  The result of the command execution
 ******************************************************************************/
slsr_radio_result_t slsr_set_rx_timeout(uint32_t timeout);

/***************************************************************************//**
 * @brief
 *  Set a timeout for the autoreceive ACK mode
 *
 * @param[in] timeout
 *  The requested timeout in radio ticks
 *
 * @return
 *  The result of the command execution
 ******************************************************************************/
slsr_radio_result_t slsr_set_ack_timeout(uint32_t timeout);

/***************************************************************************//**
 * @brief
 *  Flush the TX FIFO
 *
 * @return
 *  The result of the command execution
 *
 * @note
 *  Could be called for clearing data sent previously by @ref slsr_load_data(),
 *  but only before any actual transmission has been started or scheduled,
 *  otherwise the results are unpredictable.
 ******************************************************************************/
slsr_radio_result_t slsr_flush_tx(void);

/***************************************************************************//**
 * @brief
 *  Start a test stream on the current channel
 *
 * @param[in] mode
 *  Test stream mode (see sl_rail_stream_mode_t)
 *
 * @return
 *  The result of the command execution
 ******************************************************************************/
slsr_radio_result_t slsr_test_stream(uint8_t mode);

/***************************************************************************//**
 * @brief
 *  Enable or disable the Packet Trace Interface
 *
 * @param[in] enable
 *  True if PTI shall be enabled
 *
 * @return
 *  The result of the command execution
 ******************************************************************************/
slsr_radio_result_t slsr_config_pti(bool enable);

/***************************************************************************//**
 * @brief
 *  Configure the RSSI offset
 *
 * @param[in] rssi_offset
 *  The RSSI offset to configure
 *
 * @return
 *  The result of the command execution
 ******************************************************************************/
slsr_radio_result_t slsr_rssi_offset(int8_t rssi_offset);

/***************************************************************************//**
 * @brief
 *  Return the 32-bit radio time
 *
 * @param[out] ts
 *  The 32-bit timestamp
 *
 * @return
 *  The result of the command execution
 ******************************************************************************/
slsr_radio_result_t slsr_get_radio_time(uint32_t *ts);

/***************************************************************************//**
 * @brief
 *  Return the 63-bit radio time
 *
 * @param[out] ts
 *  The 63-bit timestamp
 *
 * @return
 *  The result of the command execution
 ******************************************************************************/
slsr_radio_result_t slsr_get_radio_time64(uint64_t *ts);

/***************************************************************************//**
 * @brief
 *  Set the 63-bit radio time
 *
 * @param[in] ts
 *  The 63-bit timestamp to set
 *
 * @return
 *  The result of the command execution
 ******************************************************************************/
slsr_radio_result_t slsr_set_radio_time64(uint64_t ts);

/***************************************************************************//**
 * @brief
 *  Extend a 32-bit radio timestamp to 63-bit
 *
 * @param[out] tsext
 *  The 63-bit timestamp
 *
 * @param[in] ts
 *  The 32-bit timestamp to extend
 *
 * @return
 *  The result of the command execution
 *
 * @note
 *  The timestamp is expected and assumed to be in the past, obtained as a
 *  result of a TX/RX operation or a previous call to @ref slsr_get_radio_time().
 ******************************************************************************/
slsr_radio_result_t slsr_extend_radio_time(uint64_t *tsext, uint32_t ts);

/***************************************************************************//**
 * @brief
 *  Get the current RSSI
 *
 * @return
 *  The RSSI value in 0.25 dBm units.
 ******************************************************************************/
int16_t slsr_get_rssi(void);

/***************************************************************************//**
 * @brief
 *  Allocate a packet buffer
 *
 * @return
 *  Pointer to the packet buffer
 ******************************************************************************/
SL_RAMFUNC_DECLARATOR slsr_pkbuff_t *slsr_pkbuff_alloc(void);

/***************************************************************************//**
 * @brief
 *  Release a packet buffer
 *
 * @param[in] buf
 *  Pointer to the packet buffer
 *
 * @return
 *  Status of the operation.
 ******************************************************************************/
SL_RAMFUNC_DECLARATOR slsr_radio_result_t slsr_pkbuff_release(slsr_pkbuff_t *buf);

/***************************************************************************//**
 * @brief
 *  Return a pointer to the contents of a packet buffer
 *
 * @param[in] buf
 *  Pointer to the packet buffer
 *
 * @return
 *  Pointer to the start of the data.
 ******************************************************************************/
__STATIC_INLINE uint8_t *slsr_pkbuff_start(const slsr_pkbuff_t *buf)
{
  if (buf) {
    return &buf->buf[buf->head];
  }

  return NULL;
}

/***************************************************************************//**
 * @brief
 *  Return the length of the contents of a packet buffer
 *
 * @param[in] buf
 *  Pointer to the packet buffer
 *
 * @return
 *  Length of the contents.
 ******************************************************************************/
__STATIC_INLINE uint16_t slsr_pkbuff_length(const slsr_pkbuff_t *buf)
{
  if (buf) {
    return (uint16_t)(buf->tail - buf->head);
  }

  return 0;
}

/***************************************************************************//**
 * @brief
 *  Return the available payload space of a packet buffer
 *
 * @param[in] buf
 *  Pointer to the packet buffer
 *
 * @return
 *  Length of available space.
 ******************************************************************************/
__STATIC_INLINE uint16_t slsr_pkbuff_avail(const slsr_pkbuff_t *buf)
{
  if (buf) {
    return (uint16_t)(SLSR_PKBUFF_MAX_LENGTH - buf->tail);
  }

  return 0;
}

/***************************************************************************//**
 * @brief
 *  Return the available payload space of a packet buffer,
 *  leave room for trailing bytes (for CRC, etc...)
 *
 * @param[in] buf
 *  Pointer to the packet buffer
 *
 * @param[in] trail
 *  Trailing bytes to leave free at the end
 *
 * @return
 *  Length of available space.
 ******************************************************************************/
__STATIC_INLINE uint16_t slsr_pkbuff_avail_trail(const slsr_pkbuff_t *buf, unsigned int trail)
{
  if (buf) {
    unsigned int end = (unsigned int)buf->tail + trail;

    if (end <= SLSR_PKBUFF_MAX_LENGTH) {
      return (uint16_t)(SLSR_PKBUFF_MAX_LENGTH - end);
    }
  }

  return 0;
}

/***************************************************************************//**
 * @brief
 *  Prepare to put data at the end of the buffer
 *
 * @param[in] buf
 *  Pointer to the packet buffer
 *
 * @param[in] len
 *  Length of new data to push
 *
 * @return
 *  Pointer to the area of the new data.
 ******************************************************************************/
__STATIC_INLINE uint8_t *slsr_pkbuff_push(slsr_pkbuff_t *buf, unsigned int len)
{
  if (buf && len <= slsr_pkbuff_avail(buf)) {
    uint8_t *ret = &buf->buf[buf->tail];

    buf->tail = (uint16_t)(buf->tail + len);

    return ret;
  }

  return NULL;
}

/***************************************************************************//**
 * @brief
 *  Prepare to put header data at the beginning of the buffer
 *
 * @param[in] buf
 *  Pointer to the packet buffer
 *
 * @param[in] len
 *  Length of new header to push
 *
 * @return
 *  Pointer to the area of the new data.
 ******************************************************************************/
__STATIC_INLINE uint8_t *slsr_pkbuff_pull(slsr_pkbuff_t *buf, unsigned int len)
{
  if (buf && len <= buf->head) {
    buf->head = (uint16_t)(buf->head - len);

    return &buf->buf[buf->head];
  }

  return NULL;
}

/***************************************************************************//**
 * @brief
 *  Skip the header data
 *
 * @param[in] buf
 *  Pointer to the packet buffer
 *
 * @param[in] skip
 *  Number of bytes to skip from the beginning of packet buffer to remove
 *  the header.
 *
 * @return
 *  Pointer to the new start of the data
 ******************************************************************************/
__STATIC_INLINE uint8_t *slsr_pkbuff_shift(slsr_pkbuff_t *buf, unsigned int skip)
{
  if (buf && skip <= (uint16_t)(buf->tail - buf->head)) {
    buf->head = (uint16_t)(buf->head + skip);

    return &buf->buf[buf->head];
  }

  return NULL;
}

/***************************************************************************//**
 * @brief
 *  Remove bytes from the end
 *
 * @param[in] buf
 *  Pointer to the packet buffer
 *
 * @param[in] rollback
 *  Number of bytes to remove from the payload's tail
 *
 * @return
 *  The new length
 ******************************************************************************/
__STATIC_INLINE unsigned int slsr_pkbuff_remove(slsr_pkbuff_t *buf, unsigned int rollback)
{
  if (buf && rollback <= (uint16_t)(buf->tail - buf->head)) {
    buf->tail = (uint16_t)(buf->tail - rollback);

    return (uint16_t)(buf->tail - buf->head);
  }

  return 0;
}

/***************************************************************************//**
 * @brief
 *  Process action routine of the radio
 *
 * @return
 *  true if an error has been detected
 ******************************************************************************/
SL_RAMFUNC_DECLARATOR bool slsr_radio_process(void);

/***************************************************************************//**
 * @brief
 *  Callback to be invoked when a static packet has been transmitted
 *
 * @details
 *  Called by @ref slsr_radio_process() if a TX result is available for a former transmission.
 *
 * @param[in] result
 *  Result of the transmission
 *
 * @param[in] start_ts
 *  Start time of the transmission
 *
 * @param[in] end_ts
 *  End time of the transmission
 *
 * @param[in] dur
 *  Duration of the transmission
 *
 * @note
 *  Static packet transmission uses a single statically allocated global FIFO.
 ******************************************************************************/
SL_RAMFUNC_DECLARATOR
void slsr_static_packet_sent(slsr_radio_result_t result,
                             uint32_t start_ts, uint32_t end_ts, uint32_t dur);

/***************************************************************************//**
 * @brief
 *  Callback to be invoked when a packet has been sent
 *
 * @details
 *  Called by @ref slsr_radio_process() if a TX result is available for a former transmission.
 *
 * @param[in] result
 *  Result of the transmission
 *
 * @param[in] buf
 *  Pointer to the packet buffer containing the sent packet
 *
 * @note
 *  The returned packet buffer was originally provided by the application, and it is
 *  up to the application to decide how the packet buffer should be handled.
 *  If it was allocated using @ref slsr_pkbuff_alloc(), then it shall be released by
 *  calling @ref slsr_pkbuff_release() if it's not needed anymore.
 ******************************************************************************/
SL_RAMFUNC_DECLARATOR
void slsr_packet_sent(slsr_radio_result_t result, slsr_pkbuff_t *buf);

/***************************************************************************//**
 * @brief
 *  Callback to be invoked when a packet has been received
 *
 * @details
 *  Called by @ref slsr_radio_process() if an RX result is available for a former reception.
 *
 * @param[in] result
 *  Result of the reception
 *
 * @param[in] buf
 *  Pointer to the packet buffer containing the received packet
 *
 * @note
 *  The returned packet buffer is owned by the callback and must be given back
 *  to the radio stack by calling @ref slsr_pkbuff_release() if it's not needed
 *  anymore.
 ******************************************************************************/
SL_RAMFUNC_DECLARATOR
void slsr_packet_received(slsr_radio_result_t result, slsr_pkbuff_t *buf);

/***************************************************************************//**
 * @brief
 *  Callback to do the calibration of the radio hardware
 *
 * @details
 *  Called by @ref slsr_radio_process() if a calibration is required.
 *
 * @note
 *  To handle this request, the application shall call @ref slsr_radio_calibrate().
 *  It can be done any time, for example before starting an RX/TX operation or
 *  after the operation has completed. Keep in mind that it could be a
 *  lengthy process and might affect the application's scheduling, so it's best
 *  done when the effect on the scheduling is minimal and it is recommended to
 *  do it in the TX completion callback, before scheduling the next TX/RX.
 *  A reset invokes the calibration automatically, so does putting the radio
 *  into idle or requesting a channel switch.
 *  Also in case this callback is not overridden, the default one does the
 *  calibration immediately as soon as it was requested.
 ******************************************************************************/
SL_RAMFUNC_DECLARATOR
void slsr_radio_request_calibration(void);

/** @} (end addtogroup radio) */

#ifdef __cplusplus
}
#endif

#endif
