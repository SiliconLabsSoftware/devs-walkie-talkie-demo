/***************************************************************************//**
 * @file radio.c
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

#include "radio.h"

#include "system.h"
#include "common_tools.h"
#include "lqueue.h"
#include "wake_lock.h"

#include <sl_core.h>
#include <em_ramfunc.h>

#include <sl_gpio.h>
#include <sl_hal_gpio.h>
#include <sl_hal_prs.h>
#include <em_prs.h>

#include <sl_rail_types.h>
#include <sl_rail.h>
#include <sl_rail_util_pa_conversions.h>

#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdatomic.h>
#include <stdio.h>
#include <inttypes.h>

#include "rail_config.h"
#include "pin_config.h"
#include "wake_lock_config.h"
#include "radio_config.h"

#include <sl_rail_util_pa_config.h>

/***************************************************************************//**
 * @addtogroup radio RADIO module
 * @{
 ******************************************************************************/

#define RADIO_TIME_WRAP_31_BIT_SHIFT      31U
#define RADIO_TIME_WRAP_31_BIT_MASK       (1U << RADIO_TIME_WRAP_31_BIT_SHIFT)

#define PTI_MODE_INDEX                    0U
#define PHY_MODE_INDEX                    1U
#define PHY_MODE_SHIFT                    4U
#define PHY_MODE_OFDM1                    0x02U
#define PHY_MODE_OFDM4                    0x05U
#define SUBGHZ_LIMIT                      1000000000U

/** @brief RX completion entry. */
typedef struct {
  sl_rail_rx_packet_handle_t handle;
  sl_rail_rx_packet_info_t info;
  slsr_radio_result_t result;
  uint32_t rx_start;
  uint32_t rx_end;
  int8_t rssi;
  uint8_t lqi;
} rx_completion_entry_t;

const char * const slsr_pa_names[SLSR_PA_TYPE_LAST] = {
  "NONE",
  "SubGhz",
  "2.4 GHz",
  "OFDM",
};

#if defined(TX_ACTIVE_PORT) && defined(TX_ACTIVE_PIN) && defined(TX_ACTIVE_PRS)
static const sl_gpio_t gpio_tx_active = {
  .port = TX_ACTIVE_PORT,
  .pin = TX_ACTIVE_PIN,
};

static const sl_hal_prs_async_channel_init_t prs_tx_active = {
  .channel = TX_ACTIVE_PRS,
  .logic = SL_HAL_PRS_LOGIC_A,
  .producer_signal = PRS_ASYNC_RACL_TX,
  .consumer_event = SL_HAL_PRS_CONSUMER_NONE,
};
#endif

#if defined(RX_ACTIVE_PORT) && defined(RX_ACTIVE_PIN) && defined(RX_ACTIVE_PRS)
static const sl_gpio_t gpio_rx_active = {
  .port = RX_ACTIVE_PORT,
  .pin = RX_ACTIVE_PIN,
};

static const sl_hal_prs_async_channel_init_t prs_rx_active = {
  .channel = RX_ACTIVE_PRS,
  .logic = SL_HAL_PRS_LOGIC_A,
  .producer_signal = PRS_ASYNC_RACL_RX,
  .consumer_event = SL_HAL_PRS_CONSUMER_NONE,
};
#endif

#if defined(TX_CALL_PORT) && defined(TX_CALL_PIN)
static const sl_gpio_t gpio_tx_call = {
  .port = TX_CALL_PORT,
  .pin = TX_CALL_PIN,
};
#endif

#if defined(RX_COMPLETE_PORT) && defined(RX_COMPLETE_PIN)
static const sl_gpio_t gpio_rx_complete = {
  .port = RX_COMPLETE_PORT,
  .pin = RX_COMPLETE_PIN,
};
#endif

#if defined(TX_COMPLETE_PORT) && defined(TX_COMPLETE_PIN)
static const sl_gpio_t gpio_tx_complete = {
  .port = TX_COMPLETE_PORT,
  .pin = TX_COMPLETE_PIN,
};
#endif

#if defined(TX_SYNCSENT_PORT) && defined(TX_SYNCSENT_PIN) && defined(TX_SYNCSENT_PRS)
static const sl_gpio_t gpio_tx_syncsent = {
  .port = TX_SYNCSENT_PORT,
  .pin = TX_SYNCSENT_PIN,
};

static const sl_hal_prs_async_channel_init_t prs_tx_syncsent = {
  .channel = TX_SYNCSENT_PRS,
  .logic = SL_HAL_PRS_LOGIC_A,
  .producer_signal = PRS_ASYNC_MODEMH_SYNCSENT,
  .consumer_event = SL_HAL_PRS_CONSUMER_NONE,
};
#endif

#if defined(RX_FRAMEDET_PORT) && defined(RX_FRAMEDET_PIN) && defined(RX_FRAMEDET_PRS)
static const sl_gpio_t gpio_rx_framedet = {
  .port = RX_FRAMEDET_PORT,
  .pin = RX_FRAMEDET_PIN,
};

static const sl_hal_prs_async_channel_init_t prs_rx_framedet = {
  .channel = RX_FRAMEDET_PRS,
  .logic = SL_HAL_PRS_LOGIC_A,
  .producer_signal = PRS_ASYNC_MODEML_FRAMEDET,
  .consumer_event = SL_HAL_PRS_CONSUMER_NONE,
};
#endif

#if defined(RX_PREDET_PORT) && defined(RX_PREDET_PIN) && defined(RX_PREDET_PRS)
static const sl_gpio_t gpio_rx_predet = {
  .port = RX_PREDET_PORT,
  .pin = RX_PREDET_PIN,
};

static const sl_hal_prs_async_channel_init_t prs_rx_predet = {
  .channel = RX_PREDET_PRS,
  .logic = SL_HAL_PRS_LOGIC_A,
  .producer_signal = PRS_ASYNC_MODEM_PREDET,
  .consumer_event = SL_HAL_PRS_CONSUMER_NONE,
};
#endif

#if defined(RX_TIMDET_PORT) && defined(RX_TIMDET_PIN) && defined(RX_TIMDET_PRS)
static const sl_gpio_t gpio_rx_timdet = {
  .port = RX_TIMDET_PORT,
  .pin = RX_TIMDET_PIN,
};

static const sl_hal_prs_async_channel_init_t prs_rx_timdet = {
  .channel = RX_TIMDET_PRS,
  .logic = SL_HAL_PRS_LOGIC_A,
  .producer_signal = PRS_ASYNC_MODEMH_TIMDET,
  .consumer_event = SL_HAL_PRS_CONSUMER_NONE,
};
#endif

#if defined(RADIO_ACTIVE_PORT) && defined(RADIO_ACTIVE_PIN) && defined(RADIO_ACTIVE_PRS)
static const sl_gpio_t gpio_radio_active = {
  .port = RADIO_ACTIVE_PORT,
  .pin = RADIO_ACTIVE_PIN,
};

static const sl_hal_prs_async_channel_init_t prs_radio_active = {
  .channel = RADIO_ACTIVE_PRS,
  .logic = SL_HAL_PRS_LOGIC_A,
  .producer_signal = PRS_ASYNC_RACL_ACTIVE,
  .consumer_event = SL_HAL_PRS_CONSUMER_NONE,
};
#endif

/** @brief The radio handle. */
static sl_rail_handle_t rail_handle = SL_RAIL_EFR32_HANDLE;

/** @brief Current calibration values. */
static sl_rail_cal_values_t cal_values = SL_RAIL_CAL_VALUES_UNINIT;

/** @brief Handle 31-bit time wrap-arounds. */
static sl_rail_multi_timer_t wrap_timer;

/** @brief Handle 31-bit time wrap-arounds. */
static uint32_t next_time_wrap;

/** @brief RX FIFO of the radio. */
static SL_RAIL_DECLARE_FIFO_BUFFER(rx_fifo, SLSR_RX_FIFO_SIZE);
static sl_rail_packet_queue_entry_t rx_queue[SLSR_RX_PACKET_QUEUE_LENGTH];

/** @brief TX FIFO of the radio. */
static SL_RAIL_DECLARE_FIFO_BUFFER(tx_fifo, SLSR_TX_FIFO_SIZE);

/** @brief The current radio PHY. */
static volatile uint8_t radio_phy = 0;

/** @brief The current radio channel. */
static volatile uint16_t radio_channel = 0;

static volatile sl_rail_tx_power_t radio_power = SL_RAIL_UTIL_PA_POWER_DECI_DBM;

/** @brief When did the last packet transmission start. */
static volatile uint32_t tx_start = 0;

/** @brief When did the last packet transmission complete. */
static volatile uint32_t tx_end = 0;

/** @brief How long did the last packet transmission last. */
static volatile uint32_t tx_dur = 0;

/** @brief The last TX completion to report to the host. */
static atomic_uint tx_completion = SLSR_RADIO_INVALID;

/** @brief Is there a special TX stream generated? */
static volatile bool tx_stream = false;

/** @brief Direct TX in effect or not */
static volatile bool tx_direct = false;

/** @brief Direct TX in effect or not */
static slsr_pkbuff_t * volatile tx_direct_packet = NULL;

static atomic_uint radio_time_top;

/** @brief RX completion queue. */
static rx_completion_entry_t rx_completion_queue[SLSR_RX_COMPLETION_QUEUE_LENGTH];

/** @brief Pointer to the head of the RX completion queue. */
static volatile unsigned int rx_completion_queue_head = 0;

/** @brief Pointer to the tail of the RX completion queue. */
static volatile unsigned int rx_completion_queue_tail = 0;

/** @brief Entries in the RX completion queue. */
static volatile unsigned int rx_completion_queue_count = 0;

/** @brief Memory for packet buffers. */
static uint8_t pkbuff_mem[SLSR_PKBUFF_ENTRIES][SLSR_PKBUFF_MAX_LENGTH];

static slsr_pkbuff_t pkbuff_desc[SLSR_PKBUFF_ENTRIES];
static DECLARE_LQUEUE(free_list, SLSR_PKBUFF_ENTRIES);

static subsys_wake_lock_t radio_lock;

static atomic_uint radio_events;
static volatile bool internal_error = false;

void sl_railcb_assert_failed(sl_rail_handle_t railHandle,
                             sl_rail_assert_error_codes_t error_code,
                             int line)
{
  (void)railHandle;

  printf("RAIL ASSERT on line %d, error code: %" PRIu32 "\n", line, error_code);
}

// this is not strictly necessary if slsr_get_radio_time64() is called
// at least once per 35 minutes to not let the time wrap around unsupervised
// but cannot guarantee that in this use case
static void wrap_handler(sl_rail_multi_timer_t *tmr, sl_rail_time_t expectedTimeOfEvent,
                         void *cbArg)
{
  (void)expectedTimeOfEvent;
  sl_rail_status_t rs;

  // the top bit has changed, adjust the top value
  __atomic_fetch_add(&radio_time_top, 1, memory_order_acq_rel);

  // prepare for handling the next wrap
  next_time_wrap ^= RADIO_TIME_WRAP_31_BIT_MASK;
  rs = sl_rail_set_multi_timer(rail_handle, tmr, next_time_wrap, SL_RAIL_TIME_ABSOLUTE, &wrap_handler, cbArg);
  if (unlikely(rs != SL_RAIL_STATUS_NO_ERROR)) {
    internal_error = true;
  }
}

SL_RAMFUNC_DEFINITION_BEGIN
slsr_radio_result_t slsr_radio_calibrate(void)
{
  sl_rail_status_t rs;

  if (unlikely(internal_error)) {
    return SLSR_RADIO_ERROR_INTERNAL;
  }

  rs = sl_rail_calibrate(rail_handle, &cal_values, SL_RAIL_CAL_ALL_PENDING);
  if (unlikely(rs != SL_RAIL_STATUS_NO_ERROR)) {
    printf("%s: Failed to calibrate the radio (0x%08" PRIx32 ")\n", __func__, rs);

    return SLSR_RADIO_ERROR_GENERAL;
  }

  __atomic_fetch_and(&radio_events, ~SLSR_NEED_CALIB, memory_order_seq_cst);

  return SLSR_RADIO_SUCCESS;
}
SL_RAMFUNC_DEFINITION_END

/** @brief Remove all entries from the RX completion queue. */
static void slsr_clear_rx_completions(void)
{
  CORE_DECLARE_IRQ_STATE;

  __CORE_ENTER_CRITICAL();
  rx_completion_queue_head = 0;
  rx_completion_queue_tail = 0;
  rx_completion_queue_count = 0;

  for (unsigned int i = 0; i < SLSR_RX_COMPLETION_QUEUE_LENGTH; i++) {
    rx_completion_entry_t *completion = &rx_completion_queue[i];

    completion->result = SLSR_RADIO_INVALID;
  }

  __CORE_EXIT_CRITICAL();
}

static void sl_rail_util_on_event(sl_rail_handle_t railHandle, sl_rail_events_t events);

static void slsr_pkbuff_reinit(void)
{
  lqueue_discard(&free_list);

  for (unsigned int i = 0; i < SLSR_PKBUFF_ENTRIES; i++) {
    slsr_pkbuff_t *desc = &pkbuff_desc[i];

    desc->buf = pkbuff_mem[i];

    slsr_pkbuff_release(desc);
  }
}

SL_RAMFUNC_DEFINITION_BEGIN
slsr_pkbuff_t *slsr_pkbuff_alloc(void)
{
  return lqueue_pop(&free_list, false);
}
SL_RAMFUNC_DEFINITION_END

SL_RAMFUNC_DEFINITION_BEGIN
slsr_radio_result_t slsr_pkbuff_release(slsr_pkbuff_t *buf)
{
  if (unlikely(!buf)) {
    return SLSR_RADIO_ERROR_GENERAL;
  }

  buf->result = SLSR_RADIO_INVALID;
  buf->start_ts = buf->end_ts = buf->dur = 0;
  buf->head = buf->tail = SLSR_PKBUFF_HEADROOM;
  buf->rssi = SLSR_INVALID_RSSI;
  buf->lqi = 0;

  lqueue_push(&free_list, buf, false);

  return SLSR_RADIO_SUCCESS;
}
SL_RAMFUNC_DEFINITION_END

SL_RAMFUNC_DEFINITION_BEGIN
static void radio_on_channel_config_change(sl_rail_handle_t railHandle,
                                           const sl_rail_channel_config_entry_t *p_entry)
{
  (void) p_entry;
  sl_rail_tx_pa_mode_t current_pa_mode = sl_rail_get_pa_mode(railHandle); //from state
  sl_rail_tx_pa_mode_t new_pa_mode = sl_rail_get_pa_mode_from_channel_entry(railHandle); //from configs

  if (current_pa_mode == SL_RAIL_TX_PA_MODE_INVALID) {
    sl_rail_util_pa_post_init(railHandle, new_pa_mode);
  }

  if (current_pa_mode != new_pa_mode) {
    sl_rail_status_t status;

    status = sl_rail_set_tx_power_dbm_with_pa_mode(railHandle, radio_power, new_pa_mode);
    if (status != SL_RAIL_STATUS_NO_ERROR) {
      printf("%s: Failed to configure TX power (0x%08" PRIx32 ")\n", __func__, status);

      internal_error = true;
    }
  }
}
SL_RAMFUNC_DEFINITION_END

SL_RAMFUNC_DEFINITION_BEGIN
static slsr_radio_result_t slsr_set_channel_internal(uint8_t phy, uint16_t channel, bool force)
{
  const sl_rail_channel_config_t **configs = (const sl_rail_channel_config_t **)channelConfigs;
  const sl_rail_channel_config_t *channel_config;
  unsigned int phy_idx = phy;
  sl_rail_status_t rs = SL_RAIL_STATUS_INVALID_PARAMETER;

  while ((channel_config = *configs++) && phy_idx) {
    phy_idx--;
  }

  if (likely(channel_config)) {
    const sl_rail_channel_config_entry_t *config = channel_config->p_entries;

    for (unsigned int i = 0; i < channel_config->number_of_entries; i++) {
      if ((channel >= config->channel_number_start) && (channel <= config->channel_number_end)) {
        if (force || radio_phy != phy) {
          rs = sl_rail_config_channels(rail_handle, channel_config, radio_on_channel_config_change);
          if (rs != SL_RAIL_STATUS_NO_ERROR) {
            break;
          }

          radio_phy = phy;
          force = true;
        }

        if (force || radio_channel != channel) {
          rs = sl_rail_prepare_channel(rail_handle, channel);

          if (rs != SL_RAIL_STATUS_NO_ERROR) {
            break;
          }

          radio_channel = channel;
          printf("%s: Configured physical channel %u\n", __func__, radio_channel);
        }

        unsigned int pti_mode = config->p_stack_info[PTI_MODE_INDEX];

        rs = sl_rail_set_pti_protocol(rail_handle, (sl_rail_pti_protocol_t)pti_mode);
        if (rs != SL_RAIL_STATUS_NO_ERROR) {
          printf("%s: Failed to configure the protocol (0x%08" PRIx32 ")\n", __func__, rs);

          return SLSR_RADIO_ERROR_GENERAL;
        }

        return SLSR_RADIO_SUCCESS;
      }

      config++;
    }
  }

  printf("%s: Failed to select channel (0x%08" PRIx32 ")\n", __func__, rs);

  return SLSR_RADIO_ERROR_CHANNEL;
}
SL_RAMFUNC_DEFINITION_END

slsr_radio_result_t slsr_radio_init(void)
{
  sl_rail_config_t sl_rail_config = {
    .events_callback = &sl_rail_util_on_event,
    .p_rx_packet_queue = rx_queue,
    .rx_packet_queue_entries = SLSR_RX_PACKET_QUEUE_LENGTH,
    .p_rx_fifo_buffer = rx_fifo,
    .rx_fifo_bytes = SLSR_RX_FIFO_SIZE,
    .p_tx_fifo_buffer = tx_fifo,
    .tx_fifo_bytes = SLSR_TX_FIFO_SIZE,
    .tx_fifo_init_bytes = 0,
  };

  sl_rail_tx_data_config_t tx_data_config = {
    .tx_method = SL_RAIL_DATA_METHOD_PACKET_MODE,
    .tx_source = SL_RAIL_TX_DATA_SOURCE_PACKET_DATA,
  };

  sl_rail_rx_data_config_t rx_data_config = {
    .rx_method = SL_RAIL_DATA_METHOD_FIFO_MODE,
    .rx_source = SL_RAIL_RX_DATA_SOURCE_PACKET_DATA,
  };

  sl_rail_state_transitions_t tx_transitions = {
    .success = SLSR_TX_TRANSITION_SUCCESS,
    .error = SLSR_TX_TRANSITION_ERROR,
  };

  sl_rail_state_transitions_t rx_transitions = {
    .success = SLSR_RX_TRANSITION_SUCCESS,
    .error = SLSR_RX_TRANSITION_ERROR,
  };

  sl_rail_timer_sync_config_t timerSyncConfig = {
    .prs_channel = SL_RAIL_TIMER_SYNC_PRS_CHANNEL_DEFAULT,
    .rtcc_channel = SL_RAIL_TIMER_SYNC_RTCC_CHANNEL_DEFAULT,
#if WAKE_LOCK_ENABLE && WAKE_LOCK_USE_POWER_MANAGER
    .sleep = SL_RAIL_SLEEP_CONFIG_TIMERSYNC_ENABLED,
#else
    .sleep = SL_RAIL_SLEEP_CONFIG_TIMERSYNC_DISABLED,
#endif
  };

  sl_rail_status_t rs;
  slsr_radio_result_t ret;

#if defined(TX_ACTIVE_PORT) && defined(TX_ACTIVE_PIN) && defined(TX_ACTIVE_PRS)
  sl_hal_gpio_set_pin_mode(&gpio_tx_active, SL_GPIO_MODE_PUSH_PULL, false);
  sl_hal_prs_async_init_channel(&prs_tx_active);
  sl_hal_prs_pin_output(TX_ACTIVE_PRS, SL_HAL_PRS_TYPE_ASYNC, TX_ACTIVE_PORT, TX_ACTIVE_PIN);
#endif

#if defined(RX_ACTIVE_PORT) && defined(RX_ACTIVE_PIN) && defined(RX_ACTIVE_PRS)
  sl_hal_gpio_set_pin_mode(&gpio_rx_active, SL_GPIO_MODE_PUSH_PULL, false);
  sl_hal_prs_async_init_channel(&prs_rx_active);
  sl_hal_prs_pin_output(RX_ACTIVE_PRS, SL_HAL_PRS_TYPE_ASYNC, RX_ACTIVE_PORT, RX_ACTIVE_PIN);
#endif

#if defined(TX_CALL_PORT) && defined(TX_CALL_PIN)
  sl_hal_gpio_set_pin_mode(&gpio_tx_call, SL_GPIO_MODE_PUSH_PULL, false);
#endif

#if defined(RX_COMPLETE_PORT) && defined(RX_COMPLETE_PIN)
  sl_hal_gpio_set_pin_mode(&gpio_rx_complete, SL_GPIO_MODE_PUSH_PULL, false);
#endif

#if defined(TX_COMPLETE_PORT) && defined(TX_COMPLETE_PIN)
  sl_hal_gpio_set_pin_mode(&gpio_tx_complete, SL_GPIO_MODE_PUSH_PULL, false);
#endif

#if defined(TX_SYNCSENT_PORT) && defined(TX_SYNCSENT_PIN) && defined(TX_SYNCSENT_PRS)
  sl_hal_gpio_set_pin_mode(&gpio_tx_syncsent, SL_GPIO_MODE_PUSH_PULL, false);
  sl_hal_prs_async_init_channel(&prs_tx_syncsent);
  sl_hal_prs_pin_output(TX_SYNCSENT_PRS, SL_HAL_PRS_TYPE_ASYNC, TX_SYNCSENT_PORT, TX_SYNCSENT_PIN);
#endif

#if defined(RX_FRAMEDET_PORT) && defined(RX_FRAMEDET_PIN) && defined(RX_FRAMEDET_PRS)
  sl_hal_gpio_set_pin_mode(&gpio_rx_framedet, SL_GPIO_MODE_PUSH_PULL, false);
  sl_hal_prs_async_init_channel(&prs_rx_framedet);
  sl_hal_prs_pin_output(RX_FRAMEDET_PRS, SL_HAL_PRS_TYPE_ASYNC, RX_FRAMEDET_PORT, RX_FRAMEDET_PIN);
#endif

#if defined(RX_PREDET_PORT) && defined(RX_PREDET_PIN) && defined(RX_PREDET_PRS)
  sl_hal_gpio_set_pin_mode(&gpio_rx_predet, SL_GPIO_MODE_PUSH_PULL, false);
  sl_hal_prs_async_init_channel(&prs_rx_predet);
  sl_hal_prs_pin_output(RX_PREDET_PRS, SL_HAL_PRS_TYPE_ASYNC, RX_PREDET_PORT, RX_PREDET_PIN);
#endif

#if defined(RX_TIMDET_PORT) && defined(RX_TIMDET_PIN) && defined(RX_TIMDET_PRS)
  sl_hal_gpio_set_pin_mode(&gpio_rx_timdet, SL_GPIO_MODE_PUSH_PULL, false);
  sl_hal_prs_async_init_channel(&prs_rx_timdet);
  sl_hal_prs_pin_output(RX_TIMDET_PRS, SL_HAL_PRS_TYPE_ASYNC, RX_TIMDET_PORT, RX_TIMDET_PIN);
#endif

#if defined(RADIO_ACTIVE_PORT) && defined(RADIO_ACTIVE_PIN) && defined(RADIO_ACTIVE_PRS)
  sl_hal_gpio_set_pin_mode(&gpio_radio_active, SL_GPIO_MODE_PUSH_PULL, false);
  sl_hal_prs_async_init_channel(&prs_radio_active);
  sl_hal_prs_pin_output(RADIO_ACTIVE_PRS, SL_HAL_PRS_TYPE_ASYNC, RADIO_ACTIVE_PORT, RADIO_ACTIVE_PIN);
#endif

  slsr_clear_rx_completions();
  slsr_pkbuff_reinit();

  rs = sl_rail_init(&rail_handle, &sl_rail_config, NULL);
  if (rs != SL_RAIL_STATUS_NO_ERROR) {
    printf("%s: Failed to init RAIL\n", __func__);

    return SLSR_RADIO_ERROR_GENERAL;
  }

  sl_rail_config_multi_timer(rail_handle, true);
  next_time_wrap = (sl_rail_get_time(rail_handle) & RADIO_TIME_WRAP_31_BIT_MASK) ^ RADIO_TIME_WRAP_31_BIT_MASK;
  rs = sl_rail_set_multi_timer(rail_handle, &wrap_timer, next_time_wrap, SL_RAIL_TIME_ABSOLUTE, &wrap_handler, NULL);
  if (unlikely(rs != SL_RAIL_STATUS_NO_ERROR)) {
    printf("%s: Failed to set the wrap timer (0x%08" PRIx32 ")\n", __func__, rs);

    return SLSR_RADIO_ERROR_GENERAL;
  }

  rs = sl_rail_config_tx_data(rail_handle, &tx_data_config);
  if (rs != SL_RAIL_STATUS_NO_ERROR) {
    printf("%s: Failed to configure the TX data mode (0x%08" PRIx32 ")\n", __func__, rs);

    return SLSR_RADIO_ERROR_GENERAL;
  }

  rs = sl_rail_config_rx_data(rail_handle, &rx_data_config);
  if (rs != SL_RAIL_STATUS_NO_ERROR) {
    printf("%s: Failed to configure the RX data mode (0x%08" PRIx32 ")\n", __func__, rs);

    return SLSR_RADIO_ERROR_GENERAL;
  }

  ret = slsr_set_channel_internal(0, 0, true);
  if (ret != SLSR_RADIO_SUCCESS) {
    printf("%s: Failed to configure the channels (0x%08x)\n", __func__, ret);

    return ret;
  }

  rs = sl_rail_config_cal(rail_handle, SL_RAIL_CAL_TEMP | SL_RAIL_CAL_ONETIME);
  if (rs != SL_RAIL_STATUS_NO_ERROR) {
    printf("%s: Failed to configure the calibration (0x%08" PRIx32 ")\n", __func__, rs);

    return SLSR_RADIO_ERROR_GENERAL;
  }

  ret = slsr_set_tx_power(SLSR_DEFAULT_POWER);
  if (ret != SLSR_RADIO_SUCCESS) {
    printf("%s: Failed to configure the TX power (0x%08x)\n", __func__, ret);

    return ret;
  }

  rs = sl_rail_set_tx_transitions(rail_handle, &tx_transitions);
  if (rs != SL_RAIL_STATUS_NO_ERROR) {
    printf("%s: Failed to configure TX transitions (0x%08" PRIx32 ")\n", __func__, rs);

    return SLSR_RADIO_ERROR_GENERAL;
  }

  rs = sl_rail_set_rx_transitions(rail_handle, &rx_transitions);
  if (rs != SL_RAIL_STATUS_NO_ERROR) {
    printf("%s: Failed to configure RX transitions (0x%08" PRIx32 ")\n", __func__, rs);

    return SLSR_RADIO_ERROR_GENERAL;
  }

  rs = sl_rail_config_rx_options(rail_handle, SL_RAIL_RX_OPTIONS_ALL, SLSR_RX_OPTIONS);
  if (rs != SL_RAIL_STATUS_NO_ERROR) {
    printf("%s: Failed to configure the RX options (0x%08" PRIx32 ")\n", __func__, rs);

    return SLSR_RADIO_ERROR_GENERAL;
  }

  rs = sl_rail_config_sleep(rail_handle, &timerSyncConfig);
  if (rs != SL_RAIL_STATUS_NO_ERROR) {
    printf("%s: Failed to control timer synchronization (0x%08" PRIx32 ")\n", __func__, rs);

    return SLSR_RADIO_ERROR_GENERAL;
  }

#if WAKE_LOCK_ENABLE && WAKE_LOCK_USE_POWER_MANAGER
  rs = sl_rail_init_power_manager();

  if (rs != SL_RAIL_STATUS_NO_ERROR) {
    printf("%s: Failed to enable the wake lock support of RAIL (0x%08" PRIx32 ")\n", __func__, rs);

    return SLSR_RADIO_ERROR_GENERAL;
  }
#endif

  rs = sl_rail_calibrate(rail_handle, &cal_values, SL_RAIL_CAL_ALL);
  if (rs != SL_RAIL_STATUS_NO_ERROR) {
    printf("%s: Failed to calibrate the radio (0x%08" PRIx32 ")\n", __func__, rs);

    return SLSR_RADIO_ERROR_GENERAL;
  }

  ret = slsr_radio_calibrate();
  if (ret != SLSR_RADIO_SUCCESS) {
    printf("%s: Failed to calibrate the radio (0x%08x)\n", __func__, ret);

    return ret;
  }

  rs = sl_rail_config_events(rail_handle, SL_RAIL_EVENTS_ALL,
                             SL_RAIL_EVENT_RX_PACKET_RECEIVED
                             | SL_RAIL_EVENT_RX_FRAME_ERROR
                             | SL_RAIL_EVENT_RX_FIFO_OVERFLOW
                             | SL_RAIL_EVENT_RX_ADDRESS_FILTERED
                             | SL_RAIL_EVENT_RX_TIMEOUT
                             | SL_RAIL_EVENT_RX_SCHEDULED_RX_END
                             | SL_RAIL_EVENT_RX_SCHEDULED_RX_MISSED
                             | SL_RAIL_EVENT_RX_PACKET_ABORTED
                             | SL_RAIL_EVENT_TX_PACKET_SENT
                             | SL_RAIL_EVENT_TX_ABORTED
                             | SL_RAIL_EVENT_TX_BLOCKED
                             | SL_RAIL_EVENT_TX_UNDERFLOW
                             | SL_RAIL_EVENT_TX_SCHEDULED_TX_MISSED
                             | SL_RAIL_EVENT_CAL_NEEDED);
  if (rs != SL_RAIL_STATUS_NO_ERROR) {
    printf("%s: Failed to configure the events (0x%08" PRIx32 ")\n", __func__, rs);

    return SLSR_RADIO_ERROR_GENERAL;
  }

  return SLSR_RADIO_SUCCESS;
}

slsr_radio_result_t slsr_radio_reset(void)
{
  slsr_radio_result_t result = SLSR_RADIO_SUCCESS;
  sl_rail_status_t rs;

  if (tx_stream) {
    sl_rail_stop_tx_stream(rail_handle);
    tx_stream = false;
  }

  sl_rail_idle(rail_handle, SL_RAIL_IDLE_FORCE_SHUTDOWN_CLEAR_FLAGS, false);
  sl_rail_idle(rail_handle, SL_RAIL_IDLE_ABORT, true);

  subsys_wake_unlock_all(&radio_lock);

  __atomic_store(&radio_events, 0, memory_order_seq_cst);
  __atomic_store(&tx_completion, SLSR_RADIO_INVALID, memory_order_release);

  slsr_clear_rx_completions();

  slsr_pkbuff_reinit();

  if (tx_direct) {
    rs = sl_rail_set_tx_fifo(rail_handle, tx_fifo, SLSR_TX_FIFO_SIZE, 0, 0);
    if (rs != SL_RAIL_STATUS_NO_ERROR) {
      printf("%s: Failed to set the TX FIFO (0x%08" PRIx32 ")\n", __func__, rs);

      result = SLSR_RADIO_ERROR_GENERAL;
    }

    tx_direct = false;
  }

  rs = sl_rail_reset_fifo(rail_handle, true, true);
  if (rs != SL_RAIL_STATUS_NO_ERROR) {
    printf("%s: Failed to reset the FIFOs (0x%08" PRIx32 ")\n", __func__, rs);

    result = SLSR_RADIO_ERROR_GENERAL;
  }

  internal_error = false;

  if (result == SLSR_RADIO_SUCCESS) {
    result = slsr_radio_calibrate();
  }

  if (result == SLSR_RADIO_SUCCESS) {
    result = slsr_set_channel_internal(radio_phy, radio_channel, true);
  }

  return result;
}

SL_RAMFUNC_DEFINITION_BEGIN
slsr_radio_result_t slsr_set_channel(uint8_t phy, uint16_t channel)
{
  if (unlikely(internal_error)) {
    return SLSR_RADIO_ERROR_INTERNAL;
  }

  return slsr_set_channel_internal(phy, channel, false);
}
SL_RAMFUNC_DEFINITION_END

slsr_radio_result_t slsr_radio_idle(bool abort)
{
  sl_rail_status_t rs;

  if (unlikely(internal_error)) {
    return SLSR_RADIO_ERROR_INTERNAL;
  }

  if (tx_stream) {
    rs = sl_rail_stop_tx_stream(rail_handle);
    tx_stream = false;

    if (rs != SL_RAIL_STATUS_NO_ERROR) {
      printf("%s: Failed to stop TX stream (0x%08" PRIx32 ")\n", __func__, rs);

      return SLSR_RADIO_ERROR_GENERAL;
    }
  }

  rs = sl_rail_idle(rail_handle, (abort) ? SL_RAIL_IDLE_ABORT : SL_RAIL_IDLE, true);
  if (rs == SL_RAIL_STATUS_NO_ERROR) {
    subsys_wake_unlock_all(&radio_lock);

    return slsr_radio_calibrate();
  }

  printf("%s: Failed to put the radio into idle state (0x%08" PRIx32 ")\n", __func__, rs);

  return SLSR_RADIO_ERROR_GENERAL;
}

slsr_radio_result_t slsr_set_tx_power(int power)
{
  sl_rail_tx_pa_mode_t current_pa_mode;
  sl_rail_status_t rs;

  if (unlikely(internal_error)) {
    return SLSR_RADIO_ERROR_INTERNAL;
  }

  current_pa_mode = sl_rail_get_pa_mode(rail_handle);
  if (current_pa_mode == SL_RAIL_TX_PA_MODE_INVALID) {
    printf("%s: Failed to get the current PA mode\n", __func__);
    return SLSR_RADIO_ERROR_GENERAL;
  }

  rs = sl_rail_set_tx_power_dbm_with_pa_mode(rail_handle, (sl_rail_tx_power_t)power, current_pa_mode);
  if (rs == SL_RAIL_STATUS_NO_ERROR) {
    radio_power = (sl_rail_tx_power_t)power;

    return SLSR_RADIO_SUCCESS;
  }

  printf("%s: Failed to configure TX power (0x%08" PRIx32 ")\n", __func__, rs);

  return SLSR_RADIO_ERROR_GENERAL;
}

slsr_radio_result_t slsr_get_tx_power(int *power)
{
  sl_rail_tx_power_t pwr;

  if (unlikely(internal_error)) {
    return SLSR_RADIO_ERROR_INTERNAL;
  }

  if (!power) {
    return SLSR_RADIO_ERROR_GENERAL;
  }

  *power = pwr = sl_rail_get_tx_power_dbm(rail_handle);

  if (pwr <= TX_POWER_cBm_INVALID) {
    return SLSR_RADIO_ERROR_GENERAL;
  }

  return SLSR_RADIO_SUCCESS;
}

slsr_radio_result_t slsr_tx_power_limits(unsigned int *pa_count, slsr_pa_info_t *pa_info)
{
  slsr_pa_info_t *pa_walk = pa_info;
  sl_rail_tx_power_t min_power;
  sl_rail_tx_power_t max_power;
  sl_rail_tx_power_t step_power;
  unsigned int count;

  if (unlikely(internal_error)) {
    return SLSR_RADIO_ERROR_INTERNAL;
  }

  if (!pa_count || !pa_walk) {
    return SLSR_RADIO_ERROR_GENERAL;
  }

  count = SL_RAIL_SUPPORTS_SUB_GHZ_BAND + SL_RAIL_SUPPORTS_2P4_GHZ_BAND + SL_RAIL_SUPPORTS_OFDM_PA;
  if (*pa_count < count) {
    *pa_count = 0;

    return SLSR_RADIO_ERROR_GENERAL;
  }
  *pa_count = count;

#if SL_RAIL_SUPPORTS_SUB_GHZ_BAND
  min_power = MAX_TX_POWER_cBm;
  max_power = MIN_TX_POWER_cBm;

  sl_rail_util_pa_get_tx_power_limits(rail_handle, SL_RAIL_TX_PA_MODE_SUB_GHZ, &min_power, &max_power, &step_power);

  pa_walk->pa_type = SLSR_PA_TYPE_SUBGHZ;
  pa_walk->min_power = min_power;
  pa_walk->max_power = max_power;
  pa_walk++;
#endif

#if SL_RAIL_SUPPORTS_2P4_GHZ_BAND
  min_power = MAX_TX_POWER_cBm;
  max_power = MIN_TX_POWER_cBm;

  sl_rail_util_pa_get_tx_power_limits(rail_handle, SL_RAIL_TX_PA_MODE_2P4_GHZ, &min_power, &max_power, &step_power);

  pa_walk->pa_type = SLSR_PA_TYPE_2P4GHZ;
  pa_walk->min_power = min_power;
  pa_walk->max_power = max_power;
  pa_walk++;
#endif

#if SL_RAIL_SUPPORTS_OFDM_PA
  min_power = MAX_TX_POWER_cBm;
  max_power = MIN_TX_POWER_cBm;

  sl_rail_util_pa_get_tx_power_limits(rail_handle, SL_RAIL_TX_PA_MODE_SUB_GHZ_OFDM, &min_power, &max_power, &step_power);

  pa_walk->pa_type = SLSR_PA_TYPE_OFDM;
  pa_walk->min_power = min_power;
  pa_walk->max_power = max_power;
  pa_walk++;
#endif

  return SLSR_RADIO_SUCCESS;
}

int16_t slsr_get_rssi(void)
{
  if (unlikely(internal_error)) {
    return SLSR_INVALID_RSSI;
  }

  return sl_rail_get_rssi(rail_handle, SL_RAIL_GET_RSSI_WAIT_WITHOUT_TIMEOUT);
}

SL_RAMFUNC_DEFINITION_BEGIN
__STATIC_INLINE slsr_radio_result_t slsr_load_payload(const uint8_t *payload, uint16_t length)
{
  if (unlikely(__atomic_load(&tx_completion, memory_order_acquire) != SLSR_RADIO_INVALID)) {
    printf("%s: A transmission is already ongoing\n", __func__);

    return SLSR_RADIO_ERROR_BUSY;
  }

  if (likely(length)) {
    uint16_t new_size;

    if (unlikely(length > SLSR_TX_FIFO_SIZE)) {
      printf("%s: The payload is too large\n", __func__);

      return SLSR_RADIO_ERROR_GENERAL;
    }

    new_size = sl_rail_write_tx_fifo(rail_handle, payload, length, true);
    if (unlikely(new_size < length)) {
      printf("%s: Failed to load data to the TX FIFO\n", __func__);

      return SLSR_RADIO_ERROR_GENERAL;
    }
  }

  return SLSR_RADIO_SUCCESS;
}
SL_RAMFUNC_DEFINITION_END

SL_RAMFUNC_DEFINITION_BEGIN
slsr_radio_result_t slsr_start_tx_static(const uint8_t *payload, uint16_t length)
{
  slsr_radio_result_t result;
  sl_rail_status_t rs;

  if (unlikely((payload == NULL) != (length == 0U))) {
    printf("%s: Called with invalid parameters\n", __func__);

    return SLSR_RADIO_ERROR_GENERAL;
  }

  if (unlikely(internal_error)) {
    return SLSR_RADIO_ERROR_INTERNAL;
  }

  if (unlikely(tx_direct)) {
    printf("%s: Direct TX in effect\n", __func__);

    return SLSR_RADIO_ERROR_GENERAL;
  }

  result = slsr_load_payload(payload, length);
  if (unlikely(result != SLSR_RADIO_SUCCESS)) {
    return result;
  }

  subsys_wake_lock(&radio_lock);

#if SLSR_PREFER_IMMEDIATE_TX
#if defined(TX_CALL_PORT) && defined(TX_CALL_PIN)
  sl_hal_gpio_set_pin(&gpio_tx_call);
#endif
  rs = sl_rail_start_tx(rail_handle, radio_channel, SLSR_TX_OPTIONS, NULL);
#if defined(TX_CALL_PORT) && defined(TX_CALL_PIN)
  sl_hal_gpio_clear_pin(&gpio_tx_call);
#endif
#else
  sl_rail_scheduled_tx_config_t config;

  config.mode = SL_RAIL_TIME_DELAY;
  config.when = 0;
  config.tx_during_rx = SL_RAIL_SCHEDULED_TX_DURING_RX_POSTPONE_TX;

#if defined(TX_CALL_PORT) && defined(TX_CALL_PIN)
  sl_hal_gpio_set_pin(&gpio_tx_call);
#endif
  rs = sl_rail_start_scheduled_tx(rail_handle, radio_channel, SLSR_TX_OPTIONS, &config, NULL);
#if defined(TX_CALL_PORT) && defined(TX_CALL_PIN)
  sl_hal_gpio_clear_pin(&gpio_tx_call);
#endif
#endif

  if (likely(rs == SL_RAIL_STATUS_NO_ERROR)) {
    __atomic_store(&tx_completion, SLSR_RADIO_PENDING, memory_order_release);

    return SLSR_RADIO_SUCCESS;
  }

  subsys_wake_unlock(&radio_lock);

  printf("%s: Failed to start transmission (0x%08" PRIx32 ")\n", __func__, rs);

  if (rs == SL_RAIL_STATUS_INVALID_PARAMETER) {
    return SLSR_RADIO_ERROR_CHANNEL;
  }

  return SLSR_RADIO_ERROR_GENERAL;
}
SL_RAMFUNC_DEFINITION_END

SL_RAMFUNC_DEFINITION_BEGIN
slsr_radio_result_t slsr_schedule_tx_static(const uint8_t *payload, uint16_t length, uint32_t ts)
{
  slsr_radio_result_t result;
  sl_rail_status_t rs;
  sl_rail_scheduled_tx_config_t config;

  if (unlikely((payload == NULL) != (length == 0U))) {
    printf("%s: Called with invalid parameters\n", __func__);

    return SLSR_RADIO_ERROR_GENERAL;
  }

  if (unlikely(internal_error)) {
    return SLSR_RADIO_ERROR_INTERNAL;
  }

  if (unlikely(tx_direct)) {
    printf("%s: Direct TX in effect\n", __func__);

    return SLSR_RADIO_ERROR_GENERAL;
  }

  result = slsr_load_payload(payload, length);
  if (unlikely(result != SLSR_RADIO_SUCCESS)) {
    return result;
  }

  subsys_wake_lock(&radio_lock);

  config.mode = SL_RAIL_TIME_ABSOLUTE;
  config.when = ts;
  config.tx_during_rx = SL_RAIL_SCHEDULED_TX_DURING_RX_ABORT_TX;

#if defined(TX_CALL_PORT) && defined(TX_CALL_PIN)
  sl_hal_gpio_set_pin(&gpio_tx_call);
#endif
  rs = sl_rail_start_scheduled_tx(rail_handle, radio_channel, SLSR_TX_OPTIONS, &config, NULL);
#if defined(TX_CALL_PORT) && defined(TX_CALL_PIN)
  sl_hal_gpio_clear_pin(&gpio_tx_call);
#endif

  if (likely(rs == SL_RAIL_STATUS_NO_ERROR)) {
    __atomic_store(&tx_completion, SLSR_RADIO_PENDING, memory_order_release);

    return SLSR_RADIO_SUCCESS;
  }

  subsys_wake_unlock(&radio_lock);

  printf("%s: Failed to schedule transmission (0x%08" PRIx32 ")\n", __func__, rs);

  if (rs == SL_RAIL_STATUS_INVALID_PARAMETER) {
    return SLSR_RADIO_ERROR_CHANNEL_TIME;
  }

  return SLSR_RADIO_ERROR_GENERAL;
}
SL_RAMFUNC_DEFINITION_END

SL_RAMFUNC_DEFINITION_BEGIN
slsr_radio_result_t slsr_load_data(const uint8_t *payload, uint16_t length)
{
  uint32_t txc;

  if (unlikely((payload == NULL) != (length == 0U))) {
    printf("%s: Called with invalid parameters\n", __func__);

    return SLSR_RADIO_ERROR_GENERAL;
  }

  if (unlikely(internal_error)) {
    return SLSR_RADIO_ERROR_INTERNAL;
  }

  if (unlikely(tx_direct)) {
    printf("%s: Direct TX in effect\n", __func__);

    return SLSR_RADIO_ERROR_GENERAL;
  }

  txc = __atomic_load(&tx_completion, memory_order_acquire);
  if (unlikely(txc != SLSR_RADIO_INVALID && txc != SLSR_RADIO_PENDING)) {
    printf("%s: There is no pending transmission\n", __func__);

    return SLSR_RADIO_ERROR_GENERAL;
  }

  while (length) {
    uint16_t fragment;

    fragment = sl_rail_write_tx_fifo(rail_handle, payload, length, false);

    txc = __atomic_load(&tx_completion, memory_order_acquire);
    if (unlikely(txc != SLSR_RADIO_INVALID && txc != SLSR_RADIO_PENDING)) {
      printf("%s: Too late, the packet has already been completed\n", __func__);

      return SLSR_RADIO_ERROR_TX_MISSED;
    }

    if (!fragment && txc == SLSR_RADIO_INVALID) {
      printf("%s: TX FIFO overflow while no transfer is running\n", __func__);

      return SLSR_RADIO_ERROR_TX_OVERFLOW;
    }

    payload += fragment;
    length = (uint16_t)(length - fragment);
  }

  return SLSR_RADIO_SUCCESS;
}
SL_RAMFUNC_DEFINITION_END

SL_RAMFUNC_DEFINITION_BEGIN
slsr_radio_result_t slsr_start_tx(slsr_pkbuff_t *buf)
{
  uint8_t *payload;
  uint16_t length;
  sl_rail_status_t rs;
  uint32_t offset;
  bool old_tx_direct;

  if (unlikely(internal_error)) {
    return SLSR_RADIO_ERROR_INTERNAL;
  }

  if (unlikely(!buf)) {
    return SLSR_RADIO_ERROR_GENERAL;
  }

  payload = slsr_pkbuff_start(buf);
  length = slsr_pkbuff_length(buf);

  offset = (uint32_t)payload & 3U;

  if (unlikely(!length)) {
    printf("%s: Packet length is zero\n", __func__);

    return SLSR_RADIO_ERROR_GENERAL;
  }

  if (unlikely(__atomic_load(&tx_completion, memory_order_acquire) != SLSR_RADIO_INVALID)) {
    printf("%s: A transmission is already ongoing\n", __func__);

    return SLSR_RADIO_ERROR_BUSY;
  }

  // Direct-TX invariant:
  // - This FIFO is bound to caller-provided packet memory for this TX.
  // - Only `init_bytes` are valid payload bytes for this transaction.
  // - While `tx_direct` is active, this module blocks all paths that can call
  //   `sl_rail_write_tx_fifo()` (no refill/append in direct mode).
  // - If PHY framing needs more than `init_bytes`, RAIL reports TX underflow
  //   (`SL_RAIL_EVENT_TX_UNDERFLOW`).
  rs = sl_rail_set_tx_fifo(rail_handle, (sl_rail_fifo_buffer_align_t *)(void *)(payload - offset),
                           SLSR_TX_FIFO_SIZE, length, (uint16_t)offset);
  if (rs != SL_RAIL_STATUS_NO_ERROR) {
    printf("%s: Failed to override the TX FIFO (0x%08" PRIx32 ")\n", __func__, rs);

    return SLSR_RADIO_ERROR_GENERAL;
  }

  old_tx_direct = tx_direct;
  tx_direct = true;
  tx_direct_packet = buf;

  subsys_wake_lock(&radio_lock);

#if SLSR_PREFER_IMMEDIATE_TX
#if defined(TX_CALL_PORT) && defined(TX_CALL_PIN)
  sl_hal_gpio_set_pin(&gpio_tx_call);
#endif
  rs = sl_rail_start_tx(rail_handle, radio_channel, SLSR_TX_OPTIONS, NULL);
#if defined(TX_CALL_PORT) && defined(TX_CALL_PIN)
  sl_hal_gpio_clear_pin(&gpio_tx_call);
#endif
#else
  sl_rail_scheduled_tx_config_t config;

  config.mode = SL_RAIL_TIME_DELAY;
  config.when = 0;
  config.tx_during_rx = SL_RAIL_SCHEDULED_TX_DURING_RX_POSTPONE_TX;

#if defined(TX_CALL_PORT) && defined(TX_CALL_PIN)
  sl_hal_gpio_set_pin(&gpio_tx_call);
#endif
  rs = sl_rail_start_scheduled_tx(rail_handle, radio_channel, SLSR_TX_OPTIONS, &config, NULL);
#if defined(TX_CALL_PORT) && defined(TX_CALL_PIN)
  sl_hal_gpio_clear_pin(&gpio_tx_call);
#endif
#endif

  if (likely(rs == SL_RAIL_STATUS_NO_ERROR)) {
    __atomic_store(&tx_completion, SLSR_RADIO_PENDING, memory_order_release);

    return SLSR_RADIO_SUCCESS;
  }

  subsys_wake_unlock(&radio_lock);

  printf("%s: Failed to start transmission (0x%08" PRIx32 ")\n", __func__, rs);

  tx_direct_packet = NULL;

  if (!old_tx_direct && tx_direct) {
    sl_rail_status_t res;

    tx_direct = false;

    res = sl_rail_set_tx_fifo(rail_handle, tx_fifo, SLSR_TX_FIFO_SIZE, 0, 0);
    if (res != SL_RAIL_STATUS_NO_ERROR) {
      printf("%s: Failed to reset the TX FIFO (0x%08" PRIx32 ")\n", __func__, res);

      internal_error = true;
    }
  }

  if (rs == SL_RAIL_STATUS_INVALID_PARAMETER) {
    return SLSR_RADIO_ERROR_CHANNEL;
  }

  return SLSR_RADIO_ERROR_GENERAL;
}
SL_RAMFUNC_DEFINITION_END

SL_RAMFUNC_DEFINITION_BEGIN
slsr_radio_result_t slsr_schedule_tx(slsr_pkbuff_t *buf, uint32_t ts)
{
  uint8_t *payload;
  uint16_t length;
  sl_rail_status_t rs;
  sl_rail_scheduled_tx_config_t config;
  uint32_t offset;
  bool old_tx_direct;

  if (unlikely(internal_error)) {
    return SLSR_RADIO_ERROR_INTERNAL;
  }

  if (unlikely(!buf)) {
    return SLSR_RADIO_ERROR_GENERAL;
  }

  payload = slsr_pkbuff_start(buf);
  length = slsr_pkbuff_length(buf);

  offset = (uint32_t)payload & 3U;

  if (unlikely(!length)) {
    printf("%s: Packet length is zero\n", __func__);

    return SLSR_RADIO_ERROR_GENERAL;
  }

  if (unlikely(__atomic_load(&tx_completion, memory_order_acquire) != SLSR_RADIO_INVALID)) {
    printf("%s: A transmission is already ongoing\n", __func__);

    return SLSR_RADIO_ERROR_BUSY;
  }

  // Direct-TX invariant:
  // - This FIFO is bound to caller-provided packet memory for this TX.
  // - Only `init_bytes` are valid payload bytes for this transaction.
  // - While `tx_direct` is active, this module blocks all paths that can call
  //   `sl_rail_write_tx_fifo()` (no refill/append in direct mode).
  // - If PHY framing needs more than `init_bytes`, RAIL reports TX underflow
  //   (`SL_RAIL_EVENT_TX_UNDERFLOW`).
  rs = sl_rail_set_tx_fifo(rail_handle, (sl_rail_fifo_buffer_align_t *)(void *)(payload - offset),
                           SLSR_TX_FIFO_SIZE, length, (uint16_t)offset);
  if (rs != SL_RAIL_STATUS_NO_ERROR) {
    printf("%s: Failed to override the TX FIFO (0x%08" PRIx32 ")\n", __func__, rs);

    return SLSR_RADIO_ERROR_GENERAL;
  }

  old_tx_direct = tx_direct;
  tx_direct = true;
  tx_direct_packet = buf;

  subsys_wake_lock(&radio_lock);

  config.mode = SL_RAIL_TIME_ABSOLUTE;
  config.when = ts;
  config.tx_during_rx = SL_RAIL_SCHEDULED_TX_DURING_RX_ABORT_TX;

#if defined(TX_CALL_PORT) && defined(TX_CALL_PIN)
  sl_hal_gpio_set_pin(&gpio_tx_call);
#endif
  rs = sl_rail_start_scheduled_tx(rail_handle, radio_channel, SLSR_TX_OPTIONS, &config, NULL);
#if defined(TX_CALL_PORT) && defined(TX_CALL_PIN)
  sl_hal_gpio_clear_pin(&gpio_tx_call);
#endif

  if (likely(rs == SL_RAIL_STATUS_NO_ERROR)) {
    __atomic_store(&tx_completion, SLSR_RADIO_PENDING, memory_order_release);

    return SLSR_RADIO_SUCCESS;
  }

  subsys_wake_unlock(&radio_lock);

  printf("%s: Failed to schedule transmission (0x%08" PRIx32 ")\n", __func__, rs);

  tx_direct_packet = NULL;

  if (!old_tx_direct && tx_direct) {
    sl_rail_status_t res;

    tx_direct = false;

    res = sl_rail_set_tx_fifo(rail_handle, tx_fifo, SLSR_TX_FIFO_SIZE, 0, 0);
    if (res != SL_RAIL_STATUS_NO_ERROR) {
      printf("%s: Failed to reset the TX FIFO (0x%08" PRIx32 ")\n", __func__, res);

      internal_error = true;
    }
  }

  if (rs == SL_RAIL_STATUS_INVALID_PARAMETER) {
    return SLSR_RADIO_ERROR_CHANNEL_TIME;
  }

  return SLSR_RADIO_ERROR_GENERAL;
}
SL_RAMFUNC_DEFINITION_END

SL_RAMFUNC_DEFINITION_BEGIN
slsr_radio_result_t slsr_start_rx(void)
{
  sl_rail_status_t rs;

  if (unlikely(internal_error)) {
    return SLSR_RADIO_ERROR_INTERNAL;
  }

  subsys_wake_lock(&radio_lock);

  rs = sl_rail_start_rx(rail_handle, radio_channel, NULL);
  if (likely(rs == SL_RAIL_STATUS_NO_ERROR)) {
    return SLSR_RADIO_SUCCESS;
  }

  subsys_wake_unlock(&radio_lock);

  printf("%s: Failed to start reception (0x%08" PRIx32 ")\n", __func__, rs);

  if (rs == SL_RAIL_STATUS_INVALID_PARAMETER) {
    return SLSR_RADIO_ERROR_CHANNEL;
  }

  return SLSR_RADIO_ERROR_GENERAL;
}
SL_RAMFUNC_DEFINITION_END

SL_RAMFUNC_DEFINITION_BEGIN
slsr_radio_result_t slsr_schedule_rx(uint32_t ts, uint32_t window)
{
  sl_rail_status_t rs;
  sl_rail_scheduled_rx_config_t config;

  if (unlikely(internal_error)) {
    return SLSR_RADIO_ERROR_INTERNAL;
  }

  config.hard_window_end = 0;
  config.rx_transition_end_schedule = 1;
  config.start = ts;
  config.start_mode = SL_RAIL_TIME_ABSOLUTE;

  if (unlikely(window == 0)) {
    config.end_mode = SL_RAIL_TIME_DISABLED;
  } else {
    config.end = ts + window;
    config.end_mode = SL_RAIL_TIME_ABSOLUTE;
  }

  subsys_wake_lock(&radio_lock);

  rs = sl_rail_start_scheduled_rx(rail_handle, radio_channel, &config, NULL);
  if (likely(rs == SL_RAIL_STATUS_NO_ERROR)) {
    return SLSR_RADIO_SUCCESS;
  }

  subsys_wake_unlock(&radio_lock);

  printf("%s: Failed to schedule reception (0x%08" PRIx32 ")\n", __func__, rs);

  if (rs == SL_RAIL_STATUS_INVALID_PARAMETER) {
    return SLSR_RADIO_ERROR_CHANNEL_TIME;
  }

  return SLSR_RADIO_ERROR_GENERAL;
}
SL_RAMFUNC_DEFINITION_END

SL_RAMFUNC_DEFINITION_BEGIN
slsr_radio_result_t slsr_start_rx_timeout(uint32_t timeout)
{
  sl_rail_status_t rs;
  sl_rail_scheduled_rx_config_t config;

  if (unlikely(internal_error)) {
    return SLSR_RADIO_ERROR_INTERNAL;
  }

  config.hard_window_end = 0;
  config.rx_transition_end_schedule = 1;
  config.start = 0;
  config.start_mode = SL_RAIL_TIME_DELAY;

  if (unlikely(timeout == 0)) {
    config.end_mode = SL_RAIL_TIME_DISABLED;
  } else {
    config.end = timeout;
    config.end_mode = SL_RAIL_TIME_DELAY;
  }

  subsys_wake_lock(&radio_lock);

  rs = sl_rail_start_scheduled_rx(rail_handle, radio_channel, &config, NULL);
  if (likely(rs == SL_RAIL_STATUS_NO_ERROR)) {
    return SLSR_RADIO_SUCCESS;
  }

  subsys_wake_unlock(&radio_lock);

  printf("%s: Failed to schedule reception (0x%08" PRIx32 ")\n", __func__, rs);

  if (rs == SL_RAIL_STATUS_INVALID_PARAMETER) {
    return SLSR_RADIO_ERROR_CHANNEL_TIME;
  }

  return SLSR_RADIO_ERROR_GENERAL;
}
SL_RAMFUNC_DEFINITION_END

slsr_radio_result_t slsr_set_rx_timeout(uint32_t timeout)
{
  sl_rail_status_t rs;
  sl_rail_state_timing_t timings;

  if (unlikely(internal_error)) {
    return SLSR_RADIO_ERROR_INTERNAL;
  }

  timings.idle_to_rx = SL_RAIL_TRANSITION_TIME_KEEP;
  timings.tx_to_rx = SL_RAIL_TRANSITION_TIME_KEEP;
  timings.idle_to_tx = SL_RAIL_TRANSITION_TIME_KEEP;
  timings.rx_to_tx = SL_RAIL_TRANSITION_TIME_KEEP;
  timings.rxsearch_timeout = timeout;
  timings.tx_to_rxsearch_timeout = SL_RAIL_TRANSITION_TIME_KEEP;
  timings.tx_to_tx = SL_RAIL_TRANSITION_TIME_KEEP;

  rs = sl_rail_set_state_timing(rail_handle, &timings);
  if (likely(rs == SL_RAIL_STATUS_NO_ERROR)) {
    return SLSR_RADIO_SUCCESS;
  }

  printf("%s: Failed to set state timings (0x%08" PRIx32 ")\n", __func__, rs);

  return SLSR_RADIO_ERROR_GENERAL;
}

slsr_radio_result_t slsr_set_ack_timeout(uint32_t timeout)
{
  sl_rail_status_t rs;
  sl_rail_state_timing_t timings;

  if (unlikely(internal_error)) {
    return SLSR_RADIO_ERROR_INTERNAL;
  }

  timings.idle_to_rx = SL_RAIL_TRANSITION_TIME_KEEP;
  timings.tx_to_rx = SL_RAIL_TRANSITION_TIME_KEEP;
  timings.idle_to_tx = SL_RAIL_TRANSITION_TIME_KEEP;
  timings.rx_to_tx = SL_RAIL_TRANSITION_TIME_KEEP;
  timings.rxsearch_timeout = SL_RAIL_TRANSITION_TIME_KEEP;
  timings.tx_to_rxsearch_timeout = timeout;
  timings.tx_to_tx = SL_RAIL_TRANSITION_TIME_KEEP;

  rs = sl_rail_set_state_timing(rail_handle, &timings);
  if (likely(rs == SL_RAIL_STATUS_NO_ERROR)) {
    return SLSR_RADIO_SUCCESS;
  }

  printf("%s: Failed to set state timings (0x%08" PRIx32 ")\n", __func__, rs);

  return SLSR_RADIO_ERROR_GENERAL;
}

slsr_radio_result_t slsr_flush_tx(void)
{
  sl_rail_status_t rs;

  if (unlikely(internal_error)) {
    return SLSR_RADIO_ERROR_INTERNAL;
  }

  if (unlikely(tx_direct)) {
    printf("%s: Direct TX in effect\n", __func__);

    return SLSR_RADIO_ERROR_GENERAL;
  }

  rs = sl_rail_reset_fifo(rail_handle, true, false);
  if (likely(rs == SL_RAIL_STATUS_NO_ERROR)) {
    return SLSR_RADIO_SUCCESS;
  }

  printf("%s: Failed to reset TX FIFO (0x%08" PRIx32 ")\n", __func__, rs);

  return SLSR_RADIO_ERROR_GENERAL;
}

slsr_radio_result_t slsr_test_stream(uint8_t mode)
{
  slsr_radio_result_t result = SLSR_RADIO_ERROR_GENERAL;
  sl_rail_status_t rs;

  if (unlikely(internal_error)) {
    return SLSR_RADIO_ERROR_INTERNAL;
  }

  rs = sl_rail_start_tx_stream(rail_handle, radio_channel, mode,
                               SL_RAIL_TX_OPTIONS_DEFAULT);
  if (rs == SL_RAIL_STATUS_NO_ERROR) {
    tx_stream = true;

    result = SLSR_RADIO_SUCCESS;
  }

  return result;
}

slsr_radio_result_t slsr_config_pti(bool enable)
{
  (void)enable;
  sl_rail_status_t rs = SL_RAIL_STATUS_INVALID_CALL;

#if defined(PTI_DOUT_PORT) && defined(PTI_DOUT_PIN) && defined(PTI_DFRAME_PORT) && defined(PTI_DFRAME_PIN)
  sl_rail_pti_config_t pti_config = {
    .baud = SLSR_PTI_BAUD_RATE,
    .dout_port = PTI_DOUT_PORT,
    .dout_pin = PTI_DOUT_PIN,
    .dframe_port = PTI_DFRAME_PORT,
    .dframe_pin = PTI_DFRAME_PIN,
  };

  if (unlikely(internal_error)) {
    return SLSR_RADIO_ERROR_INTERNAL;
  }

  pti_config.mode = (enable) ? SL_RAIL_PTI_MODE_UART : SL_RAIL_PTI_MODE_DISABLED;
  rs = sl_rail_config_pti(rail_handle, &pti_config);
  if (rs == SL_RAIL_STATUS_NO_ERROR) {
    return SLSR_RADIO_SUCCESS;
  }
#endif

  printf("%s: Failed to configure PTI (0x%08" PRIx32 ")\n", __func__, rs);

  return SLSR_RADIO_ERROR_GENERAL;
}

slsr_radio_result_t slsr_rssi_offset(int8_t rssi_offset)
{
  sl_rail_status_t rs;

  if (unlikely(internal_error)) {
    return SLSR_RADIO_ERROR_INTERNAL;
  }

  rs = sl_rail_set_rssi_offset(rail_handle, rssi_offset);

  if (rs == SL_RAIL_STATUS_NO_ERROR) {
    return SLSR_RADIO_SUCCESS;
  }

  printf("%s: Failed to set the RSSI offset (0x%08" PRIx32 ")\n", __func__, rs);

  return SLSR_RADIO_ERROR_GENERAL;
}

SL_RAMFUNC_DEFINITION_BEGIN
// NOLINTNEXTLINE(readability-function-cognitive-complexity,readability-inconsistent-declaration-parameter-name)
static void sl_rail_util_on_event(sl_rail_handle_t railHandle, sl_rail_events_t events)
{
  uint32_t new_events;
  slsr_radio_result_t tx_result;
  slsr_radio_result_t rx_result;

  if (unlikely(internal_error)) {
    return;
  }

  new_events = 0;
  tx_result = SLSR_RADIO_INVALID;
  rx_result = SLSR_RADIO_INVALID;

  if (likely(events & SL_RAIL_EVENT_RX_PACKET_RECEIVED)) {
    rx_result = SLSR_RADIO_SUCCESS;
  }

  if (unlikely(events & SL_RAIL_EVENT_RX_FIFO_OVERFLOW)) {
    rx_result = SLSR_RADIO_ERROR_RX_OVERFLOW;
  }

  if (unlikely(events & SL_RAIL_EVENT_RX_ADDRESS_FILTERED)) {
    rx_result = SLSR_RADIO_ERROR_RX_FILTERED;
  }

  if (unlikely(events & SL_RAIL_EVENT_RX_FRAME_ERROR)) {
    rx_result = SLSR_RADIO_ERROR_RX_FRAME;
  }

  if (unlikely(events & SL_RAIL_EVENT_RX_PACKET_ABORTED)) {
    rx_result = SLSR_RADIO_ERROR_RX_ABORTED;
  }

  if (unlikely(events & SL_RAIL_EVENT_RX_SCHEDULED_RX_MISSED)) {
    rx_result = SLSR_RADIO_ERROR_RX_MISSED;
  }

  // windowed reception
  if (unlikely(events & SL_RAIL_EVENT_RX_SCHEDULED_RX_END)) {
    // Since RAIL 3, no matter what rx_transition_end_schedule is set to, an
    // SL_RAIL_EVENT_RX_SCHEDULED_RX_END event is always generated. According
    // to the documentation of hard_window_end, the event itself is always
    // deferred until the current reception completes (in case there is one).
    // The outcome depends on the value of hard_window_end. If it is set,
    // then the packet reception is aborted quite soon, triggering the event
    // SL_RAIL_EVENT_RX_PACKET_ABORTED. Otherwise the packet is left to be
    // completed. So in case any RX completion event is seen here, the
    // SL_RAIL_EVENT_RX_SCHEDULED_RX_END shall be ignored as there is a
    // completed or aborted packet. However if no RX completion events are
    // set, that means that the window ended without receiving anything.
    if (unlikely((events & SL_RAIL_EVENTS_RX_COMPLETION) == 0)) {
      rx_result = SLSR_RADIO_ERROR_RX_WINDOW;
    }
  }

  // time limit is set
  if (unlikely(events & SL_RAIL_EVENT_RX_TIMEOUT)) {
    rx_result = SLSR_RADIO_ERROR_RX_TIMEOUT;
  }

  if (unlikely(events & SL_RAIL_EVENT_TX_PACKET_SENT)) {
    sl_rail_status_t rs;
    sl_rail_tx_packet_details_t tx_details;

    tx_details.is_ack = false;
    rs = sl_rail_get_tx_packet_details(railHandle, &tx_details);
    if (unlikely(rs != SL_RAIL_STATUS_NO_ERROR)) {
      tx_result = SLSR_RADIO_ERROR_GENERAL;

      // printf("%s: Failed to retrieve the TX end time (0x%08" PRIx32 ")\n", __func__, rs);
    } else {
      tx_end = tx_details.time_sent.packet_time;
      tx_dur = tx_details.time_sent.packet_duration_us;

      tx_details.time_sent.total_packet_bytes = SL_RAIL_TX_STARTED_BYTES;
      rs = sl_rail_get_tx_time_preamble_start(railHandle, &tx_details);
      if (unlikely(rs != SL_RAIL_STATUS_NO_ERROR)) {
        tx_result = SLSR_RADIO_ERROR_GENERAL;

        // printf("%s: Failed to retrieve the TX start time (0x%08" PRIx32 ")\n", __func__, rs);
      } else {
        tx_start = tx_details.time_sent.packet_time;

        tx_result = SLSR_RADIO_SUCCESS;
      }
    }
  }

  if (unlikely(events & SL_RAIL_EVENT_TX_UNDERFLOW)) {
    tx_result = SLSR_RADIO_ERROR_TX_UNDERFLOW;
  }

  if (unlikely(events & SL_RAIL_EVENT_TX_ABORTED)) {
    tx_result = SLSR_RADIO_ERROR_TX_ABORTED;
  }

  if (unlikely(events & SL_RAIL_EVENT_TX_BLOCKED)) {
    tx_result = SLSR_RADIO_ERROR_TX_BLOCKED;
  }

  if (unlikely(events & SL_RAIL_EVENT_TX_SCHEDULED_TX_MISSED)) {
    tx_result = SLSR_RADIO_ERROR_TX_MISSED;
  }

  if (unlikely(events & SL_RAIL_EVENT_CAL_NEEDED)) {
    new_events |= SLSR_NEED_CALIB;
  }

  if (likely(rx_result != SLSR_RADIO_INVALID)) {
    if (unlikely(rx_completion_queue_count == SLSR_RX_COMPLETION_QUEUE_LENGTH)) {
      // just ignore the event, the packet will be lost
      rx_result = SLSR_RADIO_PACKET_DROPPED;

      // printf("%s: The RX completion queue is full\n", __func__);
    } else {
      CORE_DECLARE_IRQ_STATE;
      rx_completion_entry_t *completion;
      unsigned int tail;
      sl_rail_rx_packet_info_t *info;
      sl_rail_rx_packet_handle_t handle;
      sl_rail_rx_packet_details_t details;
      sl_rail_status_t rs;

      tail = rx_completion_queue_tail;
      completion = &rx_completion_queue[tail];

      __CORE_ENTER_CRITICAL();

      if (unlikely(rx_result != SLSR_RADIO_SUCCESS)) {
        goto complete;
      }

      info = &completion->info;

      completion->handle = handle = sl_rail_get_rx_packet_info(railHandle, SL_RAIL_RX_PACKET_HANDLE_OLDEST, info);
      if (unlikely(handle == (sl_rail_rx_packet_handle_t)SL_RAIL_RX_PACKET_HANDLE_INVALID)) {
        // printf("%s: Failed to retrieve RX packet info\n", __func__);

        rx_result = SLSR_RADIO_ERROR_GENERAL;
        goto complete;
      }

      rs = sl_rail_get_rx_packet_details(railHandle, completion->handle, &details);
      if (unlikely(rs != SL_RAIL_STATUS_NO_ERROR)) {
        // printf("%s: Failed to retrieve packet details (0x%08" PRIx32 ")\n", __func__, rs);

        rx_result = SLSR_RADIO_ERROR_GENERAL;
        goto complete;
      }

      if (unlikely(details.time_received.time_position == SL_RAIL_PACKET_TIME_INVALID)) {
        // printf("%s: No timestamp is available for the received packet\n", __func__);

        rx_result = SLSR_RADIO_ERROR_GENERAL;
        goto complete;
      }

      details.time_received.total_packet_bytes = (uint16_t)(info->packet_bytes + SLSR_CRC_BYTES);

      if (unlikely(details.time_received.time_position != SL_RAIL_PACKET_TIME_AT_PACKET_END)) {
        sl_rail_packet_time_position_t old_pos;
        sl_rail_time_t old_time;

        old_pos = details.time_received.time_position;
        old_time = details.time_received.packet_time;

        rs = sl_rail_get_rx_time_frame_end(railHandle, &details);
        if (unlikely(rs != SL_RAIL_STATUS_NO_ERROR)) {
          // printf("%s: Failed to retrieve the RX end time (0x%08" PRIx32 ")\n", __func__, rs);

          rx_result = SLSR_RADIO_ERROR_GENERAL;
          goto complete;
        }

        completion->rx_end = details.time_received.packet_time;

        details.time_received.time_position = old_pos;
        details.time_received.packet_time = old_time;
      } else {
        completion->rx_end = details.time_received.packet_time;
      }

      rs = sl_rail_get_rx_time_preamble_start(railHandle, &details);
      if (unlikely(rs != SL_RAIL_STATUS_NO_ERROR)) {
        // For OFDM modulation an error is going to be reported.
        // Have to determine the start time based on the packet duration
#if _SILICON_LABS_32B_SERIES_2_CONFIG == 5
        if (unlikely(details.time_received.packet_duration_us == 0)) {
#endif
        // printf("%s: Failed to retrieve the RX start time (0x%08" PRIx32 ")\n", __func__, rs);

        rx_result = SLSR_RADIO_ERROR_GENERAL;
        goto complete;
#if _SILICON_LABS_32B_SERIES_2_CONFIG == 5
      }

      completion->rx_start = completion->rx_end
                             - details.time_received.packet_duration_us
                             - SLSR_OFDM_LEADING_TIME;
#endif
      } else {
        completion->rx_start = details.time_received.packet_time;
      }

      completion->rssi = details.rssi_dbm;
      completion->lqi = details.lqi;

      if (unlikely(sl_rail_hold_rx_packet(railHandle) == SL_RAIL_RX_PACKET_HANDLE_INVALID)) {
        // printf("%s: Failed to hold a received packet\n", __func__);
        rx_result = SLSR_RADIO_ERROR_GENERAL;
      }

      complete:
      completion->result = rx_result;
      rx_completion_queue_tail = (tail + 1) & (SLSR_RX_COMPLETION_QUEUE_LENGTH - 1);

      if (likely(++rx_completion_queue_count == 1)) {
        new_events |= SLSR_RX_COMPLETE;
      }

      __CORE_EXIT_CRITICAL();
    }
  }

  if (unlikely(tx_result != SLSR_RADIO_INVALID)) {
    __atomic_store(&tx_completion, tx_result, memory_order_release);
    new_events |= SLSR_TX_COMPLETE;
  }

  __atomic_fetch_or(&radio_events, new_events, memory_order_seq_cst);

  // XXX: Is it possible that rx_result and tx_result are valid at the same time?
  // Should not happen as RX/TX modes are mutual.
  if (rx_result != SLSR_RADIO_INVALID || tx_result != SLSR_RADIO_INVALID) {
    sl_rail_radio_state_efr32_t state;

    state = sl_rail_get_radio_state_internal(rail_handle);

    // Keep the wake lock for any transitions not ending in IDLE.
    // Remove the wake lock for any transitions ending in IDLE.
    // Unfortunately RAIL_GetRadioState() still shows RAIL_RF_STATE_RX here
    // at the end of an RX operation, so it is unusable for tracking.

    switch (state) {
      case SL_RAIL_RAC_STATE_RXWARM:
      case SL_RAIL_RAC_STATE_RXSEARCH:
      case SL_RAIL_RAC_STATE_RXFRAME:
      case SL_RAIL_RAC_STATE_RX2RX:
      case SL_RAIL_RAC_STATE_RX2TX:
      case SL_RAIL_RAC_STATE_TXWARM:
      case SL_RAIL_RAC_STATE_TX:
      case SL_RAIL_RAC_STATE_TX2RX:
      case SL_RAIL_RAC_STATE_TX2TX:
        break;

      default:
        subsys_wake_unlock(&radio_lock);
    }
  }

  // XXX: Also should check what happens when an ongoing RX/TX is interrupted by a new
  // RX/TX. It's OK if an attempt returns an error immediately. Otherwise an
  // automatic ABORT should happen, triggering the unlocks here.

  // Don't care about RADIO_RX_FRAGMENT, the RX lock remains in place until
  // the packet is complete.

  // Don't care about internal_error, the locks remain in place until a reset.
}
SL_RAMFUNC_DEFINITION_END

slsr_radio_result_t slsr_get_radio_time(uint32_t *ts)
{
  if (unlikely(internal_error)) {
    return SLSR_RADIO_ERROR_INTERNAL;
  }

  if (unlikely(!ts)) {
    return SLSR_RADIO_ERROR_GENERAL;
  }

  *ts = sl_rail_get_time(rail_handle);

  return SLSR_RADIO_SUCCESS;
}

slsr_radio_result_t slsr_get_radio_time64(uint64_t *ts)
{
  uint32_t top, bottom;

  if (unlikely(internal_error)) {
    return SLSR_RADIO_ERROR_INTERNAL;
  }

  if (unlikely(!ts)) {
    return SLSR_RADIO_ERROR_GENERAL;
  }

  top = __atomic_load(&radio_time_top, memory_order_acquire);

  bottom = sl_rail_get_time(rail_handle);
  // the bottom bit of top is at the same position as the top bit of bottom
  // and these should be equal.
  if (((bottom >> RADIO_TIME_WRAP_31_BIT_SHIFT) ^ top) & 1U) {
    // if that's not the case, it means that a (31-bit) wrap-around has happened
    // since saving the top value, so it is off by 1.
    // radio_time_top shall not be adjusted here, sooner or later it will be
    // adjusted by the wrap-around handler.
    top++;
  }

  // now that the overlapping bits are equal, it's safe to combine
  *ts = ((uint64_t)top << RADIO_TIME_WRAP_31_BIT_SHIFT) | (uint64_t)bottom;

  return SLSR_RADIO_SUCCESS;
}

slsr_radio_result_t slsr_set_radio_time64(uint64_t ts)
{
  sl_rail_status_t rs;

  if (unlikely(internal_error)) {
    return SLSR_RADIO_ERROR_INTERNAL;
  }

  // cancel the wraparound timer
  sl_rail_cancel_multi_timer(rail_handle, &wrap_timer);

  // save the top part
  __atomic_store(&radio_time_top, (uint32_t)(ts >> RADIO_TIME_WRAP_31_BIT_SHIFT), memory_order_release);

  // set the bottom part of ts
  rs = sl_rail_set_time(rail_handle, (uint32_t)ts);
  if (unlikely(rs != SL_RAIL_STATUS_NO_ERROR)) {
    // the wraparound timer is not restarted, so trigger internal error
    internal_error = true;

    return SLSR_RADIO_ERROR_GENERAL;
  }

  // restart the wraparound timer
  next_time_wrap = ((uint32_t)ts & RADIO_TIME_WRAP_31_BIT_MASK) ^ RADIO_TIME_WRAP_31_BIT_MASK;
  rs = sl_rail_set_multi_timer(rail_handle, &wrap_timer, next_time_wrap, SL_RAIL_TIME_ABSOLUTE, &wrap_handler, NULL);

  if (rs == SL_RAIL_STATUS_NO_ERROR) {
    return SLSR_RADIO_SUCCESS;
  }

  // if the timer has already wrapped around
  while (rs == SL_RAIL_STATUS_INVALID_PARAMETER) {
    uint32_t now;

    // returns RAIL_STATUS_INVALID_PARAMETER if the parameter is invalid
    // returns RAIL_STATUS_INVALID_CALL if the timer has already been stopped
    // returns RAIL_STATUS_NO_ERROR otherwise
    if (sl_rail_cancel_multi_timer(rail_handle, &wrap_timer) == RAIL_STATUS_INVALID_PARAMETER) {
      // break if the timer struct is invalid
      break;
    }

    // restart the wraparound detection after reconfiguring it
    now = sl_rail_get_time(rail_handle);
    next_time_wrap = (now & RADIO_TIME_WRAP_31_BIT_MASK) ^ RADIO_TIME_WRAP_31_BIT_MASK;
    rs = sl_rail_set_multi_timer(rail_handle, &wrap_timer, next_time_wrap, SL_RAIL_TIME_ABSOLUTE, &wrap_handler, NULL);

    if (rs == SL_RAIL_STATUS_NO_ERROR) {
      // finally adjust the top part manually
      __atomic_fetch_add(&radio_time_top, 1, memory_order_acq_rel);

      return SLSR_RADIO_SUCCESS;
    }
  }

  internal_error = true;

  return SLSR_RADIO_ERROR_GENERAL;
}

slsr_radio_result_t slsr_extend_radio_time(uint64_t *tsext, uint32_t ts)
{
  slsr_radio_result_t res;
  uint64_t now;

  if (unlikely(internal_error)) {
    return SLSR_RADIO_ERROR_INTERNAL;
  }

  if (unlikely(!tsext)) {
    return SLSR_RADIO_ERROR_GENERAL;
  }

  res = slsr_get_radio_time64(&now);
  if (unlikely(res != SLSR_RADIO_SUCCESS)) {
    return res;
  }

  // do not touch this if you don't understand what (mod 2^32) means
  *tsext = now - ((uint32_t)now - ts);

  return SLSR_RADIO_SUCCESS;
}

/***************************************************************************//**
 * @brief Handle the SLSR_RADIO_RX_COMPLETE interrupt.
 *
 * @details
 *  Retrieves the RX status and the slsr_packet_received() callback is called
 *  to notify the application.
 *
 * @return
 *  true if some critical error has happened.
 *
 * @note
 *  Called by slsr_radio_process().
 ******************************************************************************/
SL_RAMFUNC_DEFINITION_BEGIN
static bool slsr_handle_rx_complete(void)
{
  CORE_DECLARE_IRQ_STATE;
  bool ret = false;
  unsigned int count, head;
  rx_completion_entry_t *completion;
  slsr_radio_result_t result;
  slsr_pkbuff_t *buf = NULL;

#if defined(RX_COMPLETE_PORT) && defined(RX_COMPLETE_PIN)
  sl_hal_gpio_toggle_pin(&gpio_rx_complete);
#endif

  count = rx_completion_queue_count;
  head = rx_completion_queue_head;
  completion = &rx_completion_queue[head];

  if (unlikely(!count)) {
    printf("%s: There is no pending reception\n", __func__);

    return false;
  }

  result = completion->result;
  if (likely(result == SLSR_RADIO_SUCCESS)) {
    const sl_rail_rx_packet_info_t *info;
    sl_rail_status_t rs;

    info = &completion->info;

    if (unlikely(info->packet_bytes > SLSR_PKBUFF_MAX_LENGTH)) {
      result = SLSR_RADIO_ERROR_GENERAL;
    } else {
      buf = slsr_pkbuff_alloc();
      if (unlikely(!buf)) {
        result = SLSR_RADIO_ERROR_GENERAL;
      } else {
        buf->head = buf->tail = 0;

        // have checked the length before
        sl_rail_copy_rx_packet(rail_handle, slsr_pkbuff_push(buf, info->packet_bytes), info);

        if (unlikely(completion->info.packet_status == SL_RAIL_RX_PACKET_READY_CRC_ERROR)) {
          result = SLSR_RADIO_SUCCESS_CRC_ERROR;
        }

        buf->result = result;
        buf->start_ts = completion->rx_start;
        buf->end_ts = completion->rx_end;
        buf->rssi = completion->rssi;
        buf->lqi = completion->lqi;
      }
    }

    rs = sl_rail_release_rx_packet(rail_handle, completion->handle);
    if (unlikely(rs != SL_RAIL_STATUS_NO_ERROR)) {
      printf("%s: Failed to release the last received packet (0x%08" PRIx32 ")\n", __func__, rs);

      internal_error = true;
      result = SLSR_RADIO_ERROR_INTERNAL;
      ret = true;
    }
  }

  completion->result = SLSR_RADIO_INVALID;

  __CORE_ENTER_CRITICAL();
  rx_completion_queue_head = (head + 1U) & (SLSR_RX_COMPLETION_QUEUE_LENGTH - 1U);
  rx_completion_queue_count = count = rx_completion_queue_count - 1U;
  __CORE_EXIT_CRITICAL();

  if (unlikely(count)) {
    __atomic_fetch_or(&radio_events, SLSR_RX_COMPLETE, memory_order_seq_cst);
  }

  slsr_packet_received(result, buf);

  return ret;
}
SL_RAMFUNC_DEFINITION_END

/***************************************************************************//**
 * @brief Handle the SLSR_RADIO_TX_COMPLETE interrupt.
 *
 * @details
 *  Retrieves the TX status and the slsr_packet_sent() or the slsr_static_packet_sent()
 *  callback is called to notify the application, depending on the kind of transmission
 *  (direct or scheduled).
 *
 * @return
 *  true if some critical error has happened.
 *
 * @note
 *  Called by slsr_radio_process().
 ******************************************************************************/
SL_RAMFUNC_DEFINITION_BEGIN
static bool slsr_handle_tx_complete(void)
{
  slsr_radio_result_t result;

#if defined(TX_COMPLETE_PORT) && defined(TX_COMPLETE_PIN)
  sl_hal_gpio_toggle_pin(&gpio_tx_complete);
#endif

  result = __atomic_exchange(&tx_completion, SLSR_RADIO_INVALID, memory_order_acq_rel);

  if (unlikely(result == SLSR_RADIO_INVALID || result == SLSR_RADIO_PENDING)) {
    printf("%s: There is no pending transmission\n", __func__);

    return false;
  }

  if (tx_direct) {
    slsr_pkbuff_t *buf = tx_direct_packet;

    buf->result = result;
    buf->start_ts = tx_start;
    buf->end_ts = tx_end;
    buf->dur = tx_dur;

    slsr_packet_sent(result, buf);
  } else {
    slsr_static_packet_sent(result, tx_start, tx_end, tx_dur);
  }

  return false;
}
SL_RAMFUNC_DEFINITION_END

SL_RAMFUNC_DEFINITION_BEGIN
bool slsr_radio_process(void)
{
  for (;; ) {
    register unsigned int radio_pending;

    if (unlikely(internal_error)) {
      slsr_packet_received(SLSR_RADIO_ERROR_INTERNAL, NULL);

      return true;
    }

    radio_pending = __atomic_exchange(&radio_events, 0, memory_order_acq_rel);

    if (unlikely(!radio_pending)) {
      return false;
    }

    if (radio_pending & SLSR_RX_COMPLETE) {
      if (unlikely(slsr_handle_rx_complete())) {
        return true;
      }
    }

    if (radio_pending & SLSR_TX_COMPLETE) {
      if (unlikely(slsr_handle_tx_complete())) {
        return true;
      }
    }

    if (radio_pending & SLSR_NEED_CALIB) {
      slsr_radio_request_calibration();
    }
  }

  return false;
}
SL_RAMFUNC_DEFINITION_END

/** @brief Default callback */
SL_RAMFUNC_DEFINITION_BEGIN
__WEAK void slsr_static_packet_sent(slsr_radio_result_t result, uint32_t start_ts,
                                    uint32_t end_ts, uint32_t dur)
{
  (void)result;
  (void)start_ts;
  (void)end_ts;
  (void)dur;
}
SL_RAMFUNC_DEFINITION_END

/** @brief Default callback */
SL_RAMFUNC_DEFINITION_BEGIN
__WEAK void slsr_packet_sent(slsr_radio_result_t result, slsr_pkbuff_t *buf)
{
  (void)result;
  (void)buf;

  // The origin of the packet buffer is the application, so it is up to the application to decide what to do with it.
}
SL_RAMFUNC_DEFINITION_END

/** @brief Default callback */
SL_RAMFUNC_DEFINITION_BEGIN
__WEAK void slsr_packet_received(slsr_radio_result_t result, slsr_pkbuff_t *buf)
{
  (void)result;

  if (buf) {
    slsr_pkbuff_release(buf);
  }
}
SL_RAMFUNC_DEFINITION_END

/** @brief Default callback */
SL_RAMFUNC_DEFINITION_BEGIN
__WEAK void slsr_radio_request_calibration(void)
{
  slsr_radio_calibrate();
}
SL_RAMFUNC_DEFINITION_END

/** @} (end addtogroup radio) */
