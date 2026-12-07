/***************************************************************************//**
 * @file disp_cli.c
 * @brief Display CLI implementation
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

#include "disp_cli.h"

#if defined(SL_CATALOG_CLI_PRESENT) && BOARD_MODE_CLI

#if BOARD_HAVE_DLCT13CDS1

#include "system.h"
#include "common_tools.h"
#include "disp.h"

#include <sl_cli_handles.h>
#include <sl_cli_config.h>
#include <sl_cli.h>

#include <sl_sleeptimer.h>

#include <string.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <strings.h>

#define DISP_PIXEL_COUNT                     (DISP_WIDTH * DISP_HEIGHT)
#define DISP_FRAME_BUFFER_BYTES              (DISP_PIXEL_COUNT * sizeof(uint16_t))

#if DISP_REQUIRES_BYTE_SWAP
#define DISP_PIXEL(n)                        (uint16_t)__REV16(n)
#else
#define DISP_PIXEL(n)                        n
#endif

#define DISP_RGB565_BLACK                    0x0000U
#define DISP_RGB565_WHITE                    0xFFFFU
#define DISP_RGB565_RED                      0xF800U
#define DISP_RGB565_GREEN                    0x07E0U
#define DISP_RGB565_BLUE                     0x001FU
#define DISP_RGB565(r, g, b)                 ((((r) & DISP_RED_RGB565_MASK) << DISP_RED_RGB565_SHIFT) | (((g) & DISP_GREEN_RGB565_MASK) << DISP_GREEN_RGB565_SHIFT) | (((b) & DISP_BLUE_RGB565_MASK) << DISP_BLUE_RGB565_SHIFT))
#define DISP_RGB565_FROM_RGB888(r, g, b)     DISP_RGB565(((uint8_t)(r)) >> DISP_RED_RGB888_TO_RGB565_SHIFT, ((uint8_t)(g)) >> DISP_GREEN_RGB888_TO_RGB565_SHIFT, ((uint8_t)(b)) >> DISP_BLUE_RGB888_TO_RGB565_SHIFT)

#define DISP_RED_RGB888_TO_RGB565_SHIFT      3U
#define DISP_GREEN_RGB888_TO_RGB565_SHIFT    2U
#define DISP_BLUE_RGB888_TO_RGB565_SHIFT     3U
#define DISP_RED_RGB565_SHIFT                11U
#define DISP_GREEN_RGB565_SHIFT              5U
#define DISP_BLUE_RGB565_SHIFT               0U
#define DISP_RED_RGB565_MASK                 0x1FU
#define DISP_GREEN_RGB565_MASK               0x3FU
#define DISP_BLUE_RGB565_MASK                0x1FU

#define DISP_ORIENTATION_QUADRANT_SIZE       120U
#define DISP_ORIENTATION_PATCH_COUNT         12U
#define DISP_ORIENTATION_PATCH_SIZE          10U

#define DISP_CROSSHAIR_WIDTH                 2U
#define DISP_CIRCLE_RADIUS_STEP              10U
#define DISP_CIRCLE_MAX_RADIUS               120U
#define DISP_GRID_STEP                       10U

#define DISP_SUBPIXEL_MARGIN_X               20U
#define DISP_SUBPIXEL_MARGIN_Y               20U
#define DISP_SUBPIXEL_BAND_HEIGHT            60U
#define DISP_SUBPIXEL_BAND_GAP               10U
#define DISP_SUBPIXEL_COLOR_ORDER_SIZE       3U
#define DISP_SUBPIXEL_SEPARATED_ORDER_SIZE   6U

#define DISP_PLASMA_WAVE_LUT_SIZE            256U
#define DISP_PLASMA_QUARTER_WAVE_SIZE        64U
#define DISP_PLASMA_QUARTER_SHIFT            6U
#define DISP_PLASMA_WAVE_MAX                 255U
#define DISP_PLASMA_RED_PHASE_OFFSET         0U
#define DISP_PLASMA_GREEN_PHASE_OFFSET       85U
#define DISP_PLASMA_BLUE_PHASE_OFFSET        170U

#define DISP_PLASMA_FRAME_PHASE0_STEP        3U
#define DISP_PLASMA_FRAME_PHASE1_STEP        5U
#define DISP_PLASMA_ROW_PHASE0_STEP          2U
#define DISP_PLASMA_ROW_PHASE1_STEP          7U
#define DISP_PLASMA_ROW_X_OFFSET_STEP        2U
#define DISP_PLASMA_ROW_SCRAMBLE_STEP        9U
#define DISP_PLASMA_INNER_PHASE0_STEP        3U
#define DISP_PLASMA_INNER_PHASE1_STEP        5U
#define DISP_PLASMA_INNER_DIAG_STEP          2U
#define DISP_PLASMA_OUTER_PHASE0_STEP        4U
#define DISP_PLASMA_OUTER_PHASE1_STEP        3U
#define DISP_FIRE_PALETTE_SIZE               256U
#define DISP_FIRE_SECTOR_COUNT               64U
#define DISP_FIRE_SECTORS_PER_OCTANT         (DISP_FIRE_SECTOR_COUNT / 8U)
#define DISP_FIRE_CORE_RADIUS                18U
#define DISP_FIRE_MIN_REACH                  20U
#define DISP_FIRE_REACH_SPAN                 92U
#define DISP_FIRE_OUTWARD_SPEED              5U
#define DISP_FIRE_TRAIL_RADIUS_STEP          11U
#define DISP_FIRE_SPARK_RADIUS_STEP          7U

#define DISP_COLOR_PATCH_COUNT               125U

#define DISP_COLOR_PATH_HEX_GRID             1U

#if DISP_COLOR_PATH_HEX_GRID
#define DISP_COLOR_HEX_PATCH_SIZE            19
#define DISP_COLOR_HEX_PATCH_ROW_COUNT       13
#define DISP_COLOR_HEX_PATCH_TIP_ROWS        ((DISP_COLOR_HEX_PATCH_SIZE + 3) / 4)
#define DISP_COLOR_HEX_PATCH_ROW_STEP        (DISP_COLOR_HEX_PATCH_SIZE - DISP_COLOR_HEX_PATCH_TIP_ROWS)
#define DISP_COLOR_HEX_PATCH_STAGGER         ((DISP_COLOR_HEX_PATCH_SIZE + 1) / 2)
#define DISP_COLOR_HEX_PATCH_PHASE_OFFSET    (DISP_COLOR_HEX_PATCH_STAGGER / 2)
#else
#define DISP_COLOR_SQUARE_PATCH_SIZE         17
#define DISP_COLOR_SQUARE_PATCH_ROW_COUNT    11
#endif

#define DISP_TEST_TIMEOUT_MSECS              10000U
#define DISP_TEST_INDEX_BASE                 10

typedef void (*disp_helper_t)(unsigned int arg);

typedef struct disp_helper_entry {
  const char * const name;
  disp_helper_t helper;
  unsigned int arg;
} disp_helper_entry_t;

static void *disp_buffer_handle = NULL;
static uint16_t *disp_pixels = NULL;
static atomic_bool disp_update_ready = ATOMIC_VAR_INIT(true);
static bool disp_initialized = false;

static uint32_t disp_plasma_frame_counter = 0U;
static uint8_t disp_plasma_wave_lut[DISP_PLASMA_WAVE_LUT_SIZE];
static uint16_t disp_plasma_palette[DISP_PLASMA_WAVE_LUT_SIZE];
static uint32_t disp_fire_frame_counter = 0U;
static uint8_t disp_fire_sector_heat[DISP_FIRE_SECTOR_COUNT];
static uint16_t disp_fire_palette[DISP_FIRE_PALETTE_SIZE];

static uint32_t disp_test_timeout;
static unsigned int disp_test_index;
static bool disp_test_armed;
static uint32_t disp_test_timeout_ticks;

static unsigned int disp_stress_index;

static const uint8_t disp_plasma_quarter_wave[DISP_PLASMA_QUARTER_WAVE_SIZE] = {
  128U, 131U, 134U, 137U, 140U, 143U, 146U, 149U,
  152U, 155U, 158U, 162U, 165U, 167U, 170U, 173U,
  176U, 179U, 182U, 185U, 188U, 190U, 193U, 196U,
  198U, 201U, 203U, 206U, 208U, 211U, 213U, 215U,
  218U, 220U, 222U, 224U, 226U, 228U, 230U, 232U,
  234U, 235U, 237U, 238U, 240U, 241U, 243U, 244U,
  245U, 246U, 248U, 249U, 250U, 250U, 251U, 252U,
  253U, 253U, 254U, 254U, 254U, 255U, 255U, 255U,
};

#if DISP_COLOR_PATH_HEX_GRID
// Centered 13-row staggered hex grid distribution summing to 125 patches.
static const uint8_t disp_color_hex_patch_row_counts[DISP_COLOR_HEX_PATCH_ROW_COUNT]    = { 7, 8, 9, 11, 11, 11, 11, 11, 11, 11, 9, 8, 7 };
static const int8_t disp_color_hex_patch_row_y_indices[DISP_COLOR_HEX_PATCH_ROW_COUNT] = { -6, -5, -4, -3, -2, -1, 0, 1, 2, 3, 4, 5, 6 };
#else
// Symmetrical 11-row square grid distribution summing to 125 patches.
static const uint8_t disp_color_square_patch_row_counts[DISP_COLOR_SQUARE_PATCH_ROW_COUNT]    = { 8, 10, 12, 13, 13, 13, 13, 13, 12, 10, 8 };
static const int8_t disp_color_square_patch_row_y_indices[DISP_COLOR_SQUARE_PATCH_ROW_COUNT] = { -5, -4, -3, -2, -1, 0, 1, 2, 3, 4, 5 };
#endif

static uint8_t disp_plasma_wave(uint8_t phase)
{
  uint8_t quadrant = (uint8_t)(phase >> DISP_PLASMA_QUARTER_SHIFT);
  uint8_t index = phase & (DISP_PLASMA_QUARTER_WAVE_SIZE - 1U);

  switch (quadrant) {
    case 0U:
      return disp_plasma_quarter_wave[index];
    case 1U:
      return disp_plasma_quarter_wave[(DISP_PLASMA_QUARTER_WAVE_SIZE - 1U) - index];
    case 2U:
      return (uint8_t)(DISP_PLASMA_WAVE_MAX - disp_plasma_quarter_wave[index]);
    default:
      return (uint8_t)(DISP_PLASMA_WAVE_MAX - disp_plasma_quarter_wave[(DISP_PLASMA_QUARTER_WAVE_SIZE - 1U) - index]);
  }
}

static void disp_plasma_init_tables(void)
{
  for (unsigned int i = 0U; i < DISP_PLASMA_WAVE_LUT_SIZE; i++) {
    disp_plasma_wave_lut[i] = disp_plasma_wave((uint8_t)i);
  }

  for (unsigned int i = 0U; i < DISP_PLASMA_WAVE_LUT_SIZE; i++) {
    uint8_t red = disp_plasma_wave_lut[(uint8_t)(i + DISP_PLASMA_RED_PHASE_OFFSET)];
    uint8_t green = disp_plasma_wave_lut[(uint8_t)(i + DISP_PLASMA_GREEN_PHASE_OFFSET)];
    uint8_t blue = disp_plasma_wave_lut[(uint8_t)(i + DISP_PLASMA_BLUE_PHASE_OFFSET)];

    disp_plasma_palette[i] = (uint16_t)DISP_RGB565_FROM_RGB888(red, green, blue);
  }
}

static uint32_t disp_fire_hash(uint32_t value)
{
  value ^= value >> 16U;
  value *= 0x7feb352dU;
  value ^= value >> 15U;
  value *= 0x846ca68bU;
  value ^= value >> 16U;

  return value;
}

static uint8_t disp_fire_noise8(uint32_t value)
{
  return (uint8_t)(disp_fire_hash(value) >> 24U);
}

static unsigned int disp_fire_radius(unsigned int abs_dx_twice,
                                     unsigned int abs_dy_twice)
{
  unsigned int major = abs_dx_twice;
  unsigned int minor = abs_dy_twice;

  if (abs_dy_twice > abs_dx_twice) {
    major = abs_dy_twice;
    minor = abs_dx_twice;
  }

  return (major + ((minor * 3U) >> 3U)) >> 1U;
}

static uint8_t disp_fire_sector(int dx_twice, int dy_twice)
{
  unsigned int abs_dx = (unsigned int)(dx_twice < 0 ? -dx_twice : dx_twice);
  unsigned int abs_dy = (unsigned int)(dy_twice < 0 ? -dy_twice : dy_twice);
  unsigned int step;

  if (abs_dx == 0U && abs_dy == 0U) {
    return 0U;
  }

  if (dy_twice >= 0) {
    if (dx_twice >= 0) {
      if (abs_dx >= abs_dy) {
        step = (abs_dy * DISP_FIRE_SECTORS_PER_OCTANT) / (abs_dx + 1U);
        return (uint8_t)step;
      }

      step = (abs_dx * DISP_FIRE_SECTORS_PER_OCTANT) / (abs_dy + 1U);
      return (uint8_t)(DISP_FIRE_SECTORS_PER_OCTANT
                       + ((DISP_FIRE_SECTORS_PER_OCTANT - 1U) - step));
    }

    if (abs_dy > abs_dx) {
      step = (abs_dx * DISP_FIRE_SECTORS_PER_OCTANT) / (abs_dy + 1U);
      return (uint8_t)((2U * DISP_FIRE_SECTORS_PER_OCTANT) + step);
    }

    step = (abs_dy * DISP_FIRE_SECTORS_PER_OCTANT) / (abs_dx + 1U);
    return (uint8_t)((3U * DISP_FIRE_SECTORS_PER_OCTANT)
                     + ((DISP_FIRE_SECTORS_PER_OCTANT - 1U) - step));
  }

  if (dx_twice < 0) {
    if (abs_dx >= abs_dy) {
      step = (abs_dy * DISP_FIRE_SECTORS_PER_OCTANT) / (abs_dx + 1U);
      return (uint8_t)((4U * DISP_FIRE_SECTORS_PER_OCTANT) + step);
    }

    step = (abs_dx * DISP_FIRE_SECTORS_PER_OCTANT) / (abs_dy + 1U);
    return (uint8_t)((5U * DISP_FIRE_SECTORS_PER_OCTANT)
                     + ((DISP_FIRE_SECTORS_PER_OCTANT - 1U) - step));
  }

  if (abs_dy > abs_dx) {
    step = (abs_dx * DISP_FIRE_SECTORS_PER_OCTANT) / (abs_dy + 1U);
    return (uint8_t)((6U * DISP_FIRE_SECTORS_PER_OCTANT) + step);
  }

  step = (abs_dy * DISP_FIRE_SECTORS_PER_OCTANT) / (abs_dx + 1U);
  return (uint8_t)((7U * DISP_FIRE_SECTORS_PER_OCTANT)
                   + ((DISP_FIRE_SECTORS_PER_OCTANT - 1U) - step));
}

static void disp_fire_init_tables(void)
{
  for (unsigned int i = 0U; i < DISP_FIRE_PALETTE_SIZE; i++) {
    uint8_t red;
    uint8_t green;
    uint8_t blue;

    if (i < 64U) {
      red = (uint8_t)(i << 2U);
      green = 0U;
      blue = 0U;
    } else if (i < 128U) {
      red = 255U;
      green = (uint8_t)((i - 64U) * 3U);
      blue = 0U;
    } else if (i < 192U) {
      red = 255U;
      green = (uint8_t)(192U + (i - 128U));
      blue = (uint8_t)((i - 128U) >> 1U);
    } else {
      red = 255U;
      green = 255U;
      blue = (uint8_t)(32U + (((i - 192U) * 223U) / 63U));
    }

    disp_fire_palette[i] = (uint16_t)DISP_RGB565_FROM_RGB888(red, green, blue);
  }

  for (unsigned int i = 0U; i < DISP_FIRE_SECTOR_COUNT; i++) {
    disp_fire_sector_heat[i] = (uint8_t)(112U + (disp_fire_noise8(i * 37U) >> 1U));
  }
}

static void disp_fire_update_sector_heat(void)
{
  uint8_t next_heat[DISP_FIRE_SECTOR_COUNT];

  for (unsigned int i = 0U; i < DISP_FIRE_SECTOR_COUNT; i++) {
    unsigned int left_idx = (i == 0U) ? (DISP_FIRE_SECTOR_COUNT - 1U) : (i - 1U);
    unsigned int right_idx = (i + 1U < DISP_FIRE_SECTOR_COUNT) ? (i + 1U) : 0U;
    unsigned int left = disp_fire_sector_heat[left_idx];
    unsigned int center = disp_fire_sector_heat[i];
    unsigned int right = disp_fire_sector_heat[right_idx];
    unsigned int target = 96U
                          + (disp_fire_noise8((disp_fire_frame_counter * 13U) + (i * 37U)) >> 1U);
    unsigned int burst = disp_fire_noise8((disp_fire_frame_counter * 29U) ^ (i * 131U));
    unsigned int next = (left + center + center + right + target) / 5U;

    if (burst > 248U) {
      next = DISP_PLASMA_WAVE_MAX;
    }

    next_heat[i] = (uint8_t)next;
  }

  memcpy(disp_fire_sector_heat, next_heat, sizeof(next_heat));
}

static void disp_buffer_done(const void *buffer)
{
  (void)buffer;
  __atomic_store(&disp_update_ready, true, memory_order_release);
}

static bool disp_submit_frame(void)
{
  if (!disp_update(disp_buffer_handle)) {
    __atomic_store(&disp_update_ready, true, memory_order_release);
    return false;
  }

  return true;
}

static void disp_fill_color(uint16_t color)
{
  for (unsigned int i = 0U; i < DISP_PIXEL_COUNT; i++) {
    disp_pixels[i] = DISP_PIXEL(color);
  }
}

static inline void disp_fill_row_pattern(uint16_t *row,
                                         uint16_t even_color,
                                         uint16_t odd_color)
{
  unsigned int x = 0U;

  for (; (x + 1U) < DISP_WIDTH; x += 2U) {
    row[x] = DISP_PIXEL(even_color);
    row[x + 1U] = DISP_PIXEL(odd_color);
  }

  if (x < DISP_WIDTH) {
    row[x] = DISP_PIXEL(even_color);
  }
}

static void disp_fill_rect(unsigned int x, unsigned int y,
                           unsigned int width, unsigned int height,
                           uint16_t color)
{
  if (x >= DISP_WIDTH || y >= DISP_HEIGHT || width == 0U || height == 0U) {
    return;
  }

  if (width > (DISP_WIDTH - x)) {
    width = DISP_WIDTH - x;
  }

  if (height > (DISP_HEIGHT - y)) {
    height = DISP_HEIGHT - y;
  }

  for (unsigned int row_index = 0U; row_index < height; row_index++) {
    uint16_t *row = &disp_pixels[(y + row_index) * DISP_WIDTH];

    for (unsigned int column_index = 0U; column_index < width; column_index++) {
      row[x + column_index] = DISP_PIXEL(color);
    }
  }
}

static void disp_set_pixel_if_in_bounds(int x, int y, uint16_t color)
{
  if (x < 0 || y < 0 || (unsigned int)x >= DISP_WIDTH || (unsigned int)y >= DISP_HEIGHT) {
    return;
  }

  disp_pixels[((unsigned int)y * DISP_WIDTH) + (unsigned int)x] = DISP_PIXEL(color);
}

static void disp_draw_checkerboard_quadrant(unsigned int origin_x,
                                            unsigned int origin_y,
                                            uint16_t accent_color,
                                            bool inverse)
{
  for (unsigned int patch_y = 0U; patch_y < DISP_ORIENTATION_PATCH_COUNT; patch_y++) {
    for (unsigned int patch_x = 0U; patch_x < DISP_ORIENTATION_PATCH_COUNT; patch_x++) {
      bool use_accent = (((patch_x + patch_y + (inverse ? 1U : 0U)) & 1U) != 0U);

      if (!use_accent) {
        continue;
      }

      disp_fill_rect(origin_x + (patch_x * DISP_ORIENTATION_PATCH_SIZE),
                     origin_y + (patch_y * DISP_ORIENTATION_PATCH_SIZE),
                     DISP_ORIENTATION_PATCH_SIZE,
                     DISP_ORIENTATION_PATCH_SIZE,
                     accent_color);
    }
  }
}

static void disp_draw_circle_ring(unsigned int radius, uint16_t color)
{
  int center_x_twice = (int)DISP_WIDTH;
  int center_y_twice = (int)DISP_HEIGHT;
  uint32_t inner_radius_twice = (radius * 2U) - 1U;
  uint32_t outer_radius_twice = (radius * 2U) + 1U;
  uint32_t inner_radius_sq = inner_radius_twice * inner_radius_twice;
  uint32_t outer_radius_sq = outer_radius_twice * outer_radius_twice;

  for (unsigned int y = 0U; y < DISP_HEIGHT; y++) {
    int dy_twice = ((int)(y * 2U) + 1) - center_y_twice;
    uint32_t dy_sq = (uint32_t)(dy_twice * dy_twice);

    for (unsigned int x = 0U; x < DISP_WIDTH; x++) {
      int dx_twice = ((int)(x * 2U) + 1) - center_x_twice;
      uint32_t dist_sq = (uint32_t)(dx_twice * dx_twice) + dy_sq;

      if (dist_sq >= inner_radius_sq && dist_sq <= outer_radius_sq) {
        disp_set_pixel_if_in_bounds((int)x, (int)y, color);
      }
    }
  }
}

static void disp_orientation(unsigned int inverse)
{
  if (!__atomic_exchange(&disp_update_ready, false, memory_order_acq_rel)) {
    return;
  }

  disp_fill_color(DISP_RGB565_BLACK);
  disp_draw_checkerboard_quadrant(0U, 0U, DISP_RGB565_WHITE, inverse != 0U);
  disp_draw_checkerboard_quadrant(DISP_ORIENTATION_QUADRANT_SIZE, 0U, DISP_RGB565_GREEN, inverse != 0U);
  disp_draw_checkerboard_quadrant(0U, DISP_ORIENTATION_QUADRANT_SIZE, DISP_RGB565_RED, inverse != 0U);
  disp_draw_checkerboard_quadrant(DISP_ORIENTATION_QUADRANT_SIZE, DISP_ORIENTATION_QUADRANT_SIZE, DISP_RGB565_BLUE, inverse != 0U);

  (void)disp_submit_frame();
}

static void disp_fill(unsigned int color)
{
  if (!__atomic_exchange(&disp_update_ready, false, memory_order_acq_rel)) {
    return;
  }

  disp_fill_color((uint16_t)color);
  (void)disp_submit_frame();
}

static void disp_horizontal(unsigned int odd_rows)
{
  unsigned int selected_row_parity = (odd_rows != 0U) ? 0U : 1U;

  if (!__atomic_exchange(&disp_update_ready, false, memory_order_acq_rel)) {
    return;
  }

  for (unsigned int y = 0U; y < DISP_HEIGHT; y++) {
    uint16_t color = (((y ^ selected_row_parity) & 1U) == 0U)
                     ? DISP_RGB565_WHITE
                     : DISP_RGB565_BLACK;
    uint16_t *row = &disp_pixels[y * DISP_WIDTH];

    disp_fill_row_pattern(row, color, color);
  }

  (void)disp_submit_frame();
}

static void disp_line(unsigned int row)
{
  uint16_t *line = &disp_pixels[row * DISP_WIDTH];

  if (!__atomic_exchange(&disp_update_ready, false, memory_order_acq_rel)) {
    return;
  }

  disp_fill_color(DISP_RGB565_BLACK);

  for (unsigned int x = 0U; x < DISP_WIDTH; x++) {
    line[x] = DISP_PIXEL(DISP_RGB565_WHITE);
  }

  (void)disp_submit_frame();
}

static void disp_vertical(unsigned int odd_columns)
{
  uint16_t even_color = (odd_columns != 0U) ? DISP_RGB565_WHITE : DISP_RGB565_BLACK;
  uint16_t odd_color = even_color ^ DISP_RGB565_WHITE;

  if (!__atomic_exchange(&disp_update_ready, false, memory_order_acq_rel)) {
    return;
  }

  for (unsigned int y = 0U; y < DISP_HEIGHT; y++) {
    uint16_t *row = &disp_pixels[y * DISP_WIDTH];

    disp_fill_row_pattern(row, even_color, odd_color);
  }

  (void)disp_submit_frame();
}

static void disp_raster(unsigned int pattern)
{
  unsigned int selected_row_parity = ((pattern & (1U << 0U)) != 0U) ? 0U : 1U;
  uint16_t base_even_color = ((pattern & (1U << 1U)) != 0U)
                             ? DISP_RGB565_WHITE
                             : DISP_RGB565_BLACK;
  uint16_t base_odd_color = base_even_color ^ DISP_RGB565_WHITE;

  if (!__atomic_exchange(&disp_update_ready, false, memory_order_acq_rel)) {
    return;
  }

  for (unsigned int y = 0U; y < DISP_HEIGHT; y++) {
    uint16_t row_mask = (((y ^ selected_row_parity) & 1U) == 0U)
                        ? DISP_RGB565_WHITE
                        : DISP_RGB565_BLACK;
    uint16_t *row = &disp_pixels[y * DISP_WIDTH];
    uint16_t even_color = base_even_color | row_mask;
    uint16_t odd_color = base_odd_color | row_mask;

    disp_fill_row_pattern(row, even_color, odd_color);
  }

  (void)disp_submit_frame();
}

static void disp_cloud(unsigned int inverse)
{
  unsigned int invert = inverse & 1U;

  if (!__atomic_exchange(&disp_update_ready, false, memory_order_acq_rel)) {
    return;
  }

  for (unsigned int y = 0U; y < DISP_HEIGHT; y++) {
    uint16_t even_color = (((y ^ invert) & 1U) == 0U)
                          ? DISP_RGB565_WHITE
                          : DISP_RGB565_BLACK;
    uint16_t odd_color = even_color ^ DISP_RGB565_WHITE;
    uint16_t *row = &disp_pixels[y * DISP_WIDTH];

    disp_fill_row_pattern(row, even_color, odd_color);
  }

  (void)disp_submit_frame();
}

static void disp_flashing(unsigned int white)
{
  uint16_t color = white != 0U ? DISP_RGB565_WHITE : DISP_RGB565_BLACK;

  if (!__atomic_exchange(&disp_update_ready, false, memory_order_acq_rel)) {
    return;
  }

  disp_fill_color(color);
  (void)disp_submit_frame();
}

static void disp_circles(unsigned int dummy)
{
  (void)dummy;

  if (!__atomic_exchange(&disp_update_ready, false, memory_order_acq_rel)) {
    return;
  }

  disp_fill_color(DISP_RGB565_BLACK);
  for (unsigned int radius = DISP_CIRCLE_RADIUS_STEP;
       radius <= DISP_CIRCLE_MAX_RADIUS;
       radius += DISP_CIRCLE_RADIUS_STEP) {
    disp_draw_circle_ring(radius, DISP_RGB565_WHITE);
  }

  disp_fill_rect(0U,
                 (DISP_HEIGHT / 2U) - (DISP_CROSSHAIR_WIDTH / 2U),
                 DISP_WIDTH,
                 DISP_CROSSHAIR_WIDTH,
                 DISP_RGB565_WHITE);
  disp_fill_rect((DISP_WIDTH / 2U) - (DISP_CROSSHAIR_WIDTH / 2U),
                 0U,
                 DISP_CROSSHAIR_WIDTH,
                 DISP_HEIGHT,
                 DISP_RGB565_WHITE);

  (void)disp_submit_frame();
}

static void disp_subpixel(unsigned int dummy)
{
  (void)dummy;

  static const uint16_t rgb_order[DISP_SUBPIXEL_COLOR_ORDER_SIZE] = {
    DISP_RGB565_RED,
    DISP_RGB565_GREEN,
    DISP_RGB565_BLUE,
  };
  static const uint16_t bgr_order[DISP_SUBPIXEL_COLOR_ORDER_SIZE] = {
    DISP_RGB565_BLUE,
    DISP_RGB565_GREEN,
    DISP_RGB565_RED,
  };
  static const uint16_t separated_order[DISP_SUBPIXEL_SEPARATED_ORDER_SIZE] = {
    DISP_RGB565_RED,
    DISP_RGB565_BLACK,
    DISP_RGB565_GREEN,
    DISP_RGB565_BLACK,
    DISP_RGB565_BLUE,
    DISP_RGB565_BLACK,
  };
  unsigned int inner_width = DISP_WIDTH - (2U * DISP_SUBPIXEL_MARGIN_X);
  unsigned int top_band_y = DISP_SUBPIXEL_MARGIN_Y;
  unsigned int middle_band_y = top_band_y + DISP_SUBPIXEL_BAND_HEIGHT + DISP_SUBPIXEL_BAND_GAP;
  unsigned int bottom_band_y = middle_band_y + DISP_SUBPIXEL_BAND_HEIGHT + DISP_SUBPIXEL_BAND_GAP;
  unsigned int half_width = inner_width / 2U;

  if (!__atomic_exchange(&disp_update_ready, false, memory_order_acq_rel)) {
    return;
  }

  disp_fill_color(DISP_RGB565_BLACK);
  // Compare contiguous RGB/BGR stripes with isolated color lines and white edge transitions.
  for (unsigned int x = 0U; x < half_width; x++) {
    disp_fill_rect(DISP_SUBPIXEL_MARGIN_X + x,
                   top_band_y,
                   1U,
                   DISP_SUBPIXEL_BAND_HEIGHT,
                   rgb_order[x % DISP_SUBPIXEL_COLOR_ORDER_SIZE]);
  }

  for (unsigned int x = 0U; x < (inner_width - half_width); x++) {
    disp_fill_rect(DISP_SUBPIXEL_MARGIN_X + half_width + x,
                   top_band_y,
                   1U,
                   DISP_SUBPIXEL_BAND_HEIGHT,
                   bgr_order[x % DISP_SUBPIXEL_COLOR_ORDER_SIZE]);
  }

  for (unsigned int x = 0U; x < inner_width; x++) {
    if ((x % DISP_SUBPIXEL_COLOR_ORDER_SIZE) == 0U) {
      disp_fill_rect(DISP_SUBPIXEL_MARGIN_X + x,
                     middle_band_y,
                     1U,
                     DISP_SUBPIXEL_BAND_HEIGHT,
                     DISP_RGB565_WHITE);
    }
  }

  for (unsigned int x = 0U; x < inner_width; x++) {
    uint16_t color = separated_order[x % DISP_SUBPIXEL_SEPARATED_ORDER_SIZE];

    if (color != DISP_RGB565_BLACK) {
      disp_fill_rect(DISP_SUBPIXEL_MARGIN_X + x,
                     bottom_band_y,
                     1U,
                     DISP_SUBPIXEL_BAND_HEIGHT,
                     color);
    }
  }

  (void)disp_submit_frame();
}

static void disp_draw_patch_span(int start_x, int y, int width, uint16_t color565)
{
  if (y < 0 || y >= (int)DISP_HEIGHT || width <= 0) {
    return;
  }

  if (start_x < 0) {
    width += start_x;
    start_x = 0;
  }

  if (start_x >= (int)DISP_WIDTH || width <= 0) {
    return;
  }

  if ((start_x + width) > (int)DISP_WIDTH) {
    width = (int)DISP_WIDTH - start_x;
  }

  for (int px = 0; px < width; px++) {
    disp_pixels[(unsigned int)y * DISP_WIDTH + (unsigned int)(start_x + px)] = DISP_PIXEL(color565);
  }
}

#if DISP_COLOR_PATH_HEX_GRID
static int disp_hex_patch_row_inset(int patch_y)
{
  int edge_y = patch_y;

  if (edge_y > ((DISP_COLOR_HEX_PATCH_SIZE - 1) - patch_y)) {
    edge_y = (DISP_COLOR_HEX_PATCH_SIZE - 1) - patch_y;
  }

  if (edge_y >= DISP_COLOR_HEX_PATCH_TIP_ROWS) {
    return 0;
  }

  return (((DISP_COLOR_HEX_PATCH_TIP_ROWS - 1 - edge_y) * (DISP_COLOR_HEX_PATCH_SIZE / 2))
          + (DISP_COLOR_HEX_PATCH_TIP_ROWS - 1))
         / DISP_COLOR_HEX_PATCH_TIP_ROWS;
}

static void disp_draw_hex_patch(int center_x, int center_y, uint16_t color565)
{
  int start_x = center_x - (DISP_COLOR_HEX_PATCH_SIZE / 2);
  int start_y = center_y - (DISP_COLOR_HEX_PATCH_SIZE / 2);

  for (int py = 0; py < DISP_COLOR_HEX_PATCH_SIZE; py++) {
    int inset = disp_hex_patch_row_inset(py);

    disp_draw_patch_span(start_x + inset,
                         start_y + py,
                         DISP_COLOR_HEX_PATCH_SIZE - (2 * inset),
                         color565);
  }
}

static void disp_render_colors_hex(const uint16_t *colors)
{
  unsigned int color_idx = 0U;
  int center_row = DISP_COLOR_HEX_PATCH_ROW_COUNT / 2;

  for (int r = 0; r < DISP_COLOR_HEX_PATCH_ROW_COUNT; r++) {
    int count = disp_color_hex_patch_row_counts[r];
    int row_distance = r - center_row;
    int row_shift;
    int y_center = ((int)DISP_HEIGHT / 2) + (disp_color_hex_patch_row_y_indices[r] * DISP_COLOR_HEX_PATCH_ROW_STEP);
    int first_center_x;

    if (row_distance < 0) {
      row_distance = -row_distance;
    }

    // Use a balanced two-phase stagger so the honeycomb stays centered.
    row_shift = ((row_distance % 2) != 0)
                ? DISP_COLOR_HEX_PATCH_PHASE_OFFSET
                : -DISP_COLOR_HEX_PATCH_PHASE_OFFSET;

    first_center_x = ((int)DISP_WIDTH / 2)
                     - (((count - 1) * DISP_COLOR_HEX_PATCH_SIZE) / 2)
                     + row_shift;

    for (int c = 0; c < count; c++) {
      int x_center = first_center_x + (c * DISP_COLOR_HEX_PATCH_SIZE);

      disp_draw_hex_patch(x_center, y_center, colors[color_idx++]);
    }
  }
}
#else
static void disp_draw_square_patch(int center_x, int center_y, uint16_t color565)
{
  int start_x = center_x - (DISP_COLOR_SQUARE_PATCH_SIZE / 2);
  int start_y = center_y - (DISP_COLOR_SQUARE_PATCH_SIZE / 2);

  for (int py = 0; py < DISP_COLOR_SQUARE_PATCH_SIZE; py++) {
    disp_draw_patch_span(start_x,
                         start_y + py,
                         DISP_COLOR_SQUARE_PATCH_SIZE,
                         color565);
  }
}

static void disp_render_colors_square(const uint16_t *colors)
{
  unsigned int color_idx = 0U;

  for (int r = 0; r < DISP_COLOR_SQUARE_PATCH_ROW_COUNT; r++) {
    int count = disp_color_square_patch_row_counts[r];
    int y_center = ((int)DISP_HEIGHT / 2) + (disp_color_square_patch_row_y_indices[r] * DISP_COLOR_SQUARE_PATCH_SIZE);
    int first_center_x = (((int)DISP_WIDTH - (count * DISP_COLOR_SQUARE_PATCH_SIZE)) / 2)
                         + (DISP_COLOR_SQUARE_PATCH_SIZE / 2);

    for (int c = 0; c < count; c++) {
      int x_center = first_center_x + (c * DISP_COLOR_SQUARE_PATCH_SIZE);

      disp_draw_square_patch(x_center, y_center, colors[color_idx++]);
    }
  }
}
#endif

static void disp_render_colors(void)
{
  uint16_t colors[DISP_COLOR_PATCH_COUNT];
  unsigned int color_idx = 0U;

  // 31 Pure Reds
  for (unsigned int r = 1U; r <= DISP_RED_RGB565_MASK; r++) {
    colors[color_idx++] = (uint16_t)(r << DISP_RED_RGB565_SHIFT);
  }

  // 63 Pure Greens
  for (unsigned int g = 1U; g <= DISP_GREEN_RGB565_MASK; g++) {
    colors[color_idx++] = (uint16_t)(g << DISP_GREEN_RGB565_SHIFT);
  }

  // 31 Pure Blues
  for (unsigned int b = 1U; b <= DISP_BLUE_RGB565_MASK; b++) {
    colors[color_idx++] = (uint16_t)(b << DISP_BLUE_RGB565_SHIFT);
  }

#if DISP_COLOR_PATH_HEX_GRID
  disp_render_colors_hex(colors);
#else
  disp_render_colors_square(colors);
#endif
}

static void disp_render_grid(void)
{
  for (unsigned int x = 0U; x < DISP_WIDTH; x += DISP_GRID_STEP) {
    disp_fill_rect(x, 0U, 1U, DISP_HEIGHT, DISP_RGB565_WHITE);
  }

  for (unsigned int y = 0U; y < DISP_HEIGHT; y += DISP_GRID_STEP) {
    disp_fill_rect(0U, y, DISP_WIDTH, 1U, DISP_RGB565_WHITE);
  }
}

static void disp_color_patches(unsigned int dummy)
{
  (void)dummy;

  if (!__atomic_exchange(&disp_update_ready, false, memory_order_acq_rel)) {
    return;
  }

  disp_fill_color(DISP_RGB565_BLACK);
  disp_render_colors();
  (void)disp_submit_frame();
}

static void disp_grid(unsigned int dummy)
{
  (void)dummy;

  if (!__atomic_exchange(&disp_update_ready, false, memory_order_acq_rel)) {
    return;
  }

  disp_fill_color(DISP_RGB565_BLACK);
  disp_render_grid();
  (void)disp_submit_frame();
}

static void disp_plasma_render_frame(void)
{
  uint8_t frame_phase0 = (uint8_t)(disp_plasma_frame_counter * DISP_PLASMA_FRAME_PHASE0_STEP);
  uint8_t frame_phase1 = (uint8_t)(disp_plasma_frame_counter * DISP_PLASMA_FRAME_PHASE1_STEP);
  uint8_t row_phase0 = (uint8_t)(disp_plasma_frame_counter * DISP_PLASMA_ROW_PHASE0_STEP);
  uint8_t row_phase1 = (uint8_t)(disp_plasma_frame_counter * DISP_PLASMA_ROW_PHASE1_STEP);

  for (unsigned int y = 0U; y < DISP_HEIGHT; y++) {
    uint16_t *row = &disp_pixels[y * DISP_WIDTH];
    uint8_t y_term = disp_plasma_wave_lut[row_phase0];
    uint8_t phase_x0 = (uint8_t)(frame_phase0 + y);
    uint8_t phase_x1 = (uint8_t)(frame_phase1 - (y * DISP_PLASMA_ROW_X_OFFSET_STEP));
    uint8_t phase_diag = row_phase1;
    uint8_t row_scramble = (uint8_t)((y * DISP_PLASMA_ROW_SCRAMBLE_STEP) + disp_plasma_frame_counter);

    for (unsigned int x = 0U; x < DISP_WIDTH; x++) {
      unsigned int mix = (unsigned int)y_term
                         + (unsigned int)disp_plasma_wave_lut[phase_x0]
                         + (unsigned int)disp_plasma_wave_lut[phase_diag]
                         + (unsigned int)disp_plasma_wave_lut[(uint8_t)(phase_x1 ^ row_scramble)];

      row[x] = DISP_PIXEL(disp_plasma_palette[(uint8_t)(mix >> 2U)]);

      phase_x0 = (uint8_t)(phase_x0 + DISP_PLASMA_INNER_PHASE0_STEP);
      phase_x1 = (uint8_t)(phase_x1 + DISP_PLASMA_INNER_PHASE1_STEP);
      phase_diag = (uint8_t)(phase_diag + DISP_PLASMA_INNER_DIAG_STEP);
    }

    row_phase0 = (uint8_t)(row_phase0 + DISP_PLASMA_OUTER_PHASE0_STEP);
    row_phase1 = (uint8_t)(row_phase1 - DISP_PLASMA_OUTER_PHASE1_STEP);
  }
}

static void disp_plasma_process(void)
{
  if (!__atomic_exchange(&disp_update_ready, false, memory_order_acq_rel)) {
    return;
  }

  disp_plasma_render_frame();
  (void)disp_submit_frame();

  disp_plasma_frame_counter++;
}

static void disp_plasma_mainloop(void)
{
  disp_plasma_frame_counter = 0U;
  disp_plasma_init_tables();

  common_stop = false;

  common_pause_console();

  while (common_console_inactive()) {
    disp_plasma_process();
  }

  common_resume_console();

  common_stop = true;
}

static void disp_fire_render_frame(void)
{
  const int center_x_twice = (int)DISP_WIDTH;
  const int center_y_twice = (int)DISP_HEIGHT;
  const uint32_t visible_radius_sq = (uint32_t)((DISP_CIRCLE_MAX_RADIUS * 2U)
                                                * (DISP_CIRCLE_MAX_RADIUS * 2U));

  disp_fire_update_sector_heat();

  for (unsigned int y = 0U; y < DISP_HEIGHT; y++) {
    uint16_t *row = &disp_pixels[y * DISP_WIDTH];
    int dy_twice = ((int)(y * 2U) + 1) - center_y_twice;
    unsigned int abs_dy_twice = (unsigned int)(dy_twice < 0 ? -dy_twice : dy_twice);
    uint32_t dy_sq = (uint32_t)(dy_twice * dy_twice);

    for (unsigned int x = 0U; x < DISP_WIDTH; x++) {
      int dx_twice = ((int)(x * 2U) + 1) - center_x_twice;
      unsigned int abs_dx_twice = (unsigned int)(dx_twice < 0 ? -dx_twice : dx_twice);
      uint32_t dist_sq = (uint32_t)(dx_twice * dx_twice) + dy_sq;
      unsigned int intensity = 0U;

      if (dist_sq > visible_radius_sq) {
        row[x] = DISP_PIXEL(DISP_RGB565_BLACK);
        continue;
      }

      {
        unsigned int radius = disp_fire_radius(abs_dx_twice, abs_dy_twice);
        unsigned int sector = disp_fire_sector(dx_twice, dy_twice);
        unsigned int sector_heat = disp_fire_sector_heat[sector];
        // Advect the phase against radius so wisps appear to move outward.
        uint8_t trail = disp_fire_noise8((disp_fire_frame_counter * DISP_FIRE_OUTWARD_SPEED)
                                         + (sector * 0x101U)
                                         - (radius * DISP_FIRE_TRAIL_RADIUS_STEP));
        uint8_t spark = disp_fire_noise8((disp_fire_frame_counter * 9U)
                                         + (sector * 0x47U)
                                         + ((abs_dx_twice + abs_dy_twice)
                                            * DISP_FIRE_SPARK_RADIUS_STEP));
        unsigned int reach = DISP_FIRE_MIN_REACH
                             + ((sector_heat * DISP_FIRE_REACH_SPAN) >> 8U)
                             + (trail >> 4U);

        if (reach > DISP_CIRCLE_MAX_RADIUS) {
          reach = DISP_CIRCLE_MAX_RADIUS;
        }

        if (radius < DISP_FIRE_CORE_RADIUS) {
          intensity = (DISP_FIRE_CORE_RADIUS - radius) * 8U;
        }

        if (radius < reach) {
          unsigned int remaining = reach - radius;

          intensity += (remaining << 1U)
                       + ((remaining * sector_heat) >> 6U)
                       + (((unsigned int)trail * remaining) >> 8U)
                       + (((unsigned int)spark * remaining) >> 9U);
        } else if (trail > 232U && radius < (reach + 8U)) {
          intensity = (trail - 232U) << 2U;
        }

        if (radius > DISP_FIRE_CORE_RADIUS) {
          unsigned int cooling = (radius - DISP_FIRE_CORE_RADIUS) * 2U;

          intensity = intensity > cooling ? intensity - cooling : 0U;
        }
      }

      if (intensity > DISP_PLASMA_WAVE_MAX) {
        intensity = DISP_PLASMA_WAVE_MAX;
      }

      row[x] = DISP_PIXEL(disp_fire_palette[(uint8_t)intensity]);
    }
  }
}

static void disp_fire_process(void)
{
  if (!__atomic_exchange(&disp_update_ready, false, memory_order_acq_rel)) {
    return;
  }

  disp_fire_render_frame();
  (void)disp_submit_frame();

  disp_fire_frame_counter++;
}

static void disp_fire_mainloop(void)
{
  disp_fire_frame_counter = 0U;
  disp_fire_init_tables();

  common_stop = false;

  common_pause_console();

  while (common_console_inactive()) {
    disp_fire_process();
  }

  common_resume_console();

  common_stop = true;
}

#define DISP_HELPER_COUNT (sizeof(disp_helpers) / sizeof(disp_helpers[0]))
#define DISP_STRESS_HELPER_COUNT (sizeof(disp_stress_helpers) / sizeof(disp_stress_helpers[0]))

static const disp_helper_entry_t disp_helpers[] = {
  { "Fill with black", disp_fill, DISP_RGB565_BLACK },
  { "Fill with white", disp_fill, DISP_RGB565_WHITE },
  { "Fill with red", disp_fill, DISP_RGB565_RED },
  { "Fill with green", disp_fill, DISP_RGB565_GREEN },
  { "Fill with blue", disp_fill, DISP_RGB565_BLUE },
  { "Odd rows", disp_horizontal, 1U },
  { "Even rows", disp_horizontal, 0U },
  { "Odd columns", disp_vertical, 1U },
  { "Even columns", disp_vertical, 0U },
  { "Raster 1", disp_raster, 0U },
  { "Raster 2", disp_raster, 2U },
  { "Raster 3", disp_raster, 3U },
  { "Raster 4", disp_raster, 1U },
  { "Cloud", disp_cloud, 0U },
  { "Inverse cloud", disp_cloud, 1U },
  { "Concentric circles", disp_circles, 0U },
  { "Grid", disp_grid, 0U },
  { "Subpixel test", disp_subpixel, 0U },
  { "Orientation test", disp_orientation, 0U },
  { "Color patches", disp_color_patches, 0U },
};

static const disp_helper_entry_t disp_stress_helpers[] = {
  { "Rows", disp_horizontal, 1U },
  { "Columns", disp_vertical, 1U },
  { "Raster", disp_raster, 3U },
  { "Cloud", disp_cloud, 1U },
  { "Flashing", disp_flashing, 1U },
  { "Walking line", disp_line, DISP_HEIGHT - 1U },
};

static void cmd_dsp_list(sl_cli_command_arg_t *arguments)
{
  (void)arguments;

  printf("Display tests:\n");
  for (unsigned int i = 0U; i < DISP_HELPER_COUNT; i++) {
    printf(" #%u: %s\n", i, disp_helpers[i].name);
  }

  printf("\nDisplay stress tests:\n");
  for (unsigned int i = 0U; i < DISP_STRESS_HELPER_COUNT; i++) {
    printf(" #%u: %s\n", i, disp_stress_helpers[i].name);
  }

  printf("\n");
}

static bool disp_time_before(uint32_t a, uint32_t b)
{
  return (int32_t)(b - a) > 0;
}

static void disp_test_process(void)
{
  if (disp_test_armed) {
    uint32_t now = sl_sleeptimer_get_tick_count();

    if (disp_time_before(now, disp_test_timeout)) {
      return;
    }
  }

  while (!__atomic_load(&disp_update_ready, memory_order_acquire)) {
    __COMPILER_BARRIER();
  }

  disp_helpers[disp_test_index].helper(disp_helpers[disp_test_index].arg);
  disp_test_timeout = sl_sleeptimer_get_tick_count() + disp_test_timeout_ticks;

  disp_test_index++;
  if (disp_test_index >= DISP_HELPER_COUNT) {
    disp_test_index = 0U;
  }

  disp_test_armed = true;
}

static void disp_test_mainloop(void)
{
  common_stop = false;

  common_pause_console();

  disp_test_index = 0U;
  disp_test_armed = false;

  while (common_console_inactive()) {
    disp_test_process();
  }

  common_resume_console();

  common_stop = true;
}

static void disp_stress_process(unsigned int index)
{
  const disp_helper_entry_t *helper = &disp_stress_helpers[index];

  if (!__atomic_load(&disp_update_ready, memory_order_acquire)) {
    return;
  }

  helper->helper(disp_stress_index);

  disp_stress_index++;
  if (disp_stress_index > helper->arg) {
    disp_stress_index = 0U;
  }
}

static void disp_stress_mainloop(unsigned int index)
{
  common_stop = false;

  common_pause_console();

  disp_stress_index = 0U;

  while (common_console_inactive()) {
    disp_stress_process(index);
  }

  common_resume_console();

  common_stop = true;
}

static void cmd_dsp_test_help(void)
{
  printf("Syntax: dsp test [index]\n");
  printf("Where index is an optional number to choose the specific screen to show from the list below:\n");
  for (unsigned int i = 0U; i < DISP_HELPER_COUNT; i++) {
    printf(" #%u: %s\n", i, disp_helpers[i].name);
  }

  printf("\nIf no index is provided, the test will cycle through all screens with a 10-second delay between each.\n\n");
}

static void cmd_dsp_test(sl_cli_command_arg_t *arguments)
{
  int count;
  long idx;
  const char *arg;
  char *endp;

  count = sl_cli_get_argument_count(arguments);
  if (count < 0 || count > 1) {
    cmd_dsp_test_help();
    return;
  }

  if (count) {
    arg = sl_cli_get_argument_string(arguments, 0);
    idx = strtol(arg, &endp, DISP_TEST_INDEX_BASE);
    if (*endp != '\0') {
      cmd_dsp_test_help();
      return;
    }

    if (idx < 0 || idx >= (long)DISP_HELPER_COUNT) {
      cmd_dsp_test_help();
      return;
    }

    disp_helpers[idx].helper(disp_helpers[idx].arg);

    return;
  }

  printf("Displaying test screens...\n");
  disp_test_mainloop();
  printf("Stopped.\n");
}

static void cmd_dsp_stress_help(void)
{
  printf("Syntax: dsp stress <index>\n");
  printf("Where index is the index of the stress test screen to display from the list below:\n");
  for (unsigned int i = 0U; i < DISP_STRESS_HELPER_COUNT; i++) {
    printf(" #%u: %s\n", i, disp_stress_helpers[i].name);
  }

  printf("\n");
}

static void cmd_dsp_stress(sl_cli_command_arg_t *arguments)
{
  int count;
  long idx;
  const char *arg;
  char *endp;

  count = sl_cli_get_argument_count(arguments);
  if (count != 1) {
    cmd_dsp_stress_help();
    return;
  }

  arg = sl_cli_get_argument_string(arguments, 0);
  idx = strtol(arg, &endp, DISP_TEST_INDEX_BASE);
  if (*endp != '\0') {
    cmd_dsp_stress_help();
    return;
  }

  if (idx < 0 || idx >= (long)DISP_STRESS_HELPER_COUNT) {
    cmd_dsp_stress_help();
    return;
  }

  printf("Displaying stress test screen #%ld...\n", idx);
  disp_stress_mainloop((unsigned int)idx);
  printf("Stopped.\n");
}

static void cmd_dsp_plasma(sl_cli_command_arg_t *arguments)
{
  (void)arguments;

  printf("Displaying plasma...\n");
  disp_plasma_mainloop();
  printf("Stopped.\n");
}

static void cmd_dsp_fire(sl_cli_command_arg_t *arguments)
{
  (void)arguments;

  printf("Displaying fire...\n");
  disp_fire_mainloop();
  printf("Stopped.\n");
}

static void cmd_dsp_dimming_help(void)
{
  printf("Syntax: dsp dim <state>\n");
  printf("Where state is 'on' or 'off' to turn on or off the dimming respectively.\n\n");
}

static void cmd_dsp_dimming(sl_cli_command_arg_t *arguments)
{
  int count;
  bool state;
  const char *arg;

  count = sl_cli_get_argument_count(arguments);
  if (count != 1) {
    cmd_dsp_dimming_help();
    return;
  }

  arg = sl_cli_get_argument_string(arguments, 0);
  if (strcasecmp(arg, "on") == 0) {
    state = true;
  } else if (strcasecmp(arg, "off") == 0) {
    state = false;
  } else {
    cmd_dsp_dimming_help();
    return;
  }

  disp_set_dimming(state);
}

static void cmd_dsp_brightness_help(void)
{
  printf("Syntax: dsp br <brightness>\n");
  printf("Where brightness is a number between 0 and %u to set the display brightness respectively.\n\n",
         DISP_MAX_BRIGHTNESS);
}

static void cmd_dsp_brightness(sl_cli_command_arg_t *arguments)
{
  int count;
  long idx;
  const char *arg;
  char *endp;

  count = sl_cli_get_argument_count(arguments);
  if (count != 1) {
    cmd_dsp_brightness_help();
    return;
  }

  arg = sl_cli_get_argument_string(arguments, 0);
  idx = strtol(arg, &endp, DISP_TEST_INDEX_BASE);
  if (*endp != '\0') {
    cmd_dsp_brightness_help();
    return;
  }

  if (idx < 0 || idx > (long)DISP_MAX_BRIGHTNESS) {
    cmd_dsp_brightness_help();
    return;
  }

  printf("Setting display brightness to %ld.\n", idx);
  disp_set_brightness((unsigned int)idx);
}

static void cmd_dsp_hflip(sl_cli_command_arg_t *arguments)
{
  (void)arguments;

  disp_flip_horizontal();
}

static void cmd_dsp_vflip(sl_cli_command_arg_t *arguments)
{
  (void)arguments;

  disp_flip_vertical();
}

static void cmd_dsp_rotation_help(void)
{
  printf("Syntax: dsp rot <rotation>\n");
  printf("Where rotation is a number between 0 and 270 in 90 degree increments to set the display rotation respectively.\n\n");
}

static void cmd_dsp_rotation(sl_cli_command_arg_t *arguments)
{
  int count;
  long rot;
  const char *arg;
  disp_rotation_t rotation;
  char *endp;

  count = sl_cli_get_argument_count(arguments);
  if (count != 1) {
    cmd_dsp_rotation_help();
    return;
  }

  arg = sl_cli_get_argument_string(arguments, 0);
  rot = strtol(arg, &endp, DISP_TEST_INDEX_BASE);
  if (*endp != '\0') {
    cmd_dsp_rotation_help();
    return;
  }

  switch (rot) {
    case 0:
      rotation = DISP_ROTATION_0;
      break;
    case 90:
      rotation = DISP_ROTATION_90;
      break;
    case 180:
      rotation = DISP_ROTATION_180;
      break;
    case 270:
      rotation = DISP_ROTATION_270;
      break;
    default:
      cmd_dsp_rotation_help();
      return;
  }

  printf("Setting display rotation to %ld.\n", rot);
  disp_set_rotation(rotation);
}

static void cmd_dsp_tear_help(void)
{
  printf("Syntax: dsp tear <position>\n");
  printf("Where position is a number between 0 and 65535 to set the tearing position respectively (clamped by the backend).\n\n");
}

static void cmd_dsp_tear(sl_cli_command_arg_t *arguments)
{
  int count;
  long pos;
  const char *arg;
  char *endp;

  count = sl_cli_get_argument_count(arguments);
  if (count != 1) {
    cmd_dsp_tear_help();
    return;
  }

  arg = sl_cli_get_argument_string(arguments, 0);
  pos = strtol(arg, &endp, DISP_TEST_INDEX_BASE);
  if (*endp != '\0') {
    cmd_dsp_tear_help();
    return;
  }

  // The actual limit is platform-dependent, use UINT16_MAX as a safe limit.
  // The backend is going to clamp the value to the actual limit.
  if (pos < 0 || pos > UINT16_MAX) {
    cmd_dsp_tear_help();
    return;
  }

  printf("Setting tearing position to %ld.\n", pos);
  disp_set_tearing_position((unsigned int)pos);
}

static void cmd_dsp_info(sl_cli_command_arg_t *arguments)
{
  (void)arguments;
  unsigned int tearing_position;
  disp_rotation_t rotation;
  unsigned int brightness;
  bool dimming;
  bool horizontal_flip;
  bool vertical_flip;

  if (!disp_get_tearing_position(&tearing_position)) {
    printf("Failed to get tearing position.\n");
    return;
  }

  if (!disp_get_rotation(&rotation)) {
    printf("Failed to get display rotation.\n");
    return;
  }

  if (!disp_get_horizontal_flip(&horizontal_flip)) {
    printf("Failed to get horizontal flip state.\n");
    return;
  }

  if (!disp_get_vertical_flip(&vertical_flip)) {
    printf("Failed to get vertical flip state.\n");
    return;
  }

  if (!disp_get_brightness(&brightness)) {
    printf("Failed to get display brightness.\n");
    return;
  }

  if (!disp_get_dimming(&dimming)) {
    printf("Failed to get dimming state.\n");
    return;
  }

  printf("Display information:\n");
  printf("Tearing position: %u\n", tearing_position);
  printf("Rotation: %d\n", (int)rotation);
  printf("Flipped horizontally: %s\n", horizontal_flip ? "yes" : "no");
  printf("Flipped vertically: %s\n", vertical_flip ? "yes" : "no");
  printf("Dimming: %s\n", dimming ? "yes" : "no");
  printf("Brightness: %d\n", (int)brightness);
}

static const sl_cli_command_info_t sli_cmd_dsp_plasma =
  SL_CLI_COMMAND(cmd_dsp_plasma,
                 "Display plasma",
                 "",
                 { SL_CLI_ARG_END, });

static const sl_cli_command_info_t sli_cmd_dsp_fire =
  SL_CLI_COMMAND(cmd_dsp_fire,
                 "Display radial fire",
                 "",
                 { SL_CLI_ARG_END, });

static const sl_cli_command_info_t sli_cmd_dsp_test =
  SL_CLI_COMMAND(cmd_dsp_test,
                 "Display test screens",
                 "[index] - optional index to choose the specific screen",
                 { SL_CLI_ARG_STRINGOPT, SL_CLI_ARG_END, });

static const sl_cli_command_info_t sli_cmd_dsp_stress =
  SL_CLI_COMMAND(cmd_dsp_stress,
                 "Display a stress test screen",
                 "<index> - the index of the stress test screen to display",
                 { SL_CLI_ARG_STRING, SL_CLI_ARG_END, });

static const sl_cli_command_info_t sli_cmd_dsp_dimming =
  SL_CLI_COMMAND(cmd_dsp_dimming,
                 "Set the dimming state",
                 "<state> - where 'on' and 'off' means turning the dimming on and off espectively",
                 { SL_CLI_ARG_STRING, SL_CLI_ARG_END, });

static const sl_cli_command_info_t sli_cmd_dsp_brightness =
  SL_CLI_COMMAND(cmd_dsp_brightness,
                 "Set the display brightness",
                 "<brightness> - the brightness level to set",
                 { SL_CLI_ARG_STRING, SL_CLI_ARG_END, });

static const sl_cli_command_info_t sli_cmd_dsp_hflip =
  SL_CLI_COMMAND(cmd_dsp_hflip,
                 "Flip the display horizontally",
                 "",
                 { SL_CLI_ARG_END, });

static const sl_cli_command_info_t sli_cmd_dsp_vflip =
  SL_CLI_COMMAND(cmd_dsp_vflip,
                 "Flip the display vertically",
                 "",
                 { SL_CLI_ARG_END, });

static const sl_cli_command_info_t sli_cmd_dsp_rotation =
  SL_CLI_COMMAND(cmd_dsp_rotation,
                 "Set the display rotation",
                 "<rotation> - the rotation to set (0, 90, 180, 270)",
                 { SL_CLI_ARG_STRING, SL_CLI_ARG_END, });

static const sl_cli_command_info_t sli_cmd_dsp_list =
  SL_CLI_COMMAND(cmd_dsp_list,
                 "Display list of tests and stress tests",
                 "",
                 { SL_CLI_ARG_END, });

static const sl_cli_command_info_t sli_cmd_dsp_tear =
  SL_CLI_COMMAND(cmd_dsp_tear,
                 "Set the tearing position",
                 "<position> - the position to set (clamped by the backend)",
                 { SL_CLI_ARG_STRING, SL_CLI_ARG_END, });

static const sl_cli_command_info_t sli_cmd_dsp_info =
  SL_CLI_COMMAND(cmd_dsp_info,
                 "Display information",
                 "",
                 { SL_CLI_ARG_END, });

static const sl_cli_command_entry_t dsp_cmdtable[] = {
  { "plasma", &sli_cmd_dsp_plasma, false, },
  { "fire", &sli_cmd_dsp_fire, false, },
  { "test", &sli_cmd_dsp_test, false, },
  { "stress", &sli_cmd_dsp_stress, false, },
  { "dim", &sli_cmd_dsp_dimming, false, },
  { "br", &sli_cmd_dsp_brightness, false, },
  { "hflip", &sli_cmd_dsp_hflip, false, },
  { "vflip", &sli_cmd_dsp_vflip, false, },
  { "rot", &sli_cmd_dsp_rotation, false, },
  { "tear", &sli_cmd_dsp_tear, false, },
  { "list", &sli_cmd_dsp_list, false, },
  { "info", &sli_cmd_dsp_info, false, },
  { NULL, NULL, false, },
};

static const sl_cli_command_info_t sli_cmd_dsp =
  SL_CLI_COMMAND_GROUP(&dsp_cmdtable,
                       "Display-related commands");

static const sl_cli_command_entry_t cmdtable[] = {
  { "dsp", &sli_cmd_dsp, false, },
  { NULL, NULL, false, },
};

static sl_cli_command_group_t cmdgroup = {
  { NULL },
  false,
  cmdtable,
};

bool disp_cli_init(void)
{
  void *buffer = NULL;

  if (disp_initialized) {
    return true;
  }

  if (disp_get_frame_buffer_count() == 0U) {
    return false;
  }

  if (!disp_get_frame_buffer(0U, &buffer) || !buffer) {
    return false;
  }

  if (disp_get_frame_buffer_size() != DISP_FRAME_BUFFER_BYTES) {
    return false;
  }

  disp_test_timeout_ticks = sl_sleeptimer_ms_to_tick(DISP_TEST_TIMEOUT_MSECS);
  disp_buffer_handle = buffer;
  disp_pixels = (uint16_t *)buffer;
  __atomic_store(&disp_update_ready, true, memory_order_release);

  disp_set_buffer_done_callback(disp_buffer_done);

  sl_cli_command_add_command_group(sl_cli_inst_handle, &cmdgroup);

  disp_initialized = true;

  return true;
}

bool disp_cli_deinit(void)
{
  if (!disp_initialized) {
    return true;
  }

  sl_cli_command_remove_command_group(sl_cli_inst_handle, &cmdgroup);

  disp_set_buffer_done_callback(NULL);
  disp_buffer_handle = NULL;
  disp_pixels = NULL;
  disp_initialized = false;
  __atomic_store(&disp_update_ready, false, memory_order_release);

  return true;
}

#else

bool disp_cli_init(void)
{
  return true;
}

bool disp_cli_deinit(void)
{
  return true;
}

#endif

#endif
