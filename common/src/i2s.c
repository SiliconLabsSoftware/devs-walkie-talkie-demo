/***************************************************************************//**
 * @file i2s.c
 * @brief Low-level I2S-over-UART driver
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

#include "board_config.h"

#if BOARD_HAVE_I2S

#include "i2s.h"
#include "i2scodec.h"

#include "common_tools.h"
#include "dma_driver.h"
#include "i2s_common.h"

#include <sl_clock_manager.h>
#include <sl_gpio.h>
#include <sl_hal_gpio.h>
#include <sl_hal_prs.h>
#include <sl_hal_usart.h>
#include <sl_hal_timer.h>

#include <ecode.h>
#include <dmadrv.h>

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "sl_clock_manager_oscillator_config.h"
#include "i2s_config.h"

#include "pin_config.h"

/***************************************************************************//**
 * @addtogroup i2s Low-level I2S-over-SPI driver
 * @{
 ******************************************************************************/

#if (I2S_MCLK_SOURCE == I2S_MCLK_SOURCE_INTERNAL) && ((defined(I2S_MCLK_TIMER) ^ defined(I2S_MCLK_CMU)) == 0)
#error "Exactly one of I2S_MCLK_TIMER or I2S_MCLK_CMU must be defined"
#endif

#if (I2S_BITS_PER_SAMPLE > 16U)
#error "Support for 24-bit and 32-bit samples are not implemented yet!"
#endif

#if I2S_MODE_LEADER
#error "Leader mode requires continuous atomic transfers, which are not available for USART!"
#endif

#if I2S_SPLIT_MODE && (I2S_CHANNELS != 2U)
#error "Split mode requires exactly 2 channels!"
#endif

#if I2S_TX_QUEUE_LENGTH & (I2S_TX_QUEUE_LENGTH - 1U)
#error "I2S_TX_QUEUE_LENGTH must be a power of two!"
#endif

#if I2S_RX_QUEUE_LENGTH & (I2S_RX_QUEUE_LENGTH - 1U)
#error "I2S_RX_QUEUE_LENGTH must be a power of two!"
#endif

#if I2S_RX_QUEUE_LENGTH > I2S_TX_QUEUE_LENGTH
#error "I2S_RX_QUEUE_LENGTH must be less than or equal to I2S_TX_QUEUE_LENGTH!"
#endif

#if I2S_CHANNELS > AUDIO_MAX_CHANNELS
#error "I2S_CHANNELS cannot be greater than AUDIO_MAX_CHANNELS!"
#endif

#if I2S_SAMPLE_RATE > AUDIO_MAX_SAMPLE_RATE
#error "I2S_SAMPLE_RATE cannot be greater than AUDIO_MAX_SAMPLE_RATE!"
#endif

#if I2S_SPLIT_MODE
/// DMA descriptor chain for the interleaved audio playback
static DEFINE_DMA_DESCRIPTOR_CHAIN(playback_chain_left, I2S_TX_QUEUE_LENGTH);
static DEFINE_DMA_DESCRIPTOR_CHAIN(playback_chain_right, I2S_TX_QUEUE_LENGTH);

/// DMA descriptor chain for the interleaved audio recording
static DEFINE_DMA_DESCRIPTOR_CHAIN(record_chain_left, I2S_RX_QUEUE_LENGTH);
static DEFINE_DMA_DESCRIPTOR_CHAIN(record_chain_right, I2S_RX_QUEUE_LENGTH);

static unsigned int playback_channel_left = DMA_CHANNEL_NONE;
static unsigned int playback_channel_right = DMA_CHANNEL_NONE;
static unsigned int record_channel_left = DMA_CHANNEL_NONE;
static unsigned int record_channel_right = DMA_CHANNEL_NONE;
#else
/// DMA descriptor chain for the interleaved audio playback
static DEFINE_DMA_DESCRIPTOR_CHAIN(playback_chain, I2S_TX_QUEUE_LENGTH);

/// DMA descriptor chain for the interleaved audio recording
static DEFINE_DMA_DESCRIPTOR_CHAIN(record_chain, I2S_RX_QUEUE_LENGTH);

static unsigned int playback_channel = DMA_CHANNEL_NONE;
static unsigned int record_channel = DMA_CHANNEL_NONE;
#endif

#if (I2S_MCLK_SOURCE == I2S_MCLK_SOURCE_INTERNAL)
static const sl_gpio_t gpio_i2s_mclk = {
  .port = I2S_MCLK_PORT,
  .pin = I2S_MCLK_PIN,
};
#endif

static const sl_gpio_t gpio_i2s_bclk = {
  .port = I2S_BCLK_PORT,
  .pin = I2S_BCLK_PIN,
};

static const sl_gpio_t gpio_i2s_lrclk = {
  .port = I2S_LRCLK_PORT,
  .pin = I2S_LRCLK_PIN,
};

static const sl_gpio_t gpio_i2s_sdi = {
  .port = I2S_SDI_PORT,
  .pin = I2S_SDI_PIN,
};

static const sl_gpio_t gpio_i2s_sdo = {
  .port = I2S_SDO_PORT,
  .pin = I2S_SDO_PIN,
};

static USART_TypeDef *i2s_usart_dev = NULL;

#if (I2S_MCLK_SOURCE == I2S_MCLK_SOURCE_INTERNAL) && defined(I2S_MCLK_TIMER)
static TIMER_TypeDef *mclk_timer_dev = NULL;
#endif

bool i2s_init(void)
{
  USART_TypeDef *dev;

  if (i2s_usart_dev) {
    return true;
  }

  sl_clock_manager_enable_bus_clock(SL_BUS_CLOCK_GPIO);
  sl_clock_manager_enable_bus_clock(SL_BUS_CLOCK_PRS);

#if (I2S_MCLK_SOURCE == I2S_MCLK_SOURCE_INTERNAL)
  sl_hal_gpio_set_pin_mode(&gpio_i2s_mclk, SL_GPIO_MODE_PUSH_PULL, false);

#if defined(I2S_MCLK_TIMER)
  GPIO->TIMERROUTE[I2S_MCLK_TIMER_IDX].ROUTEEN = 0;

  GPIO->TIMERROUTE[I2S_MCLK_TIMER_IDX].CC0ROUTE =
    (I2S_MCLK_PORT << _GPIO_TIMER_CC0ROUTE_PORT_SHIFT)
    | (I2S_MCLK_PIN << _GPIO_TIMER_CC0ROUTE_PIN_SHIFT);

  GPIO->TIMERROUTE[I2S_MCLK_TIMER_IDX].ROUTEEN = GPIO_TIMER_ROUTEEN_CC0PEN;

  uint32_t mclk_root_freq;

  sl_device_peripheral_enable_bus_clock(I2S_MCLK_TIMER);
  sl_device_peripheral_get_clock_frequency(I2S_MCLK_TIMER, &mclk_root_freq);

  sl_hal_timer_init_t mclk_timer = SL_HAL_TIMER_INIT_DEFAULT;

  mclk_timer.reload_start_default = true;
  mclk_timer.input_enable_sync = false;
  mclk_timer.output_disable_sync = true;

  sl_hal_timer_channel_init_t mclk_timer_out = SL_HAL_TIMER_CHANNEL_INIT_DEFAULT;

  mclk_timer_out.input_capture_edge = SL_HAL_TIMER_CHANNEL_EDGE_NONE;
  mclk_timer_out.channel_mode = SL_HAL_TIMER_CHANNEL_MODE_COMPARE;
  mclk_timer_out.output_initial_state = false;
  mclk_timer_out.compare_overflow_output_action = SL_HAL_TIMER_CHANNEL_OUTPUT_ACTION_TOGGLE;
  mclk_timer_out.prs_output = true;

  mclk_timer_dev = sl_device_peripheral_timer_get_base_addr(I2S_MCLK_TIMER);

  sl_hal_timer_reset(mclk_timer_dev);
  sl_hal_timer_init(mclk_timer_dev, &mclk_timer);
  sl_hal_timer_enable(mclk_timer_dev);
  sl_hal_timer_set_top(mclk_timer_dev, (mclk_root_freq / (2 * I2S_MCLK_FREQ)) - 1U);
  sl_hal_timer_channel_init(mclk_timer_dev, 0, &mclk_timer_out);

  sl_hal_timer_start(mclk_timer_dev);
#elif defined(I2S_MCLK_CMU)
  sl_clock_manager_set_gpio_clock_output(SL_CLOCK_MANAGER_EXPORT_CLOCK_SOURCE_HFEXPCLK,
                                         I2S_MCLK_CMU,
                                         SL_CLOCK_MANAGER_DPLL_FREQ / I2S_MCLK_FREQ,
                                         I2S_MCLK_PORT,
                                         I2S_MCLK_PIN);
#endif
#endif

#if !I2S_MODE_LEADER
  // If the host is not in leader mode, initialize the codec in leader mode.
  // MCLK is expected to be running, other clocks are provided by the codec.
  // Rest of the host functionality require stable clocks.
  if (!i2scodec_init(I2S_MCLK_FREQ, I2S_BCLK_FREQ, I2S_SAMPLE_RATE, true)) {
    goto stop_mclk_timer;
  }
#endif

  GPIO->USARTROUTE[I2S_USART_IDX].ROUTEEN = 0;

  sl_hal_gpio_set_pin_mode(&gpio_i2s_sdi, SL_GPIO_MODE_INPUT, false);
  sl_hal_gpio_set_pin_mode(&gpio_i2s_sdo, SL_GPIO_MODE_PUSH_PULL, false);

#if I2S_MODE_LEADER
  sl_hal_gpio_set_pin_mode(&gpio_i2s_bclk, SL_GPIO_MODE_PUSH_PULL, false);
  sl_hal_gpio_set_pin_mode(&gpio_i2s_lrclk, SL_GPIO_MODE_PUSH_PULL, false);

  GPIO->USARTROUTE[I2S_USART_IDX].RXROUTE =
    (I2S_SDI_PORT << _GPIO_USART_RXROUTE_PORT_SHIFT)
    | (I2S_SDI_PIN << _GPIO_USART_RXROUTE_PIN_SHIFT);
  GPIO->USARTROUTE[I2S_USART_IDX].TXROUTE =
    (I2S_SDO_PORT << _GPIO_USART_TXROUTE_PORT_SHIFT)
    | (I2S_SDO_PIN << _GPIO_USART_TXROUTE_PIN_SHIFT);
#else
  sl_hal_gpio_set_pin_mode(&gpio_i2s_bclk, SL_GPIO_MODE_INPUT, false);
  sl_hal_gpio_set_pin_mode(&gpio_i2s_lrclk, SL_GPIO_MODE_INPUT, false);

  // The TX and RX ports are swapped automatically by the peripheral
  GPIO->USARTROUTE[I2S_USART_IDX].TXROUTE =
    (I2S_SDI_PORT << _GPIO_USART_TXROUTE_PORT_SHIFT)
    | (I2S_SDI_PIN << _GPIO_USART_TXROUTE_PIN_SHIFT);
  GPIO->USARTROUTE[I2S_USART_IDX].RXROUTE =
    (I2S_SDO_PORT << _GPIO_USART_RXROUTE_PORT_SHIFT)
    | (I2S_SDO_PIN << _GPIO_USART_RXROUTE_PIN_SHIFT);
#endif

  GPIO->USARTROUTE[I2S_USART_IDX].CLKROUTE =
    (I2S_BCLK_PORT << _GPIO_USART_CLKROUTE_PORT_SHIFT)
    | (I2S_BCLK_PIN << _GPIO_USART_CLKROUTE_PIN_SHIFT);
  GPIO->USARTROUTE[I2S_USART_IDX].CSROUTE =
    (I2S_LRCLK_PORT << _GPIO_USART_CSROUTE_PORT_SHIFT)
    | (I2S_LRCLK_PIN << _GPIO_USART_CSROUTE_PIN_SHIFT);

  GPIO->USARTROUTE[I2S_USART_IDX].ROUTEEN =
    GPIO_USART_ROUTEEN_TXPEN
    | GPIO_USART_ROUTEEN_RXPEN
    | GPIO_USART_ROUTEEN_CLKPEN
    | GPIO_USART_ROUTEEN_CSPEN;

  uint32_t i2s_root_freq;

  sl_device_peripheral_enable_bus_clock(I2S_USART);
  sl_device_peripheral_get_clock_frequency(I2S_USART, &i2s_root_freq);

  sl_hal_usart_i2s_init_t i2s = SL_HAL_USART_INIT_I2S_DEFAULT;

  i2s.dma_split = I2S_SPLIT_MODE;
  i2s.sync.master = I2S_MODE_LEADER;
  i2s.sync.msb_first = true;
  i2s.sync.clock_div = sl_hal_usart_sync_calculate_clock_div(i2s_root_freq, I2S_BCLK_FREQ);

  dev = sl_device_peripheral_usart_get_base_addr(I2S_USART);

  uintptr_t rx_fifo, tx_fifo;
  uint32_t dma_unit_size;

  // NOLINTBEGIN(cppcoreguidelines-avoid-magic-numbers,readability-magic-numbers)
  switch (I2S_BITS_PER_SAMPLE) {
    case 32U:
      i2s.format = SL_HAL_USART_I2S_FORMAT_W32D32;
      dma_unit_size = LDMA_CH_CTRL_SIZE_HALFWORD;
      break;

    default:
    case 16U:
      switch (I2S_BITS_PER_SLOT) {
        case 32U:
          i2s.format = SL_HAL_USART_I2S_FORMAT_W32D16;
          break;

        default:
        case 16U:
          i2s.format = SL_HAL_USART_I2S_FORMAT_W16D16;
          break;
      }

      dma_unit_size = LDMA_CH_CTRL_SIZE_HALFWORD;
      break;

    case 8U:
      switch (I2S_BITS_PER_SLOT) {
        case 32U:
          i2s.format = SL_HAL_USART_I2S_FORMAT_W32D8;
          break;

        default:
        case 16U:
          i2s.format = SL_HAL_USART_I2S_FORMAT_W16D8;
          break;

        case 8U:
          i2s.format = SL_HAL_USART_I2S_FORMAT_W8D8;
      }

      dma_unit_size = LDMA_CH_CTRL_SIZE_BYTE;
      break;
  }
  // NOLINTEND(cppcoreguidelines-avoid-magic-numbers,readability-magic-numbers)

  switch (dma_unit_size) {
    default:
    case LDMA_CH_CTRL_SIZE_HALFWORD:
      i2s.sync.data_bits = SL_HAL_USART_DATA_BITS_16;
      rx_fifo = (uintptr_t)&dev->RXDOUBLE;
      tx_fifo = (uintptr_t)&dev->TXDOUBLE;
      break;

    case LDMA_CH_CTRL_SIZE_BYTE:
      i2s.sync.data_bits = SL_HAL_USART_DATA_BITS_8;
      rx_fifo = (uintptr_t)&dev->RXDATA;
      tx_fifo = (uintptr_t)&dev->TXDATA;
      break;
  }

  sl_hal_usart_reset(dev);
  sl_hal_usart_init_i2s(dev, &i2s);
  sl_hal_usart_enable(dev);

  sl_hal_usart_disable_interrupts(dev, _USART_IEN_MASK);
  sl_hal_usart_clear_interrupts(dev, _USART_IF_MASK);

  Ecode_t ret;

  ret = DMADRV_Init();
  if ((ret != ECODE_EMDRV_DMADRV_OK) && (ret != ECODE_EMDRV_DMADRV_ALREADY_INITIALIZED)) {
    goto free_usart_dev;
  }

  // The USART is quite a dumb device with only a 2-level deep FIFO, where the width of one entry
  // is *not* databits-wide but only 8-bit wide, using the full FIFO to store a single 16-bit sample.
  // This means thatthe DMA can transfer a maximum of one 16-bit unit or two 8-bit units at a time, so:
  // 1) Atomic transfers of 32-bit samples cannot be guaranteed.
  // 2) Atomic transfers of 2x16-bit and 2x32-bit (left + right) samples cannot be guaranteed.
  // 3) Atomic switching to/from overflow descriptors cannot be guaranteed.
  // 4) Sample inversions (right channel being sent instead of left channel) might happen at
  //    edge cases, depending on configuration.
  // 5) Time shifts (silence on left + right sample for time T, followed by left sample for
  //    time T + right sample for time T+1) might happen at edge cases, depending on
  //    configuration.
  // The peripheral guarantees that the first transmitted/received sample is going to be for the
  // left channel only on clean starts. So to avoid any audio-related issues, the audio interface
  // shall be reset for any overflows, underruns, and stopped/restarted when entering low-power mode.

#if I2S_SPLIT_MODE
  DMA_DESCRIPTOR_CHAIN_INIT(playback_chain_left);
  DMA_DESCRIPTOR_CHAIN_INIT(playback_chain_right);
  DMA_DESCRIPTOR_CHAIN_INIT(record_chain_left);
  DMA_DESCRIPTOR_CHAIN_INIT(record_chain_right);

  ret = DMADRV_AllocateChannel(&record_channel_left, NULL);
  if (ret != ECODE_EMDRV_DMADRV_OK) {
    goto free_usart_dev;
  }

  ret = DMADRV_AllocateChannel(&record_channel_right, NULL);
  if (ret != ECODE_EMDRV_DMADRV_OK) {
    goto free_record_channel_left;
  }

  ret = DMADRV_AllocateChannel(&playback_channel_left, NULL);
  if (ret != ECODE_EMDRV_DMADRV_OK) {
    goto free_record_channel_right;
  }

  ret = DMADRV_AllocateChannel(&playback_channel_right, NULL);
  if (ret != ECODE_EMDRV_DMADRV_OK) {
    goto free_playback_channel_left;
  }

  if (!dma_chain_init_rx(&record_chain_left, record_channel_left,
                         (void *)rx_fifo,
                         DMAREQ_I2S_RXFIFO_LEFT,
                         LDMA_CH_CTRL_IGNORESREQ
                         | dma_unit_size
                         | LDMA_CH_CTRL_DSTINC_TWO
                         | LDMA_CH_CTRL_BLOCKSIZE_UNIT1)) {
    goto free_playback_channel_right;
  }

  if (!dma_chain_init_rx(&record_chain_right, record_channel_right,
                         (void *)rx_fifo,
                         DMAREQ_I2S_RXFIFO_RIGHT,
                         LDMA_CH_CTRL_IGNORESREQ
                         | dma_unit_size
                         | LDMA_CH_CTRL_DSTINC_TWO
                         | LDMA_CH_CTRL_BLOCKSIZE_UNIT1)) {
    goto deinit_record_channel_left;
  }

  if (!dma_chain_init_tx(&playback_chain_left, playback_channel_left,
                         (void *)tx_fifo,
                         DMAREQ_I2S_TXFIFO_LEFT,
                         LDMA_CH_CTRL_IGNORESREQ
                         | dma_unit_size
                         | LDMA_CH_CTRL_SRCINC_TWO
                         | LDMA_CH_CTRL_BLOCKSIZE_UNIT1)) {
    goto deinit_record_channel_right;
  }

  if (!dma_chain_init_tx(&playback_chain_right, playback_channel_right,
                         (void *)tx_fifo,
                         DMAREQ_I2S_TXFIFO_RIGHT,
                         LDMA_CH_CTRL_IGNORESREQ
                         | dma_unit_size
                         | LDMA_CH_CTRL_SRCINC_TWO
                         | LDMA_CH_CTRL_BLOCKSIZE_UNIT1)) {
    goto deinit_playback_channel_left;
  }
#else
  DMA_DESCRIPTOR_CHAIN_INIT(playback_chain);
  DMA_DESCRIPTOR_CHAIN_INIT(record_chain);

  ret = DMADRV_AllocateChannel(&record_channel, NULL);
  if (ret != ECODE_EMDRV_DMADRV_OK) {
    goto free_usart_dev;
  }

  ret = DMADRV_AllocateChannel(&playback_channel, NULL);
  if (ret != ECODE_EMDRV_DMADRV_OK) {
    goto free_record_channel;
  }

  if (!dma_chain_init_rx(&record_chain, record_channel,
                         (void *)rx_fifo,
                         DMAREQ_I2S_RXFIFO,
                         LDMA_CH_CTRL_IGNORESREQ
                         | dma_unit_size
                         | LDMA_CH_CTRL_DSTINC_ONE
                         | LDMA_CH_CTRL_BLOCKSIZE_UNIT1)) {
    goto free_playback_channel;
  }

  if (!dma_chain_init_tx(&playback_chain, playback_channel,
                         (void *)tx_fifo,
                         DMAREQ_I2S_TXFIFO,
                         LDMA_CH_CTRL_IGNORESREQ
                         | dma_unit_size
                         | LDMA_CH_CTRL_SRCINC_ONE
                         | LDMA_CH_CTRL_BLOCKSIZE_UNIT1)) {
    goto deinit_record_channel;
  }
#endif

#if I2S_MODE_LEADER
  // Initialize the codec in follower mode after all clocks are running
  // and the host interface is ready.
  if (!i2scodec_init(I2S_MCLK_FREQ, I2S_BCLK_FREQ, I2S_SAMPLE_RATE, false)) {
#if I2S_SPLIT_MODE
    goto deinit_playback_channel_right;
#else
    goto deinit_playback_channel;
#endif
  }
#endif

  i2s_usart_dev = dev;

  return true;

#if I2S_SPLIT_MODE
#if I2S_MODE_LEADER
  deinit_playback_channel_right:
  dma_deinit_channel(playback_channel_right);
#endif

  deinit_playback_channel_left:
  dma_deinit_channel(playback_channel_left);

  deinit_record_channel_right:
  dma_deinit_channel(record_channel_right);

  deinit_record_channel_left:
  dma_deinit_channel(record_channel_left);

  free_playback_channel_right:
  DMADRV_FreeChannel(playback_channel_right);
  playback_channel_right = DMA_CHANNEL_NONE;

  free_playback_channel_left:
  DMADRV_FreeChannel(playback_channel_left);
  playback_channel_left = DMA_CHANNEL_NONE;

  free_record_channel_right:
  DMADRV_FreeChannel(record_channel_right);
  record_channel_right = DMA_CHANNEL_NONE;

  free_record_channel_left:
  DMADRV_FreeChannel(record_channel_left);
  record_channel_left = DMA_CHANNEL_NONE;
#else
#if I2S_MODE_LEADER
  deinit_playback_channel:
  dma_deinit_channel(playback_channel);
#endif

  deinit_record_channel:
  dma_deinit_channel(record_channel);

  free_playback_channel:
  DMADRV_FreeChannel(playback_channel);
  playback_channel = DMA_CHANNEL_NONE;

  free_record_channel:
  DMADRV_FreeChannel(record_channel);
  record_channel = DMA_CHANNEL_NONE;
#endif

  free_usart_dev:
  sl_hal_usart_disable(dev);

  sl_device_peripheral_disable_bus_clock(I2S_USART);

  GPIO->USARTROUTE[I2S_USART_IDX].ROUTEEN = 0;

  sl_hal_gpio_set_pin_mode(&gpio_i2s_sdi, SL_GPIO_MODE_DISABLED, false);
  sl_hal_gpio_set_pin_mode(&gpio_i2s_sdo, SL_GPIO_MODE_DISABLED, false);
  sl_hal_gpio_set_pin_mode(&gpio_i2s_bclk, SL_GPIO_MODE_DISABLED, false);
  sl_hal_gpio_set_pin_mode(&gpio_i2s_lrclk, SL_GPIO_MODE_DISABLED, false);

#if !I2S_MODE_LEADER
  // Deinitialize the leader-mode codec.
  i2scodec_deinit();

  stop_mclk_timer:
#endif

#if (I2S_MCLK_SOURCE == I2S_MCLK_SOURCE_INTERNAL)
#if defined(I2S_MCLK_TIMER)
  sl_hal_timer_stop(mclk_timer_dev);
  sl_hal_timer_disable(mclk_timer_dev);
  mclk_timer_dev = NULL;

  sl_device_peripheral_disable_bus_clock(I2S_MCLK_TIMER);

  GPIO->TIMERROUTE[I2S_MCLK_TIMER_IDX].ROUTEEN = 0;
#elif defined(I2S_MCLK_CMU)
  sl_clock_manager_set_gpio_clock_output(SL_CLOCK_MANAGER_EXPORT_CLOCK_SOURCE_DISABLED,
                                         I2S_MCLK_CMU,
                                         1U,
                                         I2S_MCLK_PORT,
                                         I2S_MCLK_PIN);
#endif

  sl_hal_gpio_set_pin_mode(&gpio_i2s_mclk, SL_GPIO_MODE_DISABLED, false);
 #endif

  return false;
}

bool i2s_deinit(void)
{
  bool ret = true;
  Ecode_t ecode;

  if (!i2s_usart_dev) {
    return true;
  }

#if I2S_MODE_LEADER
  // Deinitialize the follower-mode codec.
  if (!i2scodec_deinit()) {
    ret = false;
  }
#endif

  sl_hal_usart_disable_tx(i2s_usart_dev);
  sl_hal_usart_disable_rx(i2s_usart_dev);
  sl_hal_usart_clear_tx(i2s_usart_dev);
  sl_hal_usart_clear_rx(i2s_usart_dev);

#if I2S_SPLIT_MODE
  dma_deinit_channel(playback_channel_right);
  dma_deinit_channel(playback_channel_left);
  dma_deinit_channel(record_channel_right);
  dma_deinit_channel(record_channel_left);
#else
  dma_deinit_channel(playback_channel);
  dma_deinit_channel(record_channel);
#endif

  sl_hal_usart_disable(i2s_usart_dev);

  sl_device_peripheral_disable_bus_clock(I2S_USART);

  GPIO->USARTROUTE[I2S_USART_IDX].ROUTEEN = 0;

#if I2S_SPLIT_MODE
  ecode = DMADRV_FreeChannel(playback_channel_right);
  playback_channel_right = DMA_CHANNEL_NONE;
  if (ecode != ECODE_EMDRV_DMADRV_OK) {
    ret = false;
  }

  ecode = DMADRV_FreeChannel(playback_channel_left);
  playback_channel_left = DMA_CHANNEL_NONE;
  if (ecode != ECODE_EMDRV_DMADRV_OK) {
    ret = false;
  }

  ecode = DMADRV_FreeChannel(record_channel_right);
  record_channel_right = DMA_CHANNEL_NONE;
  if (ecode != ECODE_EMDRV_DMADRV_OK) {
    ret = false;
  }

  ecode = DMADRV_FreeChannel(record_channel_left);
  record_channel_left = DMA_CHANNEL_NONE;
  if (ecode != ECODE_EMDRV_DMADRV_OK) {
    ret = false;
  }
#else
  ecode = DMADRV_FreeChannel(playback_channel);
  playback_channel = DMA_CHANNEL_NONE;
  if (ecode != ECODE_EMDRV_DMADRV_OK) {
    ret = false;
  }

  ecode = DMADRV_FreeChannel(record_channel);
  record_channel = DMA_CHANNEL_NONE;
  if (ecode != ECODE_EMDRV_DMADRV_OK) {
    ret = false;
  }
#endif

  sl_hal_gpio_set_pin_mode(&gpio_i2s_sdi, SL_GPIO_MODE_DISABLED, false);
  sl_hal_gpio_set_pin_mode(&gpio_i2s_sdo, SL_GPIO_MODE_DISABLED, false);
  sl_hal_gpio_set_pin_mode(&gpio_i2s_bclk, SL_GPIO_MODE_DISABLED, false);
  sl_hal_gpio_set_pin_mode(&gpio_i2s_lrclk, SL_GPIO_MODE_DISABLED, false);

#if !I2S_MODE_LEADER
  // Deinitialize the leader-mode codec.
  if (!i2scodec_deinit()) {
    ret = false;
  }
#endif

#if (I2S_MCLK_SOURCE == I2S_MCLK_SOURCE_INTERNAL)
#if defined(I2S_MCLK_TIMER)
  sl_hal_timer_stop(mclk_timer_dev);
  sl_hal_timer_disable(mclk_timer_dev);
  mclk_timer_dev = NULL;

  sl_device_peripheral_disable_bus_clock(I2S_MCLK_TIMER);

  GPIO->TIMERROUTE[I2S_MCLK_TIMER_IDX].ROUTEEN = 0;
#elif defined(I2S_MCLK_CMU)
  sl_clock_manager_set_gpio_clock_output(SL_CLOCK_MANAGER_EXPORT_CLOCK_SOURCE_DISABLED,
                                         I2S_MCLK_CMU,
                                         1U,
                                         I2S_MCLK_PORT,
                                         I2S_MCLK_PIN);
#endif

  sl_hal_gpio_set_pin_mode(&gpio_i2s_mclk, SL_GPIO_MODE_DISABLED, false);
#endif

  i2s_usart_dev = NULL;

  return ret;
}

#if I2S_SPLIT_MODE
bool i2s_playback(const i2s_sample_t *samples, unsigned int spc, dma_callback_t cb, void *param, bool start, bool block)
{
  bool ret;
  dma_sg_entry_t sg_left;
  dma_sg_entry_t sg_right;

  if (unlikely(!i2s_usart_dev || !samples || !spc)) {
    return false;
  }

  if (unlikely(spc > DMA_DESCRIPTOR_MAX_COUNT)) {
    return false;
  }

  if (unlikely(!dma_check_chains(1, block, 2, &playback_chain_left, &playback_chain_right))) {
    return false;
  }

  sg_left.data = samples;
  sg_left.len = spc;
  sg_left.cb = NULL;
  sg_left.param = NULL;

  sg_right.data = samples + 1;
  sg_right.len = spc;
  sg_right.cb = cb;
  sg_right.param = param;

  // All error conditions have been checked beforehand, so the DMA queueing is not expected to fail

  ret = dma_transmit(&playback_chain_left, &sg_left, 1, false, false);
  if (unlikely(!ret)) {
    return ret;
  }

  ret = dma_transmit(&playback_chain_right, &sg_right, 1, false, false);
  if (unlikely(!ret)) {
    return ret;
  }

  if (unlikely(start)) {
    ret = dma_start_chains(2, &playback_chain_left, &playback_chain_right);
    if (likely(ret)) {
      sl_hal_usart_enable_tx(i2s_usart_dev);
    }
  }

  return true;
}

bool i2s_record(i2s_sample_t *samples, unsigned int spc, dma_callback_t cb, void *param, bool start, bool block)
{
  bool ret;

  if (unlikely(!i2s_usart_dev || !samples || !spc)) {
    return false;
  }

  if (unlikely(spc > DMA_DESCRIPTOR_MAX_COUNT)) {
    return false;
  }

  if (unlikely(!dma_check_chains(1, block, 2, &record_chain_left, &record_chain_right))) {
    return false;
  }

  // All error conditions have been checked beforehand, so the DMA queueing is not expected to fail

  ret = dma_receive(&record_chain_left, samples, spc, NULL, NULL, false, false);
  if (unlikely(!ret)) {
    return ret;
  }

  ret = dma_receive(&record_chain_right, samples + 1, spc, cb, param, false, false);
  if (unlikely(!ret)) {
    return ret;
  }

  if (unlikely(start)) {
    ret = dma_start_chains(2, &record_chain_left, &record_chain_right);
    if (likely(ret)) {
      sl_hal_usart_enable_rx(i2s_usart_dev);
    }
  }

  return true;
}

bool i2s_playback_start(void)
{
  bool ret;

  if (unlikely(!i2s_usart_dev)) {
    return false;
  }

  ret = dma_start_chains(2, &playback_chain_left, &playback_chain_right);
  if (likely(ret)) {
    sl_hal_usart_enable_tx(i2s_usart_dev);
  }

  return ret;
}

bool i2s_playback_stop(void)
{
  bool ret;

  if (unlikely(!i2s_usart_dev)) {
    return false;
  }

  ret = dma_stop_chains(2, &playback_chain_left, &playback_chain_right);
  sl_hal_usart_disable_tx(i2s_usart_dev);
  sl_hal_usart_clear_tx(i2s_usart_dev);

  return ret;
}

bool i2s_record_start(void)
{
  bool ret;

  if (unlikely(!i2s_usart_dev)) {
    return false;
  }

  ret = dma_start_chains(2, &record_chain_left, &record_chain_right);
  if (likely(ret)) {
    sl_hal_usart_enable_rx(i2s_usart_dev);
  }

  return ret;
}

bool i2s_record_stop(void)
{
  bool ret;

  if (unlikely(!i2s_usart_dev)) {
    return false;
  }

  ret = dma_stop_chains(2, &record_chain_left, &record_chain_right);
  sl_hal_usart_disable_rx(i2s_usart_dev);
  sl_hal_usart_clear_rx(i2s_usart_dev);

  return ret;
}

bool i2s_is_playing(void)
{
  if (unlikely(!i2s_usart_dev)) {
    return false;
  }

  return dma_poll_chains(2, &playback_chain_left, &playback_chain_right);
}

bool i2s_is_recording(void)
{
  if (unlikely(!i2s_usart_dev)) {
    return false;
  }

  return dma_poll_chains(2, &record_chain_left, &record_chain_right);
}

bool i2s_set_playback_monitoring(bool enable)
{
  if (unlikely(!i2s_usart_dev)) {
    return false;
  }

  // Channels are consumed in left-right order, monitor the right channel
  // to determine the number of full stereo samples available.
  return dma_chain_set_tx_monitoring(&playback_chain_right, enable);
}

bool i2s_get_playback_level(uint16_t *level)
{
  if (unlikely(!i2s_usart_dev || !level)) {
    return false;
  }

  return dma_chain_get_tx_level(&playback_chain_right, level);
}

#else
bool i2s_playback(const i2s_sample_t *samples, unsigned int spc, dma_callback_t cb, void *param, bool start, bool block)
{
  bool ret;
  dma_sg_entry_t sg;

  if (unlikely(!i2s_usart_dev || !samples || !spc)) {
    return false;
  }

  if (unlikely(spc > (DMA_DESCRIPTOR_MAX_COUNT / I2S_CHANNELS))) {
    return false;
  }

  sg.data = samples;
  sg.len = spc * I2S_CHANNELS;
  sg.cb = cb;
  sg.param = param;

  ret = dma_transmit(&playback_chain, &sg, 1, false, block);
  if (unlikely(!ret)) {
    return ret;
  }

  if (unlikely(start)) {
    ret = dma_start_chain(&playback_chain);
    if (likely(ret)) {
      sl_hal_usart_enable_tx(i2s_usart_dev);
    }
  }

  return true;
}

bool i2s_record(i2s_sample_t *samples, unsigned int spc, dma_callback_t cb, void *param, bool start, bool block)
{
  bool ret;

  if (unlikely(!i2s_usart_dev || !samples || !spc)) {
    return false;
  }

  if (unlikely(spc > (DMA_DESCRIPTOR_MAX_COUNT / I2S_CHANNELS))) {
    return false;
  }

  ret = dma_receive(&record_chain, samples, spc * I2S_CHANNELS, cb, param, false, block);
  if (unlikely(!ret)) {
    return ret;
  }

  if (unlikely(start)) {
    ret = dma_start_chain(&record_chain);
    if (likely(ret)) {
      sl_hal_usart_enable_rx(i2s_usart_dev);
    }
  }

  return true;
}

bool i2s_playback_start(void)
{
  bool ret;

  if (unlikely(!i2s_usart_dev)) {
    return false;
  }

  ret = dma_start_chain(&playback_chain);
  if (likely(ret)) {
    sl_hal_usart_enable_tx(i2s_usart_dev);
  }

  return ret;
}

bool i2s_playback_stop(void)
{
  bool ret;

  if (unlikely(!i2s_usart_dev)) {
    return false;
  }

  ret = dma_stop_chain(&playback_chain);
  sl_hal_usart_disable_tx(i2s_usart_dev);
  sl_hal_usart_clear_tx(i2s_usart_dev);

  return ret;
}

bool i2s_record_start(void)
{
  bool ret;

  if (unlikely(!i2s_usart_dev)) {
    return false;
  }

  ret = dma_start_chain(&record_chain);
  if (likely(ret)) {
    sl_hal_usart_enable_rx(i2s_usart_dev);
  }

  return ret;
}

bool i2s_record_stop(void)
{
  bool ret;

  if (unlikely(!i2s_usart_dev)) {
    return false;
  }

  ret = dma_stop_chain(&record_chain);
  sl_hal_usart_disable_rx(i2s_usart_dev);
  sl_hal_usart_clear_rx(i2s_usart_dev);

  return ret;
}

bool i2s_is_playing(void)
{
  if (unlikely(!i2s_usart_dev)) {
    return false;
  }

  return dma_poll_chain(&playback_chain);
}

bool i2s_is_recording(void)
{
  if (unlikely(!i2s_usart_dev)) {
    return false;
  }

  return dma_poll_chain(&record_chain);
}

bool i2s_set_playback_monitoring(bool enable)
{
  if (unlikely(!i2s_usart_dev)) {
    return false;
  }

  return dma_chain_set_tx_monitoring(&playback_chain, enable);
}

bool i2s_get_playback_level(uint16_t *level)
{
  uint16_t dma_units;

  if (unlikely(!i2s_usart_dev || !level)) {
    return false;
  }

  if (!dma_chain_get_tx_level(&playback_chain, &dma_units)) {
    return false;
  }

  *level = dma_units / I2S_CHANNELS;

  return true;
}
#endif

/** @} (end addtogroup i2s) */

#endif
