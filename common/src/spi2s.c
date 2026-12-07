/***************************************************************************//**
 * @file spi2s.c
 * @brief Low-level I2S-over-SPI driver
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

#if BOARD_HAVE_SPI2S

#include "i2s.h"
#include "i2scodec.h"

#include "common_tools.h"
#include "dma_driver.h"
#include "i2s_common.h"

#include <sl_clock_manager.h>
#include <sl_gpio.h>
#include <sl_hal_gpio.h>
#include <sl_hal_prs.h>
#include <sl_hal_eusart.h>
#include <sl_hal_timer.h>

#include <ecode.h>
#include <dmadrv.h>

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "sl_clock_manager_oscillator_config.h"
#include "spi2s_config.h"

#include "pin_config.h"

/***************************************************************************//**
 * @addtogroup spi2s Low-level I2S-over-SPI driver in leader mode
 * @{
 ******************************************************************************/

#if (I2S_BITS_PER_SLOT > I2S_BITS_PER_SAMPLE)
#error "Slots wider than the sample width are not supported yet!"
#endif

#if (I2S_BITS_PER_SAMPLE > 16U)
#error "Support for 24-bit and 32-bit samples are not implemented yet!"
#endif

#if (I2S_MCLK_SOURCE == I2S_MCLK_SOURCE_INTERNAL) && ((defined(SPI2S_MCLK_TIMER) ^ defined(SPI2S_MCLK_CMU)) == 0)
#error "Exactly one of SPI2S_MCLK_TIMER or SPI2S_MCLK_CMU must be defined"
#endif

#define SPI2S_IDLE_DATA                     0x0000U
#define I2S_LRCLK_MASK                      (1U << I2S_LRCLK_PIN)

/// DMA descriptor chain for the interleaved audio playback
static DEFINE_DMA_DESCRIPTOR_CHAIN(playback_chain, I2S_TX_QUEUE_LENGTH);

/// DMA descriptor chain for the interleaved audio recording
static DEFINE_DMA_DESCRIPTOR_CHAIN(record_chain, I2S_RX_QUEUE_LENGTH);

// The interface must run at all times, so even when when the application did not
// set anything up, the RX FIFO must be emptied and the TX FIFO must be filled by
// launching continuous dummy transfers immediately until the normal playback/recording
// continues.
// Care must be taken to not the the RX/TX FIFOs overrun/underrun and not stop
// the transfers between the left and right channels, otherwise the playback/recording
// will go out of sync with the codec.
static dma_descriptor_t overflow_tx_desc;
static dma_descriptor_t overflow_rx_desc;

static unsigned int playback_channel = DMA_CHANNEL_NONE;
static unsigned int record_channel = DMA_CHANNEL_NONE;

static const sl_gpio_t gpio_spi2s_guard = {
  .port = SPI2S_GUARD_PORT,
  .pin = SPI2S_GUARD_PIN,
};

#if (I2S_MCLK_SOURCE == I2S_MCLK_SOURCE_INTERNAL) || ((I2S_MCLK_SOURCE == I2S_MCLK_SOURCE_EXTERNAL) && I2S_MODE_LEADER)
static const sl_gpio_t gpio_spi2s_mclk = {
  .port = I2S_MCLK_PORT,
  .pin = I2S_MCLK_PIN,
};
#endif

static const sl_gpio_t gpio_spi2s_bclk = {
  .port = I2S_BCLK_PORT,
  .pin = I2S_BCLK_PIN,
};

static const sl_gpio_t gpio_spi2s_lrclk = {
  .port = I2S_LRCLK_PORT,
  .pin = I2S_LRCLK_PIN,
};

static const sl_gpio_t gpio_spi2s_sdi = {
  .port = I2S_SDI_PORT,
  .pin = I2S_SDI_PIN,
};

static const sl_gpio_t gpio_spi2s_sdo = {
  .port = I2S_SDO_PORT,
  .pin = I2S_SDO_PIN,
};

#if !SPI2S_TIMER_MODE_WIRED
#if I2S_MODE_LEADER
static const sl_hal_prs_async_channel_init_t prs_spi2s_guard_trig = {
  .channel = SPI2S_GUARD_TRIG_PRS,
  .logic = SL_HAL_PRS_LOGIC_A,
  .producer_signal = SPI2S_GUARD_TRIG,
  .consumer_event = SL_HAL_PRS_CONSUMER_NONE,
};

static const sl_hal_prs_async_channel_init_t prs_spi2s_guard_src = {
  .channel = SPI2S_GUARD_SRC_PRS,
  .logic = SL_HAL_PRS_LOGIC_A,
  .producer_signal = SPI2S_GUARD_SRC,
  .consumer_event = SL_HAL_PRS_CONSUMER_NONE,
};
#else
static const sl_hal_prs_async_channel_init_t prs_spi2s_guard_trig = {
  .channel = SPI2S_GUARD_TRIG_PRS,
  .logic = SL_HAL_PRS_LOGIC_A,
  .producer_signal = PRS_ASYNC_CH_CTRL_SOURCESEL_GPIO | SPI2S_LRCLK_EXTI,
  .consumer_event = SL_HAL_PRS_CONSUMER_NONE,
};

static const sl_hal_prs_async_channel_init_t prs_spi2s_guard_src = {
  .channel = SPI2S_GUARD_SRC_PRS,
  .logic = SL_HAL_PRS_LOGIC_A,
  .producer_signal = PRS_ASYNC_CH_CTRL_SOURCESEL_GPIO | SPI2S_BCLK_EXTI,
  .consumer_event = SL_HAL_PRS_CONSUMER_NONE,
};
#endif
#endif

static const sl_hal_prs_async_channel_init_t prs_spi2s_guard_start = {
  .channel = SPI2S_GUARD_START_PRS,
  .logic = SL_HAL_PRS_LOGIC_A,
  .producer_signal = SPI2S_GUARD_START,
  .consumer_event = SL_HAL_PRS_CONSUMER_NONE,
};

static EUSART_TypeDef *spi2s_eusart_dev = NULL;
static TIMER_TypeDef *guard_timer_dev = NULL;

#if (I2S_MCLK_SOURCE == I2S_MCLK_SOURCE_INTERNAL) && defined(SPI2S_MCLK_TIMER)
static TIMER_TypeDef *mclk_timer_dev = NULL;
#endif

#if I2S_MODE_LEADER
static TIMER_TypeDef *bclk_timer_dev = NULL;
static TIMER_TypeDef *lrclk_timer_dev = NULL;
#endif

bool i2s_init(void)
{
  CORE_DECLARE_IRQ_STATE;
  EUSART_TypeDef *dev;

  if (spi2s_eusart_dev) {
    return true;
  }

  sl_clock_manager_enable_bus_clock(SL_BUS_CLOCK_GPIO);
  sl_clock_manager_enable_bus_clock(SL_BUS_CLOCK_PRS);

  // Set up the MCLK signal routing.

#if (I2S_MCLK_SOURCE == I2S_MCLK_SOURCE_EXTERNAL) && I2S_MODE_LEADER
  // An external MCLK signal is only used in leader mode as input to derive the BCLK.
  // Nothing else to do.
  sl_hal_gpio_set_pin_mode(&gpio_spi2s_mclk, SL_GPIO_MODE_INPUT, false);
#elif (I2S_MCLK_SOURCE == I2S_MCLK_SOURCE_INTERNAL)
  sl_hal_gpio_set_pin_mode(&gpio_spi2s_mclk, SL_GPIO_MODE_PUSH_PULL, false);

#if defined(SPI2S_MCLK_TIMER)
  // If the MCLK generation uses a timer, set it up
  GPIO->TIMERROUTE[SPI2S_MCLK_TIMER_IDX].ROUTEEN = 0;

  GPIO->TIMERROUTE[SPI2S_MCLK_TIMER_IDX].CC0ROUTE =
    (I2S_MCLK_PORT << _GPIO_TIMER_CC0ROUTE_PORT_SHIFT)
    | (I2S_MCLK_PIN << _GPIO_TIMER_CC0ROUTE_PIN_SHIFT);

  GPIO->TIMERROUTE[SPI2S_MCLK_TIMER_IDX].ROUTEEN = GPIO_TIMER_ROUTEEN_CC0PEN;

  uint32_t mclk_root_freq;

  sl_device_peripheral_enable_bus_clock(SPI2S_MCLK_TIMER);
  sl_device_peripheral_get_clock_frequency(SPI2S_MCLK_TIMER, &mclk_root_freq);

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

  mclk_timer_dev = sl_device_peripheral_timer_get_base_addr(SPI2S_MCLK_TIMER);

  sl_hal_timer_reset(mclk_timer_dev);
  sl_hal_timer_init(mclk_timer_dev, &mclk_timer);
  sl_hal_timer_enable(mclk_timer_dev);
  sl_hal_timer_set_top(mclk_timer_dev, (mclk_root_freq / (2 * I2S_MCLK_FREQ)) - 1U);
  sl_hal_timer_channel_init(mclk_timer_dev, 0, &mclk_timer_out);

  sl_hal_timer_start(mclk_timer_dev);
#elif defined(SPI2S_MCLK_CMU)
  sl_clock_manager_set_gpio_clock_output(SL_CLOCK_MANAGER_EXPORT_CLOCK_SOURCE_HFEXPCLK,
                                         SPI2S_MCLK_CMU,
                                         SL_CLOCK_MANAGER_DPLL_FREQ / I2S_MCLK_FREQ,
                                         I2S_MCLK_PORT,
                                         I2S_MCLK_PIN);
#endif
#endif

#if I2S_MODE_LEADER
  // Set up BCLK as output for leader mode, generated by a timer.

  sl_hal_gpio_set_pin_mode(&gpio_spi2s_bclk, SL_GPIO_MODE_PUSH_PULL, false);

  uint32_t bclk_routeen = GPIO_TIMER_ROUTEEN_CC0PEN;

  GPIO->TIMERROUTE[SPI2S_BCLK_TIMER_IDX].ROUTEEN = 0;

  GPIO->TIMERROUTE[SPI2S_BCLK_TIMER_IDX].CC0ROUTE =
    (I2S_BCLK_PORT << _GPIO_TIMER_CC0ROUTE_PORT_SHIFT)
    | (I2S_BCLK_PIN << _GPIO_TIMER_CC0ROUTE_PIN_SHIFT);

#if (I2S_MCLK_SOURCE != I2S_MCLK_SOURCE_NONE) && SPI2S_TIMER_MODE_WIRED
  // If there is an MCLK, either input or output, the BCLK timer shall be clocked
  // by it, unless the timer is free-running.
  // In direct wiring mode, CC1 is going to be the clock source.
  GPIO->TIMERROUTE[SPI2S_BCLK_TIMER_IDX].CC1ROUTE =
    (I2S_MCLK_PORT << _GPIO_TIMER_CC1ROUTE_PORT_SHIFT)
    | (I2S_MCLK_PIN << _GPIO_TIMER_CC1ROUTE_PIN_SHIFT);

  bclk_routeen |= GPIO_TIMER_ROUTEEN_CC1PEN;
#endif

  GPIO->TIMERROUTE[SPI2S_BCLK_TIMER_IDX].ROUTEEN = bclk_routeen;

  uint32_t bclk_root_freq;

  sl_device_peripheral_enable_bus_clock(SPI2S_BCLK_TIMER);
  sl_device_peripheral_get_clock_frequency(SPI2S_BCLK_TIMER, &bclk_root_freq);

  sl_hal_timer_init_t bclk_timer = SL_HAL_TIMER_INIT_DEFAULT;

  // The rest of the leader-mode timing is going to be started last, independent of the MCLK source,
  // triggered by BCLK.
  bclk_timer.reload_start_default = true;
  bclk_timer.input_enable_sync = false;
  bclk_timer.output_disable_sync = false;

  sl_hal_timer_channel_init_t bclk_timer_out = SL_HAL_TIMER_CHANNEL_INIT_DEFAULT;

  bclk_timer_out.input_capture_edge = SL_HAL_TIMER_CHANNEL_EDGE_NONE;
  bclk_timer_out.channel_mode = SL_HAL_TIMER_CHANNEL_MODE_COMPARE;
  bclk_timer_out.output_initial_state = false;
  bclk_timer_out.compare_overflow_output_action = SL_HAL_TIMER_CHANNEL_OUTPUT_ACTION_TOGGLE;
  bclk_timer_out.prs_output = true;

#if (I2S_MCLK_SOURCE != I2S_MCLK_SOURCE_NONE) && SPI2S_TIMER_MODE_WIRED
  // If there is an MCLK, either input or output, the BCLK timer shall be clocked
  // by it, unless the timer is not free-running.
  // In direct wiring mode, prepare CC1 to be the clock source.
  sl_hal_timer_channel_init_t bclk_timer_in = SL_HAL_TIMER_CHANNEL_INIT_DEFAULT;

  bclk_timer_in.input_capture_edge = SL_HAL_TIMER_CHANNEL_EDGE_BOTH;
  bclk_timer_in.channel_mode = SL_HAL_TIMER_CHANNEL_MODE_CAPTURE;
  bclk_timer_in.output_initial_state = false;
  bclk_timer_in.prs_output = true;

  bclk_timer.clock_select = SL_HAL_TIMER_CLKSEL_CC1;

  bclk_root_freq = 2 * I2S_MCLK_FREQ;
#endif

  bclk_timer_dev = sl_device_peripheral_timer_get_base_addr(SPI2S_BCLK_TIMER);

  sl_hal_timer_reset(bclk_timer_dev);
  sl_hal_timer_init(bclk_timer_dev, &bclk_timer);
  sl_hal_timer_enable(bclk_timer_dev);
  sl_hal_timer_set_top(bclk_timer_dev, (bclk_root_freq / (2 * I2S_BCLK_FREQ)) - 1U);
  sl_hal_timer_channel_init(bclk_timer_dev, 0, &bclk_timer_out);

#if (I2S_MCLK_SOURCE != I2S_MCLK_SOURCE_NONE) && SPI2S_TIMER_MODE_WIRED
  // If there is an MCLK, either input or output, the BCLK timer shall be clocked
  // by it, unless the timer is not free-running.
  // In direct wiring mode, configure CC1 to be the clock source.
  sl_hal_timer_channel_init(bclk_timer_dev, 1, &bclk_timer_in);
#endif

  // Set up LRCLK as output for leader mode, generated by a timer.

  sl_hal_gpio_set_pin_mode(&gpio_spi2s_lrclk, SL_GPIO_MODE_PUSH_PULL, false);

  uint32_t lrclk_routeen = GPIO_TIMER_ROUTEEN_CC0PEN;

  GPIO->TIMERROUTE[SPI2S_LRCLK_TIMER_IDX].ROUTEEN = 0;

  GPIO->TIMERROUTE[SPI2S_LRCLK_TIMER_IDX].CC0ROUTE =
    (I2S_LRCLK_PORT << _GPIO_TIMER_CC0ROUTE_PORT_SHIFT)
    | (I2S_LRCLK_PIN << _GPIO_TIMER_CC0ROUTE_PIN_SHIFT);

#if SPI2S_TIMER_MODE_WIRED
  // In direct wiring mode, CC1 is going to be the clock source.
  GPIO->TIMERROUTE[SPI2S_LRCLK_TIMER_IDX].CC1ROUTE =
    (I2S_BCLK_PORT << _GPIO_TIMER_CC1ROUTE_PORT_SHIFT)
    | (I2S_BCLK_PIN << _GPIO_TIMER_CC1ROUTE_PIN_SHIFT);

  lrclk_routeen |= GPIO_TIMER_ROUTEEN_CC1PEN;
#endif

  GPIO->TIMERROUTE[SPI2S_LRCLK_TIMER_IDX].ROUTEEN = lrclk_routeen;

  uint32_t lrclk_root_freq;

  sl_device_peripheral_enable_bus_clock(SPI2S_LRCLK_TIMER);
  sl_device_peripheral_get_clock_frequency(SPI2S_LRCLK_TIMER, &lrclk_root_freq);

  sl_hal_timer_init_t lrclk_timer = SL_HAL_TIMER_INIT_DEFAULT;

  lrclk_timer.reload_start_default = true;
  lrclk_timer.input_enable_sync = true;
  lrclk_timer.output_disable_sync = true;

  sl_hal_timer_channel_init_t lrclk_timer_out = SL_HAL_TIMER_CHANNEL_INIT_DEFAULT;

  lrclk_timer_out.input_capture_edge = SL_HAL_TIMER_CHANNEL_EDGE_NONE;
  lrclk_timer_out.channel_mode = SL_HAL_TIMER_CHANNEL_MODE_COMPARE;
  lrclk_timer_out.output_initial_state = false;
  lrclk_timer_out.compare_overflow_output_action = SL_HAL_TIMER_CHANNEL_OUTPUT_ACTION_TOGGLE;
  lrclk_timer_out.prs_output = true;

#if SPI2S_TIMER_MODE_WIRED
  // In direct wiring mode, prepare CC1 to be the clock source.
  sl_hal_timer_channel_init_t lrclk_timer_in = SL_HAL_TIMER_CHANNEL_INIT_DEFAULT;

  lrclk_timer_in.input_capture_edge = SL_HAL_TIMER_CHANNEL_EDGE_BOTH;
  lrclk_timer_in.channel_mode = SL_HAL_TIMER_CHANNEL_MODE_CAPTURE;
  lrclk_timer_in.output_initial_state = false;
  lrclk_timer_in.prs_output = true;

  lrclk_timer.clock_select = SL_HAL_TIMER_CLKSEL_CC1;

  lrclk_root_freq = 2 * I2S_BCLK_FREQ;
#endif

  lrclk_timer_dev = sl_device_peripheral_timer_get_base_addr(SPI2S_LRCLK_TIMER);

  sl_hal_timer_reset(lrclk_timer_dev);
  sl_hal_timer_init(lrclk_timer_dev, &lrclk_timer);
  sl_hal_timer_enable(lrclk_timer_dev);
  sl_hal_timer_set_top(lrclk_timer_dev, (lrclk_root_freq / (2 * I2S_SAMPLE_RATE)) - 1U);
  sl_hal_timer_channel_init(lrclk_timer_dev, 0, &lrclk_timer_out);

#if SPI2S_TIMER_MODE_WIRED
  // In direct wiring mode, configure CC1 to be the clock source.
  sl_hal_timer_channel_init(lrclk_timer_dev, 1, &lrclk_timer_in);
#endif

#else
  // Set up BCLK and LRCLK as input for follower mode.

  sl_hal_gpio_set_pin_mode(&gpio_spi2s_bclk, SL_GPIO_MODE_INPUT, false);
  sl_hal_gpio_set_pin_mode(&gpio_spi2s_lrclk, SL_GPIO_MODE_INPUT, false);

#if !SPI2S_TIMER_MODE_WIRED
  sl_hal_gpio_disable_interrupts(1U << SPI2S_LRCLK_EXTI);
  sl_hal_gpio_disable_interrupts(1U << SPI2S_BCLK_EXTI);
  sl_hal_gpio_configure_external_interrupt(&gpio_spi2s_lrclk, SPI2S_LRCLK_EXTI,
                                           SL_GPIO_INTERRUPT_RISING_FALLING_EDGE);
  sl_hal_gpio_configure_external_interrupt(&gpio_spi2s_bclk, SPI2S_BCLK_EXTI,
                                           SL_GPIO_INTERRUPT_RISING_FALLING_EDGE);
#endif
#endif

#if !I2S_MODE_LEADER
  // If the host is not in leader mode, initialize the codec in leader mode.
  // MCLK is expected to be running, other clocks are provided by the codec.
  // Rest of the host functionality require stable clocks.
  if (!i2scodec_init(I2S_MCLK_FREQ, I2S_BCLK_FREQ, I2S_SAMPLE_RATE, true)) {
    goto free_mclk_timer;
  }
#endif

  // Set up the guard signal routing, initializing the chip select.
  sl_hal_gpio_set_pin_mode(&gpio_spi2s_guard, SL_GPIO_MODE_PUSH_PULL, false);

  GPIO->TIMERROUTE[SPI2S_GUARD_TIMER_IDX].ROUTEEN = 0;

#if SPI2S_TIMER_MODE_WIRED
  // In direct wiring mode, CC1 is going to be the clock source.
  GPIO->TIMERROUTE[SPI2S_GUARD_TIMER_IDX].CC1ROUTE =
    (I2S_BCLK_PORT << _GPIO_TIMER_CC1ROUTE_PORT_SHIFT)
    | (I2S_BCLK_PIN << _GPIO_TIMER_CC1ROUTE_PIN_SHIFT);

  // In direct wiring mode, CC0 is going to be the start trigger.
  GPIO->TIMERROUTE[SPI2S_GUARD_TIMER_IDX].CC0ROUTE =
    (I2S_LRCLK_PORT << _GPIO_TIMER_CC0ROUTE_PORT_SHIFT)
    | (I2S_LRCLK_PIN << _GPIO_TIMER_CC0ROUTE_PIN_SHIFT);

  GPIO->TIMERROUTE[SPI2S_GUARD_TIMER_IDX].ROUTEEN = GPIO_TIMER_ROUTEEN_CC1PEN
                                                    | GPIO_TIMER_ROUTEEN_CC0PEN;
#endif

#if !SPI2S_TIMER_MODE_WIRED
  sl_hal_prs_async_init_channel(&prs_spi2s_guard_trig);
  sl_hal_prs_async_init_channel(&prs_spi2s_guard_src);
#endif

  sl_hal_prs_async_init_channel(&prs_spi2s_guard_start);
  sl_hal_prs_pin_output(SPI2S_GUARD_START_PRS, SL_HAL_PRS_TYPE_ASYNC, SPI2S_GUARD_PORT, SPI2S_GUARD_PIN);

  // Set up the EUSART interface for operating as I2S.

  GPIO->EUSARTROUTE[SPI2S_EUSART_IDX].ROUTEEN = 0;

// Could be used to switch pin directions
// The peripheral is always operated in follower mode, so TXROUTE/RXROUTE is swapped
#if 1
  sl_hal_gpio_set_pin_mode(&gpio_spi2s_sdi, SL_GPIO_MODE_INPUT, false);
  sl_hal_gpio_set_pin_mode(&gpio_spi2s_sdo, SL_GPIO_MODE_PUSH_PULL, false);

  GPIO->EUSARTROUTE[SPI2S_EUSART_IDX].TXROUTE =
    (I2S_SDI_PORT << _GPIO_EUSART_TXROUTE_PORT_SHIFT)
    | (I2S_SDI_PIN << _GPIO_EUSART_TXROUTE_PIN_SHIFT);
  GPIO->EUSARTROUTE[SPI2S_EUSART_IDX].RXROUTE =
    (I2S_SDO_PORT << _GPIO_EUSART_RXROUTE_PORT_SHIFT)
    | (I2S_SDO_PIN << _GPIO_EUSART_RXROUTE_PIN_SHIFT);
#else
  sl_hal_gpio_set_pin_mode(&gpio_spi2s_sdi, SL_GPIO_MODE_PUSH_PULL, false);
  sl_hal_gpio_set_pin_mode(&gpio_spi2s_sdo, SL_GPIO_MODE_INPUT, false);

  GPIO->EUSARTROUTE[SPI2S_EUSART_IDX].TXROUTE =
    (I2S_SDO_PORT << _GPIO_EUSART_TXROUTE_PORT_SHIFT)
    | (I2S_SDO_PIN << _GPIO_EUSART_TXROUTE_PIN_SHIFT);
  GPIO->EUSARTROUTE[SPI2S_EUSART_IDX].RXROUTE =
    (I2S_SDI_PORT << _GPIO_EUSART_RXROUTE_PORT_SHIFT)
    | (I2S_SDI_PIN << _GPIO_EUSART_RXROUTE_PIN_SHIFT);
#endif

  GPIO->EUSARTROUTE[SPI2S_EUSART_IDX].SCLKROUTE =
    (I2S_BCLK_PORT << _GPIO_EUSART_SCLKROUTE_PORT_SHIFT)
    | (I2S_BCLK_PIN << _GPIO_EUSART_SCLKROUTE_PIN_SHIFT);

  GPIO->EUSARTROUTE[SPI2S_EUSART_IDX].ROUTEEN =
    GPIO_EUSART_ROUTEEN_TXPEN
    | GPIO_EUSART_ROUTEEN_RXPEN;

  uint32_t spi_root_freq;

  sl_device_peripheral_enable_bus_clock(SPI2S_EUSART);
  sl_device_peripheral_get_clock_frequency(SPI2S_EUSART, &spi_root_freq);

  sl_hal_eusart_spi_init_t spi = SL_HAL_EUSART_SPI_MASTER_INIT_DEFAULT_HF;
  sl_hal_eusart_spi_advanced_init_t spi_adv = SL_HAL_EUSART_SPI_ADVANCED_INIT_DEFAULT;

  spi_adv.msb_first = true;
  spi_adv.auto_cs_enable = false;
  spi_adv.auto_tx_enable = false;
  spi_adv.cs_polarity = SL_HAL_EUSART_CS_ACTIVE_HIGH;
  spi_adv.default_tx_data = SPI2S_IDLE_DATA; // should not happen
  spi_adv.rx_fifo_watermark = SL_HAL_EUSART_FIFO_INTERRUPT_WATERMARK_FRAMES_TWO;
  spi_adv.tx_fifo_watermark = SL_HAL_EUSART_FIFO_INTERRUPT_WATERMARK_FRAMES_TWO;
  spi.master = false;
  spi.clock_mode = SL_HAL_EUSART_CLOCK_MODE_0;
  spi.clock_div = sl_hal_eusart_spi_calculate_clock_div(spi_root_freq, I2S_BCLK_FREQ);
  spi.advanced_config = &spi_adv;

  dev = sl_device_peripheral_eusart_get_base_addr(SPI2S_EUSART);

  uint32_t dma_unit_size;

  // NOLINTBEGIN(cppcoreguidelines-avoid-magic-numbers,readability-magic-numbers)
  switch (I2S_BITS_PER_SAMPLE) {
    default:
    case 16U:
      spi.data_bits = EUSART_FRAMECFG_DATABITS_SIXTEEN;
      dma_unit_size = LDMA_CH_CTRL_SIZE_HALFWORD;
      break;

    case 8U:
      spi.data_bits = EUSART_FRAMECFG_DATABITS_EIGHT;
      dma_unit_size = LDMA_CH_CTRL_SIZE_BYTE;
      break;
  }
  // NOLINTEND(cppcoreguidelines-avoid-magic-numbers,readability-magic-numbers)

  // Initialization calls reset internally
  sl_hal_eusart_init_spi(dev, &spi);
  sl_hal_eusart_enable(dev);

  sl_hal_eusart_disable_interrupts(dev, _EUSART_IEN_MASK);
  sl_hal_eusart_clear_interrupts(dev, _EUSART_IF_MASK);

  Ecode_t ret;

  ret = DMADRV_Init();
  if ((ret != ECODE_EMDRV_DMADRV_OK) && (ret != ECODE_EMDRV_DMADRV_ALREADY_INITIALIZED)) {
    goto free_eusart_dev;
  }

  DMA_DESCRIPTOR_CHAIN_INIT(playback_chain);
  DMA_DESCRIPTOR_CHAIN_INIT(record_chain);

  ret = DMADRV_AllocateChannel(&record_channel, NULL);
  if (ret != ECODE_EMDRV_DMADRV_OK) {
    goto free_eusart_dev;
  }

  ret = DMADRV_AllocateChannel(&playback_channel, NULL);
  if (ret != ECODE_EMDRV_DMADRV_OK) {
    goto free_record_channel;
  }

  if (!dma_init_overflow_tx(&overflow_tx_desc,
                            (void *)(uintptr_t)&dev->TXDATA,
                            LDMA_CH_CTRL_IGNORESREQ
                            | dma_unit_size
                            | LDMA_CH_CTRL_BLOCKSIZE_UNIT2,
                            I2S_OVERFLOW_BUFFER_SIZE_SPC * I2S_CHANNELS)) {
    goto free_playback_channel;
  }

  if (!dma_init_overflow_rx(&overflow_rx_desc,
                            (void *)(uintptr_t)&dev->RXDATA,
                            LDMA_CH_CTRL_IGNORESREQ
                            | dma_unit_size
                            | LDMA_CH_CTRL_BLOCKSIZE_UNIT2,
                            I2S_OVERFLOW_BUFFER_SIZE_SPC * I2S_CHANNELS)) {
    goto free_playback_channel;
  }

  if (!dma_chain_init_rx_continuous(&record_chain, record_channel,
                                    (void *)(uintptr_t)&dev->RXDATA,
                                    DMAREQ_SPI2S_RXFIFO,
                                    LDMA_CH_CTRL_IGNORESREQ
                                    | dma_unit_size
                                    | LDMA_CH_CTRL_DSTINC_ONE
                                    | LDMA_CH_CTRL_BLOCKSIZE_UNIT2,
                                    &overflow_rx_desc)) {
    goto free_playback_channel;
  }

  if (!dma_chain_init_tx_continuous(&playback_chain, playback_channel,
                                    (void *)(uintptr_t)&dev->TXDATA,
                                    DMAREQ_SPI2S_TXFIFO,
                                    LDMA_CH_CTRL_IGNORESREQ
                                    | dma_unit_size
                                    | LDMA_CH_CTRL_SRCINC_ONE
                                    | LDMA_CH_CTRL_BLOCKSIZE_UNIT2,
                                    &overflow_tx_desc)) {
    goto deinit_record_channel;
  }

  // Continue the setup of the guard timer, controlling the chip select.

  sl_device_peripheral_enable_bus_clock(SPI2S_GUARD_TIMER);

  sl_hal_timer_init_t guard_timer = SL_HAL_TIMER_INIT_DEFAULT;

  guard_timer.clock_select = SL_HAL_TIMER_CLKSEL_CC1;
  guard_timer.reload_start_default = true;
  guard_timer.count_one_shot = false;
  guard_timer.input_enable_sync = false;
  guard_timer.output_disable_sync = true;
  guard_timer.input_rise_action = SL_HAL_TIMER_INPUT_ACTION_NONE;
  guard_timer.input_fall_action = SL_HAL_TIMER_INPUT_ACTION_NONE;

  // CC2, used for generating the chip select N BCLK cycles after a rising edge on LRCLK
  sl_hal_timer_channel_init_t guard_out = SL_HAL_TIMER_CHANNEL_INIT_DEFAULT;

  guard_out.input_capture_edge = SL_HAL_TIMER_CHANNEL_EDGE_NONE;
  guard_out.channel_mode = SL_HAL_TIMER_CHANNEL_MODE_COMPARE;
  guard_out.output_initial_state = true;
  guard_out.compare_overflow_output_action = SL_HAL_TIMER_CHANNEL_OUTPUT_ACTION_CLEAR;
  guard_out.output_invert = true;
  guard_out.prs_output = true;

  // CC1, set the clock source of the guard timer to BCLK
  sl_hal_timer_channel_init_t guard_src = SL_HAL_TIMER_CHANNEL_INIT_DEFAULT;

  guard_src.input_capture_edge = SL_HAL_TIMER_CHANNEL_EDGE_RISING;
  guard_src.channel_mode = SL_HAL_TIMER_CHANNEL_MODE_CAPTURE;
#if !SPI2S_TIMER_MODE_WIRED
  guard_src.input_type = SL_HAL_TIMER_CHANNEL_INPUT_PRS_ASYNC_LEVEL;
#else
  guard_src.input_type = SL_HAL_TIMER_CHANNEL_INPUT_PIN;
#endif

  // CC0, used for starting the guard timer when a rising edge is detected on LRCLK
  sl_hal_timer_channel_init_t guard_trig = SL_HAL_TIMER_CHANNEL_INIT_DEFAULT;

  guard_trig.input_capture_edge = SL_HAL_TIMER_CHANNEL_EDGE_RISING;
  guard_trig.channel_mode = SL_HAL_TIMER_CHANNEL_MODE_CAPTURE;
  guard_trig.compare_overflow_output_action = SL_HAL_TIMER_CHANNEL_OUTPUT_ACTION_NONE;
#if !SPI2S_TIMER_MODE_WIRED
  guard_trig.input_type = SL_HAL_TIMER_CHANNEL_INPUT_PRS_ASYNC_LEVEL;
#else
  guard_trig.input_type = SL_HAL_TIMER_CHANNEL_INPUT_PIN;
#endif

  guard_timer_dev = sl_device_peripheral_timer_get_base_addr(SPI2S_GUARD_TIMER);

  sl_hal_timer_reset(guard_timer_dev);
  sl_hal_timer_init(guard_timer_dev, &guard_timer);
  sl_hal_timer_enable(guard_timer_dev);
  sl_hal_timer_set_counter(guard_timer_dev, 0);
  sl_hal_timer_set_top(guard_timer_dev, I2S_BITS_PER_SAMPLE + I2S_MODE_I2S - 1U);
  sl_hal_timer_clear_interrupts(guard_timer_dev, _TIMER_IF_MASK);

#if !SPI2S_TIMER_MODE_WIRED
  sl_hal_prs_connect_channel_consumer(SPI2S_GUARD_TRIG_PRS, SL_HAL_PRS_TYPE_ASYNC, SPI2S_GUARD_TRIG_CONSUMER);
  sl_hal_prs_connect_channel_consumer(SPI2S_GUARD_SRC_PRS, SL_HAL_PRS_TYPE_ASYNC, SPI2S_GUARD_SRC_CONSUMER);
#endif

  sl_hal_timer_channel_init(guard_timer_dev, 1, &guard_src);
  sl_hal_timer_channel_init(guard_timer_dev, 2, &guard_out);

  GPIO->EUSARTROUTE[SPI2S_EUSART_IDX].CSROUTE =
    (SPI2S_GUARD_PORT << _GPIO_EUSART_CSROUTE_PORT_SHIFT)
    | (SPI2S_GUARD_PIN << _GPIO_EUSART_CSROUTE_PIN_SHIFT);
  GPIO->EUSARTROUTE_SET[SPI2S_EUSART_IDX].ROUTEEN = GPIO_EUSART_ROUTEEN_CSPEN;

  sl_hal_eusart_enable_txrx(dev);

  sl_hal_timer_channel_init(guard_timer_dev, 0, &guard_trig);

#if I2S_MODE_LEADER
  // Have to launch BCLK manually in leader mode, regardless of the always running MCLK.
  sl_hal_timer_start(bclk_timer_dev);
#endif

  __CORE_ENTER_CRITICAL();

  while ((GPIO->P[I2S_LRCLK_PORT].DIN & I2S_LRCLK_MASK) != I2S_LRCLK_MASK) {
    // wait until LRCLK reads 1
  }

  while ((GPIO->P[I2S_LRCLK_PORT].DIN & I2S_LRCLK_MASK) == I2S_LRCLK_MASK) {
    // wait until LRCLK reads 0
  }

  // The SPI peripheral in follower mode immediately starts outputting the default TX data as soon as the
  // clock is present, even though the chip select is not even asserted!
  // Delay enabling the SCLK just before arming the guard timer.
  GPIO->EUSARTROUTE_SET[SPI2S_EUSART_IDX].ROUTEEN = GPIO_EUSART_ROUTEEN_SCLKPEN;

  // Arm the guard timer
  guard_timer_dev->CTRL_SET = (uint32_t)SL_HAL_TIMER_INPUT_ACTION_START << _TIMER_CTRL_RISEA_SHIFT;

  __CORE_EXIT_CRITICAL();

  while ((GPIO->P[SPI2S_GUARD_PORT].DIN & (1U << SPI2S_GUARD_PIN)) == 0U) {
    // Wait until the guard timer asserts chip select.
  }

  sl_hal_prs_async_combine_signals(SPI2S_GUARD_START_PRS, 0, SL_HAL_PRS_LOGIC_ONE);

  // Stop the guard timer to make the whole sequence restartable.
  sl_hal_timer_stop(guard_timer_dev);

#if I2S_MODE_LEADER
  // Initialize the codec in follower mode after all clocks are running and
  // the host interface is ready.
  if (!i2scodec_init(I2S_MCLK_FREQ, I2S_BCLK_FREQ, I2S_SAMPLE_RATE, false)) {
    goto stop_bclk_timer;
  }
#endif

  spi2s_eusart_dev = dev;

  return true;

#if I2S_MODE_LEADER
  stop_bclk_timer:
  sl_hal_timer_stop(bclk_timer_dev);
  sl_hal_timer_stop(lrclk_timer_dev);
  sl_hal_timer_stop(guard_timer_dev);

#if !SPI2S_TIMER_MODE_WIRED
  sl_hal_prs_connect_channel_consumer(SPI2S_GUARD_TRIG_PRS, SL_HAL_PRS_TYPE_ASYNC, SL_HAL_PRS_CONSUMER_NONE);
  sl_hal_prs_connect_channel_consumer(SPI2S_GUARD_SRC_PRS, SL_HAL_PRS_TYPE_ASYNC, SL_HAL_PRS_CONSUMER_NONE);
#endif

  sl_hal_timer_disable(guard_timer_dev);
  guard_timer_dev = NULL;

  sl_device_peripheral_disable_bus_clock(SPI2S_GUARD_TIMER);

  GPIO->TIMERROUTE[SPI2S_GUARD_TIMER_IDX].ROUTEEN = 0;

  sl_hal_eusart_disable_txrx(dev);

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

  free_eusart_dev:
  sl_hal_eusart_disable(dev);
  sl_hal_eusart_wait_ready(dev);

  sl_device_peripheral_disable_bus_clock(SPI2S_EUSART);

  GPIO->EUSARTROUTE[SPI2S_EUSART_IDX].ROUTEEN = 0;

  GPIO->PRSROUTE_CLR[0].ROUTEEN = 0x1U << SPI2S_GUARD_START_PRS;
  *(volatile uint32_t *)(&GPIO->PRSROUTE[0].ASYNCH0ROUTE + SPI2S_GUARD_START_PRS) = 0U;
  sl_hal_prs_async_connect_channel_producer(SPI2S_GUARD_START_PRS, SL_HAL_PRS_ASYNC_NONE);
#if !SPI2S_TIMER_MODE_WIRED
  sl_hal_prs_async_connect_channel_producer(SPI2S_GUARD_TRIG_PRS, SL_HAL_PRS_ASYNC_NONE);
  sl_hal_prs_async_connect_channel_producer(SPI2S_GUARD_SRC_PRS, SL_HAL_PRS_ASYNC_NONE);
#endif

#if I2S_MODE_LEADER
  sl_hal_timer_disable(lrclk_timer_dev);
  lrclk_timer_dev = NULL;

  sl_device_peripheral_disable_bus_clock(SPI2S_LRCLK_TIMER);

  GPIO->TIMERROUTE[SPI2S_LRCLK_TIMER_IDX].ROUTEEN = 0;

  sl_hal_timer_disable(bclk_timer_dev);
  bclk_timer_dev = NULL;

  sl_device_peripheral_disable_bus_clock(SPI2S_BCLK_TIMER);

  GPIO->TIMERROUTE[SPI2S_BCLK_TIMER_IDX].ROUTEEN = 0;
#else
  // Deinitialize the leader-mode codec.
  i2scodec_deinit();

  free_mclk_timer:
#endif

#if (I2S_MCLK_SOURCE == I2S_MCLK_SOURCE_INTERNAL)
#if defined(SPI2S_MCLK_TIMER)
  sl_hal_timer_stop(mclk_timer_dev);
  sl_hal_timer_disable(mclk_timer_dev);
  mclk_timer_dev = NULL;

  sl_device_peripheral_disable_bus_clock(SPI2S_MCLK_TIMER);

  GPIO->TIMERROUTE[SPI2S_MCLK_TIMER_IDX].ROUTEEN = 0;
#elif defined(SPI2S_MCLK_CMU)
  sl_clock_manager_set_gpio_clock_output(SL_CLOCK_MANAGER_EXPORT_CLOCK_SOURCE_DISABLED,
                                         SPI2S_MCLK_CMU,
                                         1U,
                                         I2S_MCLK_PORT,
                                         I2S_MCLK_PIN);
#endif
#endif

  GPIO->TIMERROUTE[SPI2S_GUARD_TIMER_IDX].ROUTEEN = 0;

  sl_hal_gpio_set_pin_mode(&gpio_spi2s_guard, SL_GPIO_MODE_DISABLED, false);
  sl_hal_gpio_set_pin_mode(&gpio_spi2s_sdi, SL_GPIO_MODE_DISABLED, false);
  sl_hal_gpio_set_pin_mode(&gpio_spi2s_sdo, SL_GPIO_MODE_DISABLED, false);
  sl_hal_gpio_set_pin_mode(&gpio_spi2s_bclk, SL_GPIO_MODE_DISABLED, false);
  sl_hal_gpio_set_pin_mode(&gpio_spi2s_lrclk, SL_GPIO_MODE_DISABLED, false);

#if (I2S_MCLK_SOURCE == I2S_MCLK_SOURCE_INTERNAL) || ((I2S_MCLK_SOURCE == I2S_MCLK_SOURCE_EXTERNAL) && I2S_MODE_LEADER)
  sl_hal_gpio_set_pin_mode(&gpio_spi2s_mclk, SL_GPIO_MODE_DISABLED, false);
#endif

  return false;
}

bool i2s_deinit(void)
{
  bool ret = true;
  Ecode_t ecode;

  if (!spi2s_eusart_dev) {
    return true;
  }

#if I2S_MODE_LEADER
  // Deinitialize the follower-mode codec.
  if (!i2scodec_deinit()) {
    ret = false;
  }
#endif

  sl_hal_eusart_disable_txrx(spi2s_eusart_dev);
  sl_hal_eusart_clear_tx(spi2s_eusart_dev);
  sl_hal_eusart_clear_rx(spi2s_eusart_dev);

  dma_deinit_channel(playback_channel);
  dma_deinit_channel(record_channel);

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

  sl_hal_eusart_disable(spi2s_eusart_dev);
  sl_hal_eusart_wait_ready(spi2s_eusart_dev);

  sl_device_peripheral_disable_bus_clock(SPI2S_EUSART);

  GPIO->EUSARTROUTE[SPI2S_EUSART_IDX].ROUTEEN = 0;

  GPIO->PRSROUTE_CLR[0].ROUTEEN = 0x1U << SPI2S_GUARD_START_PRS;
  *(volatile uint32_t *)(&GPIO->PRSROUTE[0].ASYNCH0ROUTE + SPI2S_GUARD_START_PRS) = 0U;
  sl_hal_prs_async_connect_channel_producer(SPI2S_GUARD_START_PRS, SL_HAL_PRS_ASYNC_NONE);
#if !SPI2S_TIMER_MODE_WIRED
  sl_hal_prs_connect_channel_consumer(SPI2S_GUARD_TRIG_PRS, SL_HAL_PRS_TYPE_ASYNC, SL_HAL_PRS_CONSUMER_NONE);
  sl_hal_prs_connect_channel_consumer(SPI2S_GUARD_SRC_PRS, SL_HAL_PRS_TYPE_ASYNC, SL_HAL_PRS_CONSUMER_NONE);
  sl_hal_prs_async_connect_channel_producer(SPI2S_GUARD_TRIG_PRS, SL_HAL_PRS_ASYNC_NONE);
  sl_hal_prs_async_connect_channel_producer(SPI2S_GUARD_SRC_PRS, SL_HAL_PRS_ASYNC_NONE);
#endif

  sl_hal_timer_stop(guard_timer_dev);
  sl_hal_timer_disable(guard_timer_dev);
  guard_timer_dev = NULL;

  sl_device_peripheral_disable_bus_clock(SPI2S_GUARD_TIMER);

  GPIO->TIMERROUTE[SPI2S_GUARD_TIMER_IDX].ROUTEEN = 0;

#if !I2S_MODE_LEADER
  // Deinitialize the leader-mode codec.
  if (!i2scodec_deinit()) {
    ret = false;
  }
#endif

#if I2S_MODE_LEADER
  sl_hal_timer_stop(bclk_timer_dev);
  sl_hal_timer_disable(bclk_timer_dev);
  bclk_timer_dev = NULL;

  sl_device_peripheral_disable_bus_clock(SPI2S_BCLK_TIMER);

  GPIO->TIMERROUTE[SPI2S_BCLK_TIMER_IDX].ROUTEEN = 0;

  sl_hal_timer_stop(lrclk_timer_dev);
  sl_hal_timer_disable(lrclk_timer_dev);
  lrclk_timer_dev = NULL;

  sl_device_peripheral_disable_bus_clock(SPI2S_LRCLK_TIMER);

  GPIO->TIMERROUTE[SPI2S_LRCLK_TIMER_IDX].ROUTEEN = 0;
#elif !SPI2S_TIMER_MODE_WIRED
  sl_hal_gpio_disable_interrupts((1U << SPI2S_LRCLK_EXTI) | (1U << SPI2S_BCLK_EXTI));
#endif

  sl_hal_gpio_set_pin_mode(&gpio_spi2s_guard, SL_GPIO_MODE_DISABLED, false);
  sl_hal_gpio_set_pin_mode(&gpio_spi2s_sdi, SL_GPIO_MODE_DISABLED, false);
  sl_hal_gpio_set_pin_mode(&gpio_spi2s_sdo, SL_GPIO_MODE_DISABLED, false);
  sl_hal_gpio_set_pin_mode(&gpio_spi2s_bclk, SL_GPIO_MODE_DISABLED, false);
  sl_hal_gpio_set_pin_mode(&gpio_spi2s_lrclk, SL_GPIO_MODE_DISABLED, false);

#if (I2S_MCLK_SOURCE == I2S_MCLK_SOURCE_INTERNAL)
#if defined(SPI2S_MCLK_TIMER)
  sl_hal_timer_stop(mclk_timer_dev);
  sl_hal_timer_disable(mclk_timer_dev);
  mclk_timer_dev = NULL;

  sl_device_peripheral_disable_bus_clock(SPI2S_MCLK_TIMER);

  GPIO->TIMERROUTE[SPI2S_MCLK_TIMER_IDX].ROUTEEN = 0;
#elif defined(SPI2S_MCLK_CMU)
  sl_clock_manager_set_gpio_clock_output(SL_CLOCK_MANAGER_EXPORT_CLOCK_SOURCE_DISABLED,
                                         SPI2S_MCLK_CMU,
                                         1U,
                                         I2S_MCLK_PORT,
                                         I2S_MCLK_PIN);
#endif
#endif

#if (I2S_MCLK_SOURCE == I2S_MCLK_SOURCE_INTERNAL) || ((I2S_MCLK_SOURCE == I2S_MCLK_SOURCE_EXTERNAL) && I2S_MODE_LEADER)
  sl_hal_gpio_set_pin_mode(&gpio_spi2s_mclk, SL_GPIO_MODE_DISABLED, false);
#endif

  spi2s_eusart_dev = NULL;

  return ret;
}

bool i2s_playback(const i2s_sample_t *samples, unsigned int spc, dma_callback_t cb, void *param, bool start, bool block)
{
  dma_sg_entry_t sg;

  if (unlikely(!spi2s_eusart_dev || !samples || !spc)) {
    return false;
  }

  if (unlikely(spc > (DMA_DESCRIPTOR_MAX_COUNT / I2S_CHANNELS))) {
    return false;
  }

  sg.data = samples;
  sg.len = spc * I2S_CHANNELS;
  sg.cb = cb;
  sg.param = param;

  return dma_transmit(&playback_chain, &sg, 1, start, block);
}

bool i2s_record(i2s_sample_t *samples, unsigned int spc, dma_callback_t cb, void *param, bool start, bool block)
{
  if (unlikely(!spi2s_eusart_dev || !samples || !spc)) {
    return false;
  }

  if (unlikely(spc > (DMA_DESCRIPTOR_MAX_COUNT / I2S_CHANNELS))) {
    return false;
  }

  return dma_receive(&record_chain, samples, spc * I2S_CHANNELS, cb, param, start, block);
}

bool i2s_playback_start(void)
{
  if (unlikely(!spi2s_eusart_dev)) {
    return false;
  }

  return dma_start_chain(&playback_chain);
}

bool i2s_playback_stop(void)
{
  if (unlikely(!spi2s_eusart_dev)) {
    return false;
  }

  return dma_stop_chain(&playback_chain);
}

bool i2s_record_start(void)
{
  if (unlikely(!spi2s_eusart_dev)) {
    return false;
  }

  return dma_start_chain(&record_chain);
}

bool i2s_record_stop(void)
{
  if (unlikely(!spi2s_eusart_dev)) {
    return false;
  }

  return dma_stop_chain(&record_chain);
}

bool i2s_is_playing(void)
{
  if (unlikely(!spi2s_eusart_dev)) {
    return false;
  }

  return dma_poll_chain(&playback_chain);
}

bool i2s_is_recording(void)
{
  if (unlikely(!spi2s_eusart_dev)) {
    return false;
  }

  return dma_poll_chain(&record_chain);
}

bool i2s_set_playback_monitoring(bool enable)
{
  if (unlikely(!spi2s_eusart_dev)) {
    return false;
  }

  return dma_chain_set_tx_monitoring(&playback_chain, enable);
}

bool i2s_get_playback_level(uint16_t *level)
{
  uint16_t dma_units;

  if (unlikely(!spi2s_eusart_dev || !level)) {
    return false;
  }

  if (!dma_chain_get_tx_level(&playback_chain, &dma_units)) {
    return false;
  }

  *level = dma_units / I2S_CHANNELS;

  return true;
}

/** @} (end addtogroup spi2s) */

#endif
