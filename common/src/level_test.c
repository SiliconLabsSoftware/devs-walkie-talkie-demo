/***************************************************************************//**
 * @file level_test.c
 * @brief Playback level test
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

#include "level_test.h"

#include "system.h"
#include "common_tools.h"
#include "asrc.h"
#include "audiobuf.h"
#include "lqueue.h"
#include "i2s.h"
#include "i2s_common_config.h"

#include <sl_clock_manager.h>
#include <sl_interrupt_manager.h>
#include <sl_hal_timer.h>

#if defined(SL_CATALOG_CLI_PRESENT) && BOARD_MODE_CLI
#include <sl_cli_handles.h>
#include <sl_cli_config.h>
#endif

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define TIMER_DEV                           SL_PERIPHERAL_TIMER0
#define PPB_SCALE                           1000000000LL
#define LEVEL_SAMPLE_INVALID                UINT16_MAX

#define PLAYBACK_TARGET_BUFFERS             (I2S_TX_QUEUE_LENGTH / 2U)
#define PLAY_COUNT_COMPLETED                1000

static bool ltest_started = false;
static volatile bool ltest_stopping = false;

static volatile unsigned int play_count = 0;

static TIMER_TypeDef *timer_dev = NULL;
static uint32_t timer_freq;
static uint32_t timer_period_ticks;
static int64_t timer_fractional_ticks;
static int64_t timer_fractional_accumulator;

static atomic_uint_least32_t level_sample;
static uint16_t level_sample_sequence;

static asrc_state_t asrc_state;
static bool asrc_enabled;
static uint32_t asrc_step_q30;

static DECLARE_LQUEUE(empty_buffers, I2S_TX_QUEUE_LENGTH);

static void ltest_buffer_complete(unsigned int ch, void *param)
{
  (void)ch;
  int16_t *buf = (int16_t *)param;

  if (ltest_stopping) {
    audiobuf_release(buf);
    return;
  }

  if (!lqueue_push(&empty_buffers, buf, false)) {
    goto free_buffer;
  }

  return;

  free_buffer:
  audiobuf_release(buf);

  ltest_stopping = true;
  i2s_playback_stop();

  common_stop = true;
}

static bool ltest_calculate_asrc_step(int ppb, uint32_t *step_q30)
{
  // The timer period is scaled by (1 + ppb), while the ASRC step is input/output.
  int64_t denominator = PPB_SCALE + (int64_t)ppb;
  if (denominator <= 0) {
    return false;
  }

  uint64_t numerator = (uint64_t)ASRC_STEP_UNITY_Q30 * (uint64_t)PPB_SCALE;
  uint64_t step = (numerator + (uint64_t)denominator / 2U) / (uint64_t)denominator;
  if (step == 0U || step > UINT32_MAX) {
    return false;
  }

  *step_q30 = (uint32_t)step;

  return true;
}

static bool ltest_queue(int16_t **bufptr, unsigned int spc)
{
  int16_t *buf = *bufptr;

  if (!i2s_playback(buf, spc, ltest_buffer_complete, buf, false, false)) {
    return false;
  }

  *bufptr = NULL;

  if (play_count == PLAY_COUNT_COMPLETED) {
    return i2s_is_playing();
  }

  play_count++;
  if (play_count >= PLAYBACK_TARGET_BUFFERS) {
    if (!i2s_playback_start()) {
      return false;
    }

    play_count = PLAY_COUNT_COMPLETED;
  }

  return true;
}

static void ltest_set_next_timer_period(void)
{
  uint32_t period_ticks = timer_period_ticks;

  timer_fractional_accumulator += timer_fractional_ticks;
  if (timer_fractional_accumulator >= PPB_SCALE) {
    period_ticks++;
    timer_fractional_accumulator -= PPB_SCALE;
  } else if (timer_fractional_accumulator <= -PPB_SCALE) {
    period_ticks--;
    timer_fractional_accumulator += PPB_SCALE;
  }

  sl_hal_timer_set_top(timer_dev, period_ticks - 1U);
}

static void ltest_timer_irq(void)
{
  int16_t *buf;
  unsigned int spc = I2S_DEFAULT_BUFFER_SIZE_SPC;

  sl_hal_timer_clear_interrupts(timer_dev, TIMER_IF_OF);

  if (ltest_stopping) {
    return;
  }

  buf = lqueue_pop(&empty_buffers, false);
  if (!buf) {
    goto error;
  }

  memset(buf, 0, I2S_CHANNELS * spc * sizeof(*buf));

  if (asrc_enabled) {
    if (!asrc_resample(&asrc_state, &buf, &spc, asrc_step_q30)) {
      goto free_buffer;
    }
  }

  if (spc == 0U) {
    if (!lqueue_push(&empty_buffers, buf, false)) {
      goto free_buffer;
    }

    buf = NULL;
    ltest_set_next_timer_period();
    return;
  }

  if (!ltest_queue(&buf, spc)) {
    goto free_buffer;
  }

  uint16_t playback_samples;

  if (!i2s_get_playback_level(&playback_samples)) {
    playback_samples = LEVEL_SAMPLE_INVALID;
  }

  level_sample_sequence++;
  __atomic_store(&level_sample,
                 ((uint32_t)level_sample_sequence << 16) | playback_samples,
                 memory_order_release);

  ltest_set_next_timer_period();

  return;

  free_buffer:
  if (buf) {
    audiobuf_release(buf);
  }

  error:
  ltest_stopping = true;
  i2s_playback_stop();

  common_stop = true;
}

void ltest_start(int ppb, bool compensate)
{
  int16_t *buf;

  sl_hal_timer_init_t timer = SL_HAL_TIMER_INIT_DEFAULT;
  uint64_t nominal_ticks;
  int64_t scaled_tick_error;
  int64_t whole_tick_error;
  int64_t adjusted_ticks;

  if (ltest_started) {
    return;
  }

  if (sl_interrupt_manager_set_irq_handler(TIMER0_IRQn, ltest_timer_irq) != SL_STATUS_OK) {
    return;
  }

  ltest_stopping = false;
  play_count = 0;
  level_sample_sequence = 0;
  __atomic_store(&level_sample, 0, memory_order_relaxed);

  (void)asrc_deinit(&asrc_state);
  asrc_enabled = false;
  asrc_step_q30 = ASRC_STEP_UNITY_Q30;
  if (compensate) {
    if (!ltest_calculate_asrc_step(ppb, &asrc_step_q30)
        || !asrc_init(&asrc_state, I2S_CHANNELS)) {
      goto error_asrc;
    }

    asrc_enabled = true;
  }

  lqueue_init(&empty_buffers);

  for (unsigned int i = 0; i < I2S_TX_QUEUE_LENGTH; i++) {
    buf = audiobuf_alloc();
    if (!buf) {
      goto free_empty_buffers;
    }

    memset(buf, 0, I2S_CHANNELS * I2S_DEFAULT_BUFFER_SIZE_SPC * sizeof(int16_t));

    if (!lqueue_push(&empty_buffers, buf, false)) {
      audiobuf_release(buf);
      goto free_empty_buffers;
    }
  }

  i2s_set_playback_monitoring(true);

  timer.input_enable_sync = false;
  timer.output_disable_sync = true;
  timer.prescaler = SL_HAL_TIMER_PRESCALER_DIV1;

  sl_device_peripheral_enable_bus_clock(TIMER_DEV);
  sl_device_peripheral_get_clock_frequency(TIMER_DEV, &timer_freq);

  nominal_ticks = ((uint64_t)timer_freq * AUDIO_BUFFER_SIZE_MS) / MSECS_PER_SEC;
  if ((nominal_ticks == 0U) || (nominal_ticks > UINT32_MAX)) {
    goto error_clock;
  }

  scaled_tick_error = (int64_t)nominal_ticks * ppb;
  whole_tick_error = scaled_tick_error / PPB_SCALE;
  timer_fractional_ticks = scaled_tick_error % PPB_SCALE;
  adjusted_ticks = (int64_t)nominal_ticks + whole_tick_error;

  // The fractional accumulator can adjust the base period by one timer tick.
  if ((adjusted_ticks < ((timer_fractional_ticks < 0) ? 2 : 1))
      || (adjusted_ticks > ((timer_fractional_ticks > 0) ? (int64_t)UINT32_MAX - 1
                            : (int64_t)UINT32_MAX))) {
    goto error_clock;
  }

  // positive ppb, so positive error value means slower generator -> less frequent updates -> underrun
  // negative ppb, so negative error value means faster generator -> more frequent updates -> overrun
  timer_period_ticks = (uint32_t)adjusted_ticks;
  timer_fractional_accumulator = 0;

  timer_dev = sl_device_peripheral_timer_get_base_addr(TIMER_DEV);
  sl_hal_timer_disable(timer_dev);
  sl_hal_timer_init(timer_dev, &timer);
  sl_hal_timer_enable(timer_dev);
  sl_hal_timer_set_counter(timer_dev, 0);
  ltest_set_next_timer_period();

  sl_interrupt_manager_disable_irq(TIMER0_IRQn);
  sl_hal_timer_disable_interrupts(timer_dev, _TIMER_IEN_MASK);
  sl_hal_timer_clear_interrupts(timer_dev, _TIMER_IF_MASK);
  sl_interrupt_manager_clear_irq_pending(TIMER0_IRQn);
  sl_hal_timer_enable_interrupts(timer_dev, TIMER_IEN_OF);
  sl_interrupt_manager_enable_irq(TIMER0_IRQn);

  sl_hal_timer_start(timer_dev);

  ltest_started = true;

  return;

  error_clock:
  sl_device_peripheral_disable_bus_clock(TIMER_DEV);
  i2s_set_playback_monitoring(false);

  free_empty_buffers:
  while ((buf = lqueue_pop(&empty_buffers, false))) {
    audiobuf_release(buf);
  }

  error_asrc:
  asrc_enabled = false;
  (void)asrc_deinit(&asrc_state);

  common_stop = true;
}

void ltest_stop(void)
{
  if (!ltest_started) {
    return;
  }

  ltest_stopping = true;

  // stop the timer and clear the flag, so that no new frames are transmitted
  sl_hal_timer_stop(timer_dev);

  sl_interrupt_manager_disable_irq(TIMER0_IRQn);
  sl_hal_timer_disable_interrupts(timer_dev, _TIMER_IEN_MASK);
  sl_hal_timer_clear_interrupts(timer_dev, _TIMER_IF_MASK);
  sl_interrupt_manager_clear_irq_pending(TIMER0_IRQn);

  sl_hal_timer_disable(timer_dev);
  sl_device_peripheral_disable_bus_clock(TIMER_DEV);
  timer_dev = NULL;

  i2s_playback_stop();
  i2s_set_playback_monitoring(false);

  int16_t *buf;

  while ((buf = lqueue_pop(&empty_buffers, false))) {
    audiobuf_release(buf);
  }

  asrc_enabled = false;
  (void)asrc_deinit(&asrc_state);

  ltest_started = false;
}

#if defined(SL_CATALOG_CLI_PRESENT) && BOARD_MODE_CLI

static bool ltest_cli_inited = false;

static void ltest_print_level(uint32_t *last_sample)
{
  uint32_t sample = __atomic_load(&level_sample, memory_order_acquire);

  if (sample == *last_sample) {
    return;
  }

  *last_sample = sample;

  uint16_t playback_samples = (uint16_t)sample;
  if (playback_samples == LEVEL_SAMPLE_INVALID) {
    printf("!!!\n");
  } else {
    printf("%u\n", (unsigned int)playback_samples);
  }
}

static void ltest_mainloop(int ppb, bool compensate)
{
  uint32_t last_sample = 0;

  common_stop = false;

  common_pause_console();

  ltest_start(ppb, compensate);

  while (common_console_inactive()) {
    ltest_print_level(&last_sample);
  }

  ltest_stop();
  ltest_print_level(&last_sample);

  common_resume_console();

  common_stop = true;
}

static void cmd_ltest(sl_cli_command_arg_t *arguments)
{
  (void)arguments;

  printf("Doing open-loop ASRC playback level test...\n");
  ltest_mainloop(-200000, true);
  printf("Stopped.\n");
}

static const sl_cli_command_info_t sli_cmd_ltest =
  SL_CLI_COMMAND(cmd_ltest,
                 "Execute the playback level test",
                 "",
                 { SL_CLI_ARG_END, });

static const sl_cli_command_entry_t cmdtable[] = {
  { "ltest", &sli_cmd_ltest, false, },
  { NULL, NULL, false, },
};

static sl_cli_command_group_t cmdgroup = {
  { NULL },
  false,
  cmdtable,
};

void ltest_cli_init(void)
{
  if (ltest_cli_inited) {
    return;
  }

  sl_cli_command_add_command_group(sl_cli_inst_handle, &cmdgroup);

  ltest_cli_inited = true;
}

void ltest_cli_deinit(void)
{
  if (!ltest_cli_inited) {
    return;
  }

  sl_cli_command_remove_command_group(sl_cli_inst_handle, &cmdgroup);

  ltest_cli_inited = false;
}

#endif
