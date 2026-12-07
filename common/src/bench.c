/***************************************************************************//**
 * @file bench.c
 * @brief Codec benchmarking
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

#include "bench.h"

#include "common_tools.h"
#include "opuscodec.h"
#include "opuscustomcodec.h"

#if defined(SL_CATALOG_CLI_PRESENT) && BOARD_MODE_CLI
#include <sl_cli_handles.h>
#include <sl_cli_config.h>
#endif

#include <sl_hal_timer.h>

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <inttypes.h>
#include <limits.h>

#include "embedded_resources.h"

#include "opus_config.h"

// Opus Custom is CELT-only
// SILK is much more CPU-intensive, but *might* have better speech quality (CELT aims for music)

// Valid choices are: OPUS_APPLICATION_VOIP, OPUS_APPLICATION_AUDIO, OPUS_APPLICATION_RESTRICTED_LOWDELAY, OPUS_APPLICATION_RESTRICTED_SILK, OPUS_APPLICATION_RESTRICTED_CELT
#define CFG_OPUS_APPLICATION_TYPE           OPUS_APPLICATION_RESTRICTED_CELT

// Valid choices are: OPUS_AUTO, OPUS_SIGNAL_VOICE, OPUS_SIGNAL_MUSIC
#define CFG_OPUS_SIGNAL_TYPE                OPUS_SIGNAL_VOICE

// Valid choices are: MODE_HYBRID, MODE_SILK_ONLY, MODE_CELT_ONLY
#define CFG_OPUS_FORCED_MODE                MODE_CELT_ONLY

#define SOURCE_SIZE_BYTES                   61440U

#define BUFFER_SIZE_MSECS                   20

#define BUFFER_TESTS                        1536

#define BENCH_TEST_ENABLE_CODEC_OPUS        0U
#define BENCH_TEST_ENABLE_CODEC_OPUS_CUSTOM 1U
#define BENCH_TEST_ENABLE_MONO              1U
#define BENCH_TEST_ENABLE_STEREO            1U
#define BENCH_TEST_ENABLE_8kHz              0U
#define BENCH_TEST_ENABLE_12kHz             0U
#define BENCH_TEST_ENABLE_16kHz             1U
#define BENCH_TEST_ENABLE_24kHz             0U
#define BENCH_TEST_ENABLE_48kHz             1U
#define BENCH_TEST_OPUS_MAX_COMPLEXITY      0
#define BENCH_TEST_ENABLE_16kbps            1U
#define BENCH_TEST_ENABLE_24kbps            0U

#define BENCH_TIMER                         SL_PERIPHERAL_TIMER0
#define BENCH_TIMER_IRQn                    TIMER0_IRQn

static uint32_t runstats[BUFFER_TESTS];
static unsigned int runstats_count = 0;
static uint64_t runstats_sum = 0;
static uint32_t runstats_min = UINT_MAX;
static uint32_t runstats_max = 0;

static uint32_t bench_timer_root_freq;
static TIMER_TypeDef *bench_timer_dev = NULL;

static void timer_init(void)
{
  sl_hal_timer_init_t bench_timer_init = SL_HAL_TIMER_INIT_DEFAULT;

  bench_timer_init.output_disable_sync = true;

  sl_device_peripheral_enable_bus_clock(BENCH_TIMER);
  sl_device_peripheral_get_clock_frequency(BENCH_TIMER, &bench_timer_root_freq);
  bench_timer_root_freq /= 1000;

  bench_timer_dev = sl_device_peripheral_timer_get_base_addr(BENCH_TIMER);
  sl_hal_timer_disable(bench_timer_dev);
  sl_hal_timer_init(bench_timer_dev, &bench_timer_init);
  sl_hal_timer_enable(bench_timer_dev);
  sl_hal_timer_set_counter(bench_timer_dev, 0);
  sl_hal_timer_set_top(bench_timer_dev, UINT_MAX);

  sl_interrupt_manager_disable_irq(BENCH_TIMER_IRQn);
  sl_hal_timer_disable_interrupts(bench_timer_dev, _TIMER_IEN_MASK);
  sl_hal_timer_clear_interrupts(bench_timer_dev, _TIMER_IF_MASK);
  sl_interrupt_manager_clear_irq_pending(BENCH_TIMER_IRQn);

  sl_hal_timer_start(bench_timer_dev);
}

static uint32_t timer_get_counter(void)
{
  return sl_hal_timer_get_counter(bench_timer_dev);
}

static uint64_t timer_ticks_to_ns(uint32_t ticks)
{
  // The timer frequency is prescaled by 1000.
  return ((ticks * 1000000ULL) + (bench_timer_root_freq / 2U)) / bench_timer_root_freq;
}

static void runstats_clear(void)
{
  runstats_count = 0;
  runstats_sum = 0;
  runstats_min = UINT_MAX;
  runstats_max = 0;
}

static void runstats_register(uint32_t val)
{
  runstats[runstats_count++] = val;
  runstats_sum += val;
  if (val > runstats_max) {
    runstats_max = val;
  }

  if (val < runstats_min) {
    runstats_min = val;
  }
}

static int compare_uint32_t(const void *p1, const void *p2)
{
  uint32_t _p1 = *(const uint32_t *)p1;
  uint32_t _p2 = *(const uint32_t *)p2;

  if (_p1 < _p2) {
    return -1;
  }

  if (_p1 > _p2) {
    return 1;
  }

  return 0;
}

static void runstats_read(uint32_t *min, uint32_t *median, uint32_t *avg, uint32_t *max, uint32_t *aad, uint32_t *mad)
{
  unsigned int _avg;

  if (runstats_count == 0) {
    *min = 0;
    *median = 0;
    *avg = 0;
    *max = 0;
    *aad = 0;
    *mad = 0;
    return;
  }

  *min = runstats_min;
  *max = runstats_max;
  *avg = _avg = (uint32_t)(runstats_sum / runstats_count);
  runstats_sum = 0U;

  qsort(runstats, runstats_count, sizeof(uint32_t), compare_uint32_t);
  *median = runstats[runstats_count / 2];

  for (unsigned int i = 0; i < runstats_count; i++) {
    runstats[i] = (uint32_t)abs((int)(runstats[i] - _avg));
    runstats_sum += runstats[i];
  }

  *aad = (uint32_t)(runstats_sum / runstats_count);

  qsort(runstats, runstats_count, sizeof(uint32_t), compare_uint32_t);
  *mad = runstats[runstats_count / 2];
}

// A large enough buffer to hold raw samples for memory->memory encoding tests.
// The samples above all are 61440 bytes long.
static int16_t large_buffer[64 * 1024 / sizeof(int16_t)];

// A smaller buffer to hold 20 msecs of decoded stereo audio.
// At 48 kHz, 20 msecs is 960 samples, so the buffer shall be at least 3840 bytes long.
static int16_t small_buffer[4 * 1024 / sizeof(int16_t)];

#if BENCH_TEST_ENABLE_CODEC_OPUS
static opuscodec_config_t __opus_config;
#endif

#if BENCH_TEST_ENABLE_CODEC_OPUS_CUSTOM
static opuscustomcodec_config_t __opuscustom_config;
#endif

typedef struct data_entry {
  const int16_t *start;
  int sample_rate;
  int channels;
  int length;
} data_entry_t;

#define DATA_ENTRY_COUNT (sizeof(data_entries) / sizeof(data_entries[0]))

static const data_entry_t data_entries[] = {
#if BENCH_TEST_ENABLE_MONO
#if BENCH_TEST_ENABLE_8kHz
  { .start = (const int16_t *)(const void *)RESOURCE_PTR(mono_8000), .sample_rate = 8000, .channels = 1, .length = SOURCE_SIZE_BYTES, },   // 160   // 192   // 12
#endif
#if BENCH_TEST_ENABLE_12kHz
  { .start = (const int16_t *)(const void *)RESOURCE_PTR(mono_12000), .sample_rate = 12000, .channels = 1, .length = SOURCE_SIZE_BYTES, },   // 240   // 128   // 8
#endif
#if BENCH_TEST_ENABLE_16kHz
  { .start = (const int16_t *)(const void *)RESOURCE_PTR(mono_16000), .sample_rate = 16000, .channels = 1, .length = SOURCE_SIZE_BYTES, },   // 320   // 96    // 6
#endif
#if BENCH_TEST_ENABLE_24kHz
  { .start = (const int16_t *)(const void *)RESOURCE_PTR(mono_24000), .sample_rate = 24000, .channels = 1, .length = SOURCE_SIZE_BYTES, },   // 480   // 64    // 4
#endif
#if BENCH_TEST_ENABLE_48kHz
  { .start = (const int16_t *)(const void *)RESOURCE_PTR(mono_48000), .sample_rate = 48000, .channels = 1, .length = SOURCE_SIZE_BYTES, },   // 960   // 32    // 2
#endif
#endif

#if BENCH_TEST_ENABLE_STEREO
#if BENCH_TEST_ENABLE_8kHz
  { .start = (const int16_t *)(const void *)RESOURCE_PTR(stereo_8000), .sample_rate = 8000, .channels = 2, .length = SOURCE_SIZE_BYTES, }, // 320   // 96    // 6
#endif
#if BENCH_TEST_ENABLE_12kHz
  { .start = (const int16_t *)(const void *)RESOURCE_PTR(stereo_12000), .sample_rate = 12000, .channels = 2, .length = SOURCE_SIZE_BYTES, }, // 480   // 64    // 4
#endif
#if BENCH_TEST_ENABLE_16kHz
  { .start = (const int16_t *)(const void *)RESOURCE_PTR(stereo_16000), .sample_rate = 16000, .channels = 2, .length = SOURCE_SIZE_BYTES, }, // 640   // 48    // 3
#endif
#if BENCH_TEST_ENABLE_24kHz
  { .start = (const int16_t *)(const void *)RESOURCE_PTR(stereo_24000), .sample_rate = 24000, .channels = 2, .length = SOURCE_SIZE_BYTES, }, // 960   // 32    // 2
#endif
#if BENCH_TEST_ENABLE_48kHz
  { .start = (const int16_t *)(const void *)RESOURCE_PTR(stereo_48000), .sample_rate = 48000, .channels = 2, .length = SOURCE_SIZE_BYTES, }, // 1920  // 16    // 1
#endif
#endif
};

typedef struct codec_entry {
  const char *name;
  bool (*init)(const void *config);
  void (*deinit)(void);
  int (*encode)(const int16_t *pcm, int frame_size, unsigned char *data, int max_len);
  int (*decode)(const unsigned char *data, int len, int16_t *pcm, int frame_size, int16_t *next_pcm, bool prev_lost, bool lost);
  void (*prepare)(void *config, int sample_rate, int channels, bool force_mono, int data_rate, int complexity, bool enable_fec);
  bool (*reset_encoder)(void);
  bool (*reset_decoder)(void);
  bool supports_downmix;
  bool supports_fec;
  bool supports_complexity;
  void *config;
} codec_entry_t;

#define CODEC_ENTRY_COUNT (sizeof(codec_entries) / sizeof(codec_entries[0]))

typedef enum codec_type {
#if BENCH_TEST_ENABLE_CODEC_OPUS
  CODEC_OPUS,
#endif

#if BENCH_TEST_ENABLE_CODEC_OPUS_CUSTOM
  CODEC_OPUS_CUSTOM,
#endif
} codec_type_t;

#if BENCH_TEST_ENABLE_CODEC_OPUS

static bool opus_init(const void *config)
{
  return opuscodec_init(config);
}

static void opus_prepare(void *config, int sample_rate, int channels, bool force_mono, int data_rate, int complexity, bool enable_fec)
{
#if !OPUSCODEC_FEC_DYNAMIC
  (void)enable_fec;
#endif
  opuscodec_config_t *opus_config = (opuscodec_config_t *)config;

  opus_config->sample_rate = sample_rate;
  opus_config->channels = channels;
  opus_config->force_mono = force_mono;
  opus_config->application_type = CFG_OPUS_APPLICATION_TYPE;
  opus_config->data_rate = data_rate;
  opus_config->signal_type = CFG_OPUS_SIGNAL_TYPE;
  opus_config->forced_mode = CFG_OPUS_FORCED_MODE;
  opus_config->skip_silence = 0;
  opus_config->decoder_gain = 0;
  opus_config->vbr_mode = 0;
  opus_config->vbr_constrained = 0;
#if OPUSCODEC_FEC_DYNAMIC
  opus_config->enable_fec = enable_fec;
#endif
  opus_config->packet_loss_perc = 10;
  opus_config->complexity = complexity;
}

#endif

#if BENCH_TEST_ENABLE_CODEC_OPUS_CUSTOM

static bool opuscustom_init(const void *config)
{
  return opuscustomcodec_init(config);
}

static void opuscustom_prepare(void *config, int sample_rate, int channels, bool force_mono, int data_rate, int complexity, bool enable_fec)
{
  (void)force_mono;
  (void)enable_fec;
  opuscustomcodec_config_t *opuscustom_config = (opuscustomcodec_config_t *)config;

  opuscustom_config->sample_rate = sample_rate;
  opuscustom_config->channels = channels;
  opuscustom_config->frame_time = BUFFER_SIZE_MSECS;
  opuscustom_config->data_rate = data_rate;
  opuscustom_config->noise_bits = 0;
  opuscustom_config->vbr_mode = 0;
  opuscustom_config->vbr_constrained = 0;
  opuscustom_config->complexity = complexity;
}

#endif

static const codec_entry_t codec_entries[] = {
#if BENCH_TEST_ENABLE_CODEC_OPUS
  [CODEC_OPUS] = {
    .name = "Opus",
    .init = opus_init,
    .deinit = opuscodec_destroy,
    .encode = opuscodec_encode,
    .decode = opuscodec_decode,
    .prepare = opus_prepare,
    .reset_encoder = opuscodec_reset_encoder,
    .reset_decoder = opuscodec_reset_decoder,
    .supports_downmix = true,
#if OPUSCODEC_FEC_DYNAMIC
    .supports_fec = true,
#else
    .supports_fec = false,
#endif
    .supports_complexity = true,
    .config = &__opus_config,
  },
#endif

#if BENCH_TEST_ENABLE_CODEC_OPUS_CUSTOM
  [CODEC_OPUS_CUSTOM] = {
    .name = "OpusCustom",
    .init = opuscustom_init,
    .deinit = opuscustomcodec_destroy,
    .encode = opuscustomcodec_encode,
    .decode = opuscustomcodec_decode,
    .prepare = opuscustom_prepare,
    .reset_encoder = opuscustomcodec_reset_encoder,
    .reset_decoder = opuscustomcodec_reset_decoder,
    .supports_downmix = false,
    .supports_fec = false,
    .supports_complexity = true,
    .config = &__opuscustom_config,
  },
#endif
};

typedef struct codec_profile {
  const codec_entry_t *codec;
  int data_rate;
  int complexity_bottom;
  int complexity_top;
} codec_profile_t;

#define CODEC_PROFILE_COUNT (sizeof(codec_profiles) / sizeof(codec_profiles[0]))

static const codec_profile_t codec_profiles[] = {
#if BENCH_TEST_ENABLE_CODEC_OPUS
#if BENCH_TEST_ENABLE_16kbps
  {
    .codec = &codec_entries[CODEC_OPUS],
    .data_rate = 16000,
    .complexity_bottom = 0,
    .complexity_top = 2,
  },
#endif

#if BENCH_TEST_ENABLE_24kbps
  {
    .codec = &codec_entries[CODEC_OPUS],
    .data_rate = 24000,
    .complexity_bottom = 0,
    .complexity_top = 2,
  },
#endif
#endif

#if BENCH_TEST_ENABLE_CODEC_OPUS_CUSTOM
#if BENCH_TEST_ENABLE_16kbps
  {
    .codec = &codec_entries[CODEC_OPUS_CUSTOM],
    .data_rate = 16000,
    .complexity_bottom = 0,
    .complexity_top = 2,
  },
#endif

#if BENCH_TEST_ENABLE_24kbps
  {
    .codec = &codec_entries[CODEC_OPUS_CUSTOM],
    .data_rate = 24000,
    .complexity_bottom = 0,
    .complexity_top = 2,
  },
#endif
#endif
};

static const char *channel_format_to_string(int channels, bool downmix)
{
  if (channels == 1) {
    return "mono";
  }

  return downmix ? "downmixed stereo" : "stereo";
}

static void run_codec_profile(const codec_profile_t *profile, const data_entry_t *data)
{
  const codec_entry_t *codec = profile->codec;
  void *config = codec->config;
  int fec_top;
  int complexity_top;
  int downmix_top;

  fec_top = codec->supports_fec;

  complexity_top = codec->supports_complexity ? profile->complexity_top : 0;
  if (complexity_top > BENCH_TEST_OPUS_MAX_COMPLEXITY) {
    complexity_top = BENCH_TEST_OPUS_MAX_COMPLEXITY;
  }

  downmix_top = (data->channels == 2) && codec->supports_downmix;

  for (int fec = 0; fec <= fec_top; fec++) {
    for (int complexity = profile->complexity_bottom; complexity <= complexity_top; complexity++) {
      for (int downmix = 0; downmix <= downmix_top; downmix++) {
        bool success;
        int samples_per_channel;
        int repeats;
        int buffers;
        const int16_t *src;

        if (codec->supports_complexity) {
          printf("\nTesting %d kbps %s encoding%s at %d Hz %s with complexity %d\n",
                 profile->data_rate / 1000,
                 codec->name,
                 fec ? " with FEC" : "",
                 data->sample_rate,
                 channel_format_to_string(data->channels, downmix),
                 complexity);
        } else {
          printf("\nTesting %d kbps %s encoding%s at %d Hz %s\n",
                 profile->data_rate / 1000,
                 codec->name,
                 fec ? " with FEC" : "",
                 data->sample_rate,
                 channel_format_to_string(data->channels, downmix));
        }

        memcpy(large_buffer, data->start, (size_t)data->length);
        samples_per_channel = data->sample_rate * BUFFER_SIZE_MSECS / 1000;
        buffers = data->length / (samples_per_channel * data->channels * (int)sizeof(uint16_t));
        repeats = BUFFER_TESTS / buffers;

        codec->prepare(config, data->sample_rate, data->channels, downmix, profile->data_rate, complexity, fec);

        success = codec->init(config);
        if (!success) {
          printf("Failed to initialize codec %s\n", codec->name);

          continue;
        }

        runstats_clear();

        for (int repeat = 0; repeat < repeats; repeat++) {
          src = large_buffer;

          for (int buffer = 0; buffer < buffers; buffer++) {
            int result;
            uint32_t tstart, tend;

            tstart = timer_get_counter();
            result = codec->encode(src, samples_per_channel, (uint8_t *)small_buffer, sizeof(small_buffer));
            tend = timer_get_counter();
            runstats_register(tend - tstart);

            if (result < 0) {
              printf("Failed to encode buffer %d: %s\n", buffer, opus_strerror(result));

              goto bailout;
            }

            // printf("Encoded buffer %d/%d: %d bytes\n", repeat, buffer, result);

            src += samples_per_channel * data->channels;
          }
        }

        uint32_t min, median, avg, max, aad, mad;
        runstats_read(&min, &median, &avg, &max, &aad, &mad);
        printf("Encoding: minimum %" PRIu64 " ns, median %" PRIu64 " ns, average %" PRIu64 " ns, maximum %" PRIu64 " ns, arithmetic average absolute deviation %" PRIu64 " ns, median absolute deviation %" PRIu64 " ns\n",
               timer_ticks_to_ns(min),
               timer_ticks_to_ns(median),
               timer_ticks_to_ns(avg),
               timer_ticks_to_ns(max),
               timer_ticks_to_ns(aad),
               timer_ticks_to_ns(mad));

        bailout:
        codec->deinit();
      }
    }
  }
}

void run_codec_profiles(void)
{
  timer_init();

  printf("%s compiled with:"
#if FIXED_POINT
#if ENABLE_RES24
         " 24-bit"
#else
         " 16-bit"
#endif
#if DISABLE_FLOAT_API
         " fixed point-only"
#else
         " fixed-point"
#endif
#else
         " floating-point"
#endif
         " API.\n",
         opus_get_version_string());

  printf("Running audio codec benchmarks...\n");

  for (size_t i = 0; i < CODEC_PROFILE_COUNT; i++) {
    const codec_profile_t *profile = &codec_profiles[i];

    for (size_t j = 0; j < DATA_ENTRY_COUNT; j++) {
      const data_entry_t *data = &data_entries[j];

      run_codec_profile(profile, data);
    }
  }

  printf("Done.\n");
}

#if defined(SL_CATALOG_CLI_PRESENT) && BOARD_MODE_CLI

static bool bench_cli_inited = false;

static void cmd_bench(sl_cli_command_arg_t *arguments)
{
  (void)arguments;

  run_codec_profiles();
}

static const sl_cli_command_info_t sli_cmd_bench =
  SL_CLI_COMMAND(cmd_bench,
                 "Run audio codec benchmarks",
                 "",
                 { SL_CLI_ARG_END, });

static const sl_cli_command_entry_t cmdtable[] = {
  { "bench", &sli_cmd_bench, false, },
  { NULL, NULL, false, },
};

// NOLINTNEXTLINE(cppcoreguidelines-avoid-non-const-global-variables)
static sl_cli_command_group_t cmdgroup = {
  { NULL },
  false,
  cmdtable,
};

void bench_cli_init(void)
{
  if (bench_cli_inited) {
    return;
  }

  sl_cli_command_add_command_group(sl_cli_inst_handle, &cmdgroup);

  bench_cli_inited = true;
}

void bench_cli_deinit(void)
{
  if (!bench_cli_inited) {
    return;
  }

  sl_cli_command_remove_command_group(sl_cli_inst_handle, &cmdgroup);

  bench_cli_inited = false;
}

#endif
