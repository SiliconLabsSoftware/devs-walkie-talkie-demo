/***************************************************************************//**
 * @file gc9a01.c
 * @brief Display driver for the GC9A01 LCD controller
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

#if BOARD_HAVE_DLCT13CDS1

#include "gc9a01.h"
#include "disp.h"

#if BOARD_HAVE_DLCT13CDS1
#include "dlct13cds1.h"
#endif

#include "system.h"
#include "common_tools.h"

#include <sl_clock_manager.h>
#include <sl_gpio.h>
#include <sl_hal_ldma.h>
#include <sl_hal_gpio.h>
#include <sl_hal_prs.h>
#include <sl_hal_prs_enums.h>
#include <sl_hal_eusart.h>
#include <sl_hal_timer.h>
#include <sl_udelay.h>

#include <em_device.h>

#include <ecode.h>
#include <dmadrv.h>

#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdarg.h>
#include <inttypes.h>
#include <string.h>

#include "disp_config.h"

#include "pin_config.h"

// The documentation of LDMA_CHx_LOOP is wrong as the hardware aborts the loop when it detects an
// underflow/wrap while decrementing LOOPCNT=0, therefore the given descriptor is actually executed
// LOOPCNT+1 times. Also one line is always unrolled, so to transfer DISP_HEIGHT lines, the loop counter
// needs to be set to DISP_HEIGHT - 2U.
#if DISP_HEIGHT < 2U
#error "DISP_HEIGHT must be at least 2"
#endif

#define _LDMA_CH_SRC_SYNCCLR_SHIFT          8U
#define _LDMA_CH_SRC_SYNCSET_SHIFT          0U

// The reference manuals of FG23, FG25 an FG28 *all* show the same order with the offset of MATCHEN being 8,
// but the SDK headers show the fields reversed on devices supporting EXTENDED descriptors.
// Keep the SYNC match-field layout consistent with the SDK descriptor type.
#if defined(_LDMA_CH_CTRL_EXTEND_MASK)
#define _LDMA_CH_DST_MATCHEN_SHIFT          0U
#define _LDMA_CH_DST_MATCHVAL_SHIFT         8U
#else
#define _LDMA_CH_DST_MATCHEN_SHIFT          8U
#define _LDMA_CH_DST_MATCHVAL_SHIFT         0U
#endif

#define GC9A01_VSYNC_PRS_BIT                (1U << GC9A01_VSYNC_PRS)
#define GC9A01_BUS_SYNC_PRS_BIT             (1U << GC9A01_BUS_SYNC_PRS)

#define _LDMA_CH_SRC_SYNCCLR_BIT            (1U << _LDMA_CH_SRC_SYNCCLR_SHIFT)
#define _LDMA_CH_SRC_SYNCSET_BIT            (1U << _LDMA_CH_SRC_SYNCSET_SHIFT)
#define _LDMA_CH_DST_MATCHEN_BIT            (1U << _LDMA_CH_DST_MATCHEN_SHIFT)
#define _LDMA_CH_DST_MATCHVAL_BIT           (1U << _LDMA_CH_DST_MATCHVAL_SHIFT)
#define _LDMA_CH_DST_MATCHEQ_BIT            (_LDMA_CH_DST_MATCHEN_BIT | _LDMA_CH_DST_MATCHVAL_BIT)

#define DMA_CHANNEL_NONE                    0xFFFFFFFFU
#define DMA_DESCRIPTOR_SIZE                 16U
#define MINUS_DMA_DESCRIPTOR_SIZE           0xFFFFFFF0U

#define GC9A01_IDLE_DATA                    0xCCU

typedef struct __attribute__((__aligned__(4))) disp_dma_descriptor {
  volatile uint32_t ctrl;   ///< LDMA_CHx_CTRL
  volatile uint32_t src;    ///< LDMA_CHx_SRC
  volatile uint32_t dst;    ///< LDMA_CHx_DST
  volatile uint32_t link;   ///< LDMA_CHx_LINK
} disp_dma_descriptor_t;

#define GC9A01_DMA_SYNC_CONTROL             (LDMA_CH_CTRL_DSTINC_NONE | LDMA_CH_CTRL_SRCINC_NONE | LDMA_CH_CTRL_IGNORESREQ | LDMA_CH_CTRL_REQMODE_ALL | LDMA_CH_CTRL_STRUCTREQ | LDMA_CH_CTRL_STRUCTTYPE_SYNCHRONIZE)
#define GC9A01_DMA_WRITE_REGISTER           (LDMA_CH_CTRL_DSTINC_NONE | LDMA_CH_CTRL_SRCINC_NONE | LDMA_CH_CTRL_IGNORESREQ | LDMA_CH_CTRL_REQMODE_ALL | LDMA_CH_CTRL_STRUCTREQ | LDMA_CH_CTRL_STRUCTTYPE_WRITE)

#define GC9A01_DMA_LINK_NEXT                (LDMA_CH_LINK_LINK | LDMA_CH_LINK_LINKMODE_RELATIVE | DMA_DESCRIPTOR_SIZE)
#define GC9A01_DMA_LINK_SELF                (LDMA_CH_LINK_LINK | LDMA_CH_LINK_LINKMODE_RELATIVE)
#define GC9A01_DMA_LINK_PREV                (LDMA_CH_LINK_LINK | LDMA_CH_LINK_LINKMODE_RELATIVE | MINUS_DMA_DESCRIPTOR_SIZE)
#define GC9A01_DMA_LOOP_SELF_AND_STOP       (LDMA_CH_LINK_LINKMODE_RELATIVE)
#define GC9A01_DMA_LOOP_SELF_AND_CONT       (LDMA_CH_LINK_LINK | LDMA_CH_LINK_LINKMODE_RELATIVE)
#define GC9A01_DMA_LOOP_BACK_AND_STOP(n)    (LDMA_CH_LINK_LINKMODE_RELATIVE | (MINUS_DMA_DESCRIPTOR_SIZE * (n)))
#define GC9A01_DMA_LOOP_BACK_AND_CONT(n)    (LDMA_CH_LINK_LINK | LDMA_CH_LINK_LINKMODE_RELATIVE | (MINUS_DMA_DESCRIPTOR_SIZE * (n)))
#define GC9A01_DMA_LINK_ADDR(n)             (LDMA_CH_LINK_LINK | LDMA_CH_LINK_LINKMODE_ABSOLUTE | (uint32_t)(n))

#define GC9A01_DMA_LINK_NONE                (0U)

#define GC9A01_CLEAR_BUS_SYNC(linkreg)                      \
  {                                                         \
    .ctrl = GC9A01_DMA_SYNC_CONTROL,                        \
    .src = _LDMA_CH_SRC_SYNCCLR_BIT << GC9A01_BUS_SYNC_PRS, \
      .dst = 0U,                                            \
      .link = (linkreg),                                    \
  }

#define GC9A01_CLEAR_VSYNC(linkreg)                      \
  {                                                      \
    .ctrl = GC9A01_DMA_SYNC_CONTROL,                     \
    .src = _LDMA_CH_SRC_SYNCCLR_BIT << GC9A01_VSYNC_PRS, \
      .dst = 0U,                                         \
      .link = (linkreg),                                 \
  }

// Unfortunately set clear/set happens before wait, so atomic wait-and-clear is not possible.

#define GC9A01_WAIT_BUS_SYNC(linkreg)                       \
  {                                                         \
    .ctrl = GC9A01_DMA_SYNC_CONTROL,                        \
    .src = 0U,                                              \
    .dst = _LDMA_CH_DST_MATCHEQ_BIT << GC9A01_BUS_SYNC_PRS, \
      .link = (linkreg),                                    \
  }

#define GC9A01_WAIT_VSYNC(linkreg)                       \
  {                                                      \
    .ctrl = GC9A01_DMA_SYNC_CONTROL,                     \
    .src = 0U,                                           \
    .dst = _LDMA_CH_DST_MATCHEQ_BIT << GC9A01_VSYNC_PRS, \
      .link = (linkreg),                                 \
  }

#define GC9A01_ENABLE_CHIP_SELECT(linkreg)                \
  {                                                       \
    .ctrl = GC9A01_DMA_WRITE_REGISTER,                    \
    .src = 1U << DISP_CS_PIN,                             \
      .dst = (uint32_t)&(GPIO->P_CLR[DISP_CS_PORT].DOUT), \
      .link = (linkreg),                                  \
  }

#define GC9A01_DISABLE_CHIP_SELECT(linkreg)               \
  {                                                       \
    .ctrl = GC9A01_DMA_WRITE_REGISTER,                    \
    .src = 1U << DISP_CS_PIN,                             \
      .dst = (uint32_t)&(GPIO->P_SET[DISP_CS_PORT].DOUT), \
      .link = (linkreg),                                  \
  }

#define GC9A01_ENTER_COMMAND_MODE(linkreg)                \
  {                                                       \
    .ctrl = GC9A01_DMA_WRITE_REGISTER,                    \
    .src = 1U << DISP_RS_PIN,                             \
      .dst = (uint32_t)&(GPIO->P_CLR[DISP_RS_PORT].DOUT), \
      .link = (linkreg),                                  \
  }

#define GC9A01_ENTER_DATA_MODE(linkreg)                   \
  {                                                       \
    .ctrl = GC9A01_DMA_WRITE_REGISTER,                    \
    .src = 1U << DISP_RS_PIN,                             \
      .dst = (uint32_t)&(GPIO->P_SET[DISP_RS_PORT].DOUT), \
      .link = (linkreg),                                  \
  }

#if GC9A01_HAS_BACKLIGHT && defined(DISP_BACKLIGHT_PORT) && defined(DISP_BACKLIGHT_PIN)
#define GC9A01_HAS_BACKLIGHT_POWER          1U
#else
#define GC9A01_HAS_BACKLIGHT_POWER          0U
#endif

static unsigned int disp_channel = DMA_CHANNEL_NONE;
static unsigned int disp_clone_channel = DMA_CHANNEL_NONE;

static const sl_gpio_t gpio_disp_cs = {
  .port = DISP_CS_PORT,
  .pin = DISP_CS_PIN,
};

static const sl_gpio_t gpio_disp_rs = {
  .port = DISP_RS_PORT,
  .pin = DISP_RS_PIN,
};

static const sl_gpio_t gpio_disp_te = {
  .port = DISP_VSYNC_PORT,
  .pin = DISP_VSYNC_PIN,
};

static const sl_gpio_t gpio_disp_sda = {
  .port = DISP_SDA_PORT,
  .pin = DISP_SDA_PIN,
};

static const sl_gpio_t gpio_disp_scl = {
  .port = DISP_SCL_PORT,
  .pin = DISP_SCL_PIN,
};

static const sl_gpio_t gpio_disp_reset = {
  .port = DISP_RESET_PORT,
  .pin = DISP_RESET_PIN,
};

// The rail is externally pulled down to ground and wired through a FET.
static const sl_gpio_t gpio_disp_power = {
  .port = LCD_PWR_PORT,
  .pin = LCD_PWR_PIN,
};

// The rail is externally pulled down to ground and wired through a FET.
#if GC9A01_HAS_BACKLIGHT_POWER
static const sl_gpio_t gpio_disp_backlight = {
  .port = DISP_BACKLIGHT_PORT,
  .pin = DISP_BACKLIGHT_PIN,
};
#endif

static const sl_hal_prs_async_channel_init_t prs_disp_vsync = {
  .channel = GC9A01_VSYNC_PRS,
  .logic = SL_HAL_PRS_LOGIC_A,
  .producer_signal = PRS_ASYNC_CH_CTRL_SOURCESEL_GPIO | (GC9A01_VSYNC_EXTI << 0U),
  .consumer_event = SL_HAL_PRS_CONSUMER_NONE,
};

static const sl_hal_prs_async_channel_init_t prs_disp_bus_sync = {
  .channel = GC9A01_BUS_SYNC_PRS,
  .logic = SL_HAL_PRS_LOGIC_A,
  .producer_signal = GC9A01_TXC,
  .consumer_event = SL_HAL_PRS_CONSUMER_NONE,
};

static EUSART_TypeDef *disp_eusart_dev = NULL;
static disp_buffer_done_cb_t gc9a01_buffer_done_callback = NULL;
#if DISP_VSYNC_PERIODIC
static disp_vsync_cb_t gc9a01_vsync_callback = NULL;
#endif
static disp_clone_done_cb_t gc9a01_clone_done_callback = NULL;

// Both width and heigh are even, so their product is divisible by 4,
// so no matter the pixel format, if the first buffer is aligned to 4 bytes,
// all buffers will be aligned to 4 bytes.
__ALIGNED(4) static uint8_t hw_buffers[DISP_HW_BUFFERS][DISP_WIDTH * DISP_HEIGHT * 2U];

#if DISP_VSYNC_PERIODIC
#define UPDATE_COMPLETE_LINK                GC9A01_DMA_LINK_VSYNC_ONLY
#else
#define UPDATE_COMPLETE_LINK                GC9A01_DMA_LINK_PREV
#endif

static atomic_uint next_update = ATOMIC_VAR_INIT(UPDATE_COMPLETE_LINK);

static _Atomic(void *) completed_buffer = ATOMIC_VAR_INIT(NULL);
static bool update_machine_running = false;

#if GC9A01_HAS_BACKLIGHT
#define GC9A01_DISPLAY_CTRL_DEFAULT         (GC9A01_DISPLAY_CTRL_BRIGHTNESS_ON | GC9A01_DISPLAY_CTRL_BACKLIGHT_ON)
static uint8_t display_brightness = 0U;
#else
#define GC9A01_DISPLAY_CTRL_DEFAULT         0U
#endif

static bool dimming_state = false;
static uint8_t reg_display_ctrl = GC9A01_DISPLAY_CTRL_DEFAULT;

static disp_rotation_t disp_rotation = DISP_ROTATION_0;
static bool disp_flipped_horizontal = false;
static bool disp_flipped_vertical = false;
static uint8_t reg_memory_access = GC9A01_WIRING_MEMORY_ACCESS;
static bool reg_memory_access_valid = false;

static uint16_t tearing_position = 8U; // default tearing position to Gate 1 by default (to be updated after testing)

#define GC9A01_MEMORY_ACCESS_ORIENTATION_MASK \
  (GC9A01_CONTROL_FLIP_VERTICAL | GC9A01_CONTROL_FLIP_HORIZONTAL | GC9A01_CONTROL_SWAP_ROW_COLUMN)

static bool disp_rotation_is_valid(disp_rotation_t rotation)
{
  switch (rotation) {
    case DISP_ROTATION_0:
    case DISP_ROTATION_90:
    case DISP_ROTATION_180:
    case DISP_ROTATION_270:
      return true;
    default:
      return false;
  }
}

static uint8_t disp_rotation_to_memory_access(disp_rotation_t rotation)
{
  switch (rotation) {
    case DISP_ROTATION_90:
      return GC9A01_CONTROL_ROTATE_90;
    case DISP_ROTATION_180:
      return GC9A01_CONTROL_ROTATE_180;
    case DISP_ROTATION_270:
      return GC9A01_CONTROL_ROTATE_270;
    default:
      return GC9A01_CONTROL_ROTATE_0;
  }
}

static bool gc9a01_resolve_memory_access(disp_rotation_t rotation,
                                         bool flip_horizontal,
                                         bool flip_vertical,
                                         uint8_t *memory_access)
{
  if (!disp_rotation_is_valid(rotation)
      || !disp_rotation_is_valid(DISP_PHYSICAL_ROTATION)
      || !memory_access) {
    return false;
  }

  disp_rotation_t physical_rotation = (disp_rotation_t)(((unsigned int)rotation + (unsigned int)DISP_PHYSICAL_ROTATION) & 0x3U);
  uint8_t orientation_memory_access = disp_rotation_to_memory_access(physical_rotation);

  orientation_memory_access ^= (GC9A01_WIRING_MEMORY_ACCESS & GC9A01_MEMORY_ACCESS_ORIENTATION_MASK);

  if (flip_horizontal) {
    orientation_memory_access ^= GC9A01_CONTROL_FLIP_HORIZONTAL;
  }

  if (flip_vertical) {
    orientation_memory_access ^= GC9A01_CONTROL_FLIP_VERTICAL;
  }

  *memory_access = (uint8_t)((reg_memory_access & ~GC9A01_MEMORY_ACCESS_ORIENTATION_MASK) | orientation_memory_access);

  return true;
}

static bool gc9a01_write_memory_access(uint8_t memory_access, bool *applied)
{
  bool ret;
  bool update_was_running;

  if (applied) {
    *applied = false;
  }

  if (reg_memory_access_valid && (memory_access == reg_memory_access)) {
    if (applied) {
      *applied = true;
    }

    return true;
  }

  update_was_running = update_machine_running;

  // The scan engine leaves the bus in streaming data mode, so temporarily stop it
  // to return to 8-bit command mode before touching controller registers.
  if (update_was_running && !gc9a01_disable_update()) {
    return false;
  }

  ret = gc9a01_write_command(GC9A01_MEMORY_ACCESS_CONTROL(memory_access));
  if (ret) {
    reg_memory_access = memory_access;
    reg_memory_access_valid = true;

    if (applied) {
      *applied = true;
    }
  }

  if (update_was_running && !gc9a01_enable_update()) {
    ret = false;
  }

  return ret;
}

static bool gc9a01_set_orientation_state(disp_rotation_t rotation,
                                         bool flip_horizontal,
                                         bool flip_vertical)
{
  bool applied;
  uint8_t memory_access;
  bool ret;

  if (!gc9a01_resolve_memory_access(rotation, flip_horizontal, flip_vertical, &memory_access)) {
    return false;
  }

  ret = gc9a01_write_memory_access(memory_access, &applied);
  if (applied) {
    disp_rotation = rotation;
    disp_flipped_horizontal = flip_horizontal;
    disp_flipped_vertical = flip_vertical;
  }

  return ret;
}

unsigned int disp_get_frame_buffer_count(void)
{
  return DISP_HW_BUFFERS;
}

bool disp_get_frame_buffer(unsigned int index, void **buffer)
{
  if (index >= DISP_HW_BUFFERS) {
    return false;
  }

  *buffer = hw_buffers[index];
  return true;
}

unsigned int disp_get_frame_buffer_size(void)
{
  return sizeof(hw_buffers[0U]);
}

bool disp_get_rotation(disp_rotation_t *rotation)
{
  if (!disp_eusart_dev || !rotation) {
    return false;
  }

  *rotation = disp_rotation;
  return true;
}

bool disp_set_rotation(disp_rotation_t rotation)
{
  if (!disp_eusart_dev) {
    return false;
  }

  return gc9a01_set_orientation_state(rotation,
                                      disp_flipped_horizontal,
                                      disp_flipped_vertical);
}

bool disp_flip_horizontal(void)
{
  if (!disp_eusart_dev) {
    return false;
  }

  return gc9a01_set_orientation_state(disp_rotation,
                                      !disp_flipped_horizontal,
                                      disp_flipped_vertical);
}

bool disp_flip_vertical(void)
{
  return gc9a01_set_orientation_state(disp_rotation,
                                      disp_flipped_horizontal,
                                      !disp_flipped_vertical);
}

bool disp_get_horizontal_flip(bool *state)
{
  if (!disp_eusart_dev || !state) {
    return false;
  }

  *state = disp_flipped_horizontal;
  return true;
}

bool disp_get_vertical_flip(bool *state)
{
  if (!disp_eusart_dev || !state) {
    return false;
  }

  *state = disp_flipped_vertical;
  return true;
}

bool disp_get_tearing_position(unsigned int *position)
{
  if (!position) {
    return false;
  }

  if (!disp_eusart_dev) {
    return false;
  }

  *position = tearing_position;
  return true;
}

bool disp_set_tearing_position(unsigned int position)
{
  bool update_was_running;
  bool ret;
  unsigned int clamped_position;

  if (!disp_eusart_dev) {
    return false;
  }

  clamped_position = position > GC9A01_TEARING_POS_MAX ? GC9A01_TEARING_POS_MAX : position;

  if (clamped_position == tearing_position) {
    return true;
  }

  update_was_running = update_machine_running;

  // The scan engine leaves the bus in streaming data mode, so temporarily stop it
  // to return to 8-bit command mode before touching controller registers.
  if (update_was_running && !gc9a01_disable_update()) {
    return false;
  }

  ret = gc9a01_write_command(GC9A01_SET_TEARING_POS(clamped_position));
  if (ret) {
    tearing_position = (uint16_t)clamped_position;
  }

  if (update_was_running && !gc9a01_enable_update()) {
    ret = false;
  }

  return ret;
}

#define GC9A01_DESC_IDX_START               0U
#define GC9A01_DESC_IDX_WAIT_VSYNC          1U
#define GC9A01_DESC_IDX_CLEAR_VSYNC         2U
#define GC9A01_DESC_IDX_VSYNC_ONLY          3U
#define GC9A01_DESC_IDX_BUFFER0             5U
#define GC9A01_DESC_IDX_BUFFER1             12U
#define GC9A01_DESC_IDX_BUFFER2             19U

#if GC9A01_BUS_UPCYCLING
#define GC9A01_TRANSFER_WIDTH               LDMA_CH_CTRL_SIZE_HALFWORD
#define GC9A01_TRANSFER_UNITS               LDMA_CH_CTRL_BLOCKSIZE_UNIT1
#define GC9A01_TRANSFER_COUNT               (DISP_WIDTH / 2U)
#else
#define GC9A01_TRANSFER_WIDTH               LDMA_CH_CTRL_SIZE_BYTE
#define GC9A01_TRANSFER_UNITS               LDMA_CH_CTRL_BLOCKSIZE_UNIT2
#define GC9A01_TRANSFER_COUNT               DISP_WIDTH
#endif

// NOLINTBEGIN(cppcoreguidelines-avoid-magic-numbers,readability-magic-numbers)
static disp_dma_descriptor_t gc9a01_update_machine[] = {
  // 0) Normally this descriptor just passes through without doing anything.
  //    The machine could be stopped cleanly by clearing the link field of this descriptor.
  //    Note that the stopping might not take effect immediately, but only after the current frame is completed.
  //    A SYNC descriptor with nothing to do (SRC=DST=0) is a perfect no-op.
  [GC9A01_DESC_IDX_START] = {
    .ctrl = GC9A01_DMA_SYNC_CONTROL,
    .src = 0U,
    .dst = 0U,
    .link = GC9A01_DMA_LINK_NEXT,
  },
  // 1) Start by waiting for the VSYNC and clearing it, so that on looping the channel is going to block when there is nothing to do.
  //    The LINK field is updated by the buffer switch to break the loop. It points to a descriptor chain that is updating from
  //    either the first buffer or the second buffer.
  [GC9A01_DESC_IDX_WAIT_VSYNC] = GC9A01_WAIT_VSYNC(GC9A01_DMA_LINK_NEXT),
  [GC9A01_DESC_IDX_CLEAR_VSYNC] = GC9A01_CLEAR_VSYNC(UPDATE_COMPLETE_LINK),
  // 2c) Update the buffer pointer (the link field of the VSYNC clear descriptor) from next_update
  [GC9A01_DESC_IDX_VSYNC_ONLY] = {
    .ctrl = LDMA_CH_CTRL_DSTMODE_ABSOLUTE | LDMA_CH_CTRL_SRCMODE_ABSOLUTE | LDMA_CH_CTRL_DSTINC_NONE | LDMA_CH_CTRL_SIZE_WORD | LDMA_CH_CTRL_SRCINC_NONE | LDMA_CH_CTRL_IGNORESREQ | LDMA_CH_CTRL_REQMODE_ALL
            | LDMA_CH_CTRL_BLOCKSIZE_UNIT1 | LDMA_CH_CTRL_STRUCTREQ | LDMA_CH_CTRL_STRUCTTYPE_TRANSFER | 0U,
    .src = (uint32_t)&next_update,
    .dst = (uint32_t)&(gc9a01_update_machine[GC9A01_DESC_IDX_CLEAR_VSYNC].link),
    .link = GC9A01_DMA_LINK_NEXT,
  },
  // 3c) Clear next_update to block updating the same frame over again, call the completion callback and start again.
  //     If disp_update() is called right before this, it has already updated the link field directly.
  //     If disp_update() is called right after this, it will set a new value to next_update after updating the link field.
  //     The next copy above is going to refresh the link field from next_update, causing the next frame to be repeated,
  //     unless a new frame is submitted.
  [GC9A01_DESC_IDX_VSYNC_ONLY + 1U] = {
    .ctrl = GC9A01_DMA_WRITE_REGISTER | LDMA_CH_CTRL_DONEIEN,
    .src = UPDATE_COMPLETE_LINK,
    .dst = (uint32_t)&next_update,
    .link = GC9A01_DMA_LOOP_BACK_AND_CONT(GC9A01_DESC_IDX_VSYNC_ONLY + 1U),
  },
  // Okay, the next descriptor is the first one of the chain that is updating from the first buffer.
  // 2a) Set the loop counter to the number of lines to transfer
  [GC9A01_DESC_IDX_BUFFER0] = {
    .ctrl = GC9A01_DMA_WRITE_REGISTER,
    .src = DISP_HEIGHT - 2U, // the first line is always unrolled, the loop counter has implicit +1, so the loop counter is the height minus two
    .dst = 0U, // address of the LDMA_CHx_LOOP register, to be patched in by the init function in runtime
    .link = GC9A01_DMA_LINK_NEXT,
  },
  // 3a) Clear the bus sync signal
  [GC9A01_DESC_IDX_BUFFER0 + 1U] = GC9A01_CLEAR_BUS_SYNC(GC9A01_DMA_LINK_NEXT),
  // 4a) Unroll the first line, setting the absolute source address
  [GC9A01_DESC_IDX_BUFFER0 + 2U] = {
    .ctrl = LDMA_CH_CTRL_DSTMODE_ABSOLUTE | LDMA_CH_CTRL_SRCMODE_ABSOLUTE | LDMA_CH_CTRL_DSTINC_NONE | GC9A01_TRANSFER_WIDTH | LDMA_CH_CTRL_SRCINC_ONE | LDMA_CH_CTRL_IGNORESREQ | LDMA_CH_CTRL_REQMODE_BLOCK
            | GC9A01_TRANSFER_UNITS | LDMA_CH_CTRL_STRUCTTYPE_TRANSFER | (((GC9A01_TRANSFER_COUNT * 2U) - 1U) << _LDMA_CH_CTRL_XFERCNT_SHIFT),
    .src = (uint32_t)&(hw_buffers[0U][0U]),
    .dst = 0U, // patched in by the init function in runtime to &(disp_eusart_dev->TXDATA)
    .link = GC9A01_DMA_LINK_NEXT,
  },
  // 5a) Copy the rest of the lines in relative source addressing mode in a loop
  [GC9A01_DESC_IDX_BUFFER0 + 3U] = {
    .ctrl = LDMA_CH_CTRL_DSTMODE_RELATIVE | LDMA_CH_CTRL_SRCMODE_RELATIVE | LDMA_CH_CTRL_DSTINC_NONE | GC9A01_TRANSFER_WIDTH | LDMA_CH_CTRL_SRCINC_ONE | LDMA_CH_CTRL_IGNORESREQ | LDMA_CH_CTRL_REQMODE_BLOCK
            | GC9A01_TRANSFER_UNITS | LDMA_CH_CTRL_STRUCTTYPE_TRANSFER | (((GC9A01_TRANSFER_COUNT * 2U) - 1U) << _LDMA_CH_CTRL_XFERCNT_SHIFT) | LDMA_CH_CTRL_DECLOOPCNT,
    .src = 0U, // continue right after the last increment
    .dst = 0U, // use the same FIFO
    .link = GC9A01_DMA_LOOP_SELF_AND_CONT,
  },
  // 6a) Update the buffer pointer (the link field of the VSYNC clear descriptor) from next_update
  [GC9A01_DESC_IDX_BUFFER0 + 4U] = {
    .ctrl = LDMA_CH_CTRL_DSTMODE_ABSOLUTE | LDMA_CH_CTRL_SRCMODE_ABSOLUTE | LDMA_CH_CTRL_DSTINC_NONE | LDMA_CH_CTRL_SIZE_WORD | LDMA_CH_CTRL_SRCINC_NONE | LDMA_CH_CTRL_IGNORESREQ | LDMA_CH_CTRL_REQMODE_ALL
            | LDMA_CH_CTRL_BLOCKSIZE_UNIT1 | LDMA_CH_CTRL_STRUCTREQ | LDMA_CH_CTRL_STRUCTTYPE_TRANSFER | 0U,
    .src = (uint32_t)&next_update,
    .dst = (uint32_t)&(gc9a01_update_machine[GC9A01_DESC_IDX_CLEAR_VSYNC].link),
    .link = GC9A01_DMA_LINK_NEXT,
  },
  // 7a) Clear next_update to block updating the same frame over again.
  //     If disp_update() is called right before this, it has already updated the link field directly.
  //     If disp_update() is called right after this, it will set a new value to next_update after updating the link field.
  //     The next copy above is going to refresh the link field from next_update, causing the next frame to be repeated,
  //     unless a new frame is submitted.
  [GC9A01_DESC_IDX_BUFFER0 + 5U] = {
    .ctrl = GC9A01_DMA_WRITE_REGISTER,
    .src = UPDATE_COMPLETE_LINK,
    .dst = (uint32_t)&next_update,
    .link = GC9A01_DMA_LINK_NEXT,
  },
  // 8a) Call the completion callback, but indicate the completed buffer before, and then start again.
  [GC9A01_DESC_IDX_BUFFER0 + 6U] = {
    .ctrl = GC9A01_DMA_WRITE_REGISTER | LDMA_CH_CTRL_DONEIEN,
    .src = (uint32_t)&(hw_buffers[0U][0U]),
    .dst = (uint32_t)&completed_buffer,
    .link = GC9A01_DMA_LOOP_BACK_AND_CONT(GC9A01_DESC_IDX_BUFFER0 + 6U),
  },
#if DISP_HW_BUFFERS >= 2U
  // The next descriptor is the first one of the chain that is updating from the second buffer.
  // 2b) Set the loop counter to the number of lines to transfer
  [GC9A01_DESC_IDX_BUFFER1] = {
    .ctrl = GC9A01_DMA_WRITE_REGISTER,
    .src = DISP_HEIGHT - 2U, // the first line is always unrolled, the loop counter has implicit +1, so the loop counter is the height minus two
    .dst = 0U, // address of the LDMA_CHx_LOOP register, to be patched in by the init function in runtime
    .link = GC9A01_DMA_LINK_NEXT,
  },
  // 3b) Clear the bus sync signal
  [GC9A01_DESC_IDX_BUFFER1 + 1U] = GC9A01_CLEAR_BUS_SYNC(GC9A01_DMA_LINK_NEXT),
  // 4b) Unroll the first line, setting the absolute source address
  [GC9A01_DESC_IDX_BUFFER1 + 2U] = {
    .ctrl = LDMA_CH_CTRL_DSTMODE_ABSOLUTE | LDMA_CH_CTRL_SRCMODE_ABSOLUTE | LDMA_CH_CTRL_DSTINC_NONE | GC9A01_TRANSFER_WIDTH | LDMA_CH_CTRL_SRCINC_ONE | LDMA_CH_CTRL_IGNORESREQ | LDMA_CH_CTRL_REQMODE_BLOCK
            | GC9A01_TRANSFER_UNITS | LDMA_CH_CTRL_STRUCTTYPE_TRANSFER | (((GC9A01_TRANSFER_COUNT * 2U) - 1U) << _LDMA_CH_CTRL_XFERCNT_SHIFT),
    .src = (uint32_t)&(hw_buffers[1U][0U]),
    .dst = 0U, // patched in by the init function in runtime to &(disp_eusart_dev->TXDATA)
    .link = GC9A01_DMA_LINK_NEXT,
  },
  // 5b) Copy the rest of the lines in relative source addressing mode in a loop
  [GC9A01_DESC_IDX_BUFFER1 + 3U] = {
    .ctrl = LDMA_CH_CTRL_DSTMODE_RELATIVE | LDMA_CH_CTRL_SRCMODE_RELATIVE | LDMA_CH_CTRL_DSTINC_NONE | GC9A01_TRANSFER_WIDTH | LDMA_CH_CTRL_SRCINC_ONE | LDMA_CH_CTRL_IGNORESREQ | LDMA_CH_CTRL_REQMODE_BLOCK
            | GC9A01_TRANSFER_UNITS | LDMA_CH_CTRL_STRUCTTYPE_TRANSFER | (((GC9A01_TRANSFER_COUNT * 2U) - 1U) << _LDMA_CH_CTRL_XFERCNT_SHIFT) | LDMA_CH_CTRL_DECLOOPCNT,
    .src = 0U, // continue right after the last increment
    .dst = 0U, // use the same FIFO
    .link = GC9A01_DMA_LOOP_SELF_AND_CONT,
  },
  // 6b) Update the buffer pointer (the link field of the VSYNC clear descriptor) from next_update
  [GC9A01_DESC_IDX_BUFFER1 + 4U] = {
    .ctrl = LDMA_CH_CTRL_DSTMODE_ABSOLUTE | LDMA_CH_CTRL_SRCMODE_ABSOLUTE | LDMA_CH_CTRL_DSTINC_NONE | LDMA_CH_CTRL_SIZE_WORD | LDMA_CH_CTRL_SRCINC_NONE | LDMA_CH_CTRL_IGNORESREQ | LDMA_CH_CTRL_REQMODE_ALL
            | LDMA_CH_CTRL_BLOCKSIZE_UNIT1 | LDMA_CH_CTRL_STRUCTREQ | LDMA_CH_CTRL_STRUCTTYPE_TRANSFER | 0U,
    .src = (uint32_t)&next_update,
    .dst = (uint32_t)&(gc9a01_update_machine[GC9A01_DESC_IDX_CLEAR_VSYNC].link),
    .link = GC9A01_DMA_LINK_NEXT,
  },
  // 7b) Clear next_update to block updating the same frame over again.
  //     If disp_update() is called right before this, it has already updated the link field directly.
  //     If disp_update() is called right after this, it will set a new value to next_update after updating the link field.
  //     The next copy above is going to refresh the link field from next_update, causing the next frame to be repeated,
  //     unless a new frame is submitted.
  [GC9A01_DESC_IDX_BUFFER1 + 5U] = {
    .ctrl = GC9A01_DMA_WRITE_REGISTER,
    .src = UPDATE_COMPLETE_LINK,
    .dst = (uint32_t)&next_update,
    .link = GC9A01_DMA_LINK_NEXT,
  },
  // 8b) Call the completion callback, but indicate the completed buffer before, and then start again.
  [GC9A01_DESC_IDX_BUFFER1 + 6U] = {
    .ctrl = GC9A01_DMA_WRITE_REGISTER | LDMA_CH_CTRL_DONEIEN,
    .src = (uint32_t)&(hw_buffers[1U][0U]),
    .dst = (uint32_t)&completed_buffer,
    .link = GC9A01_DMA_LOOP_BACK_AND_CONT(GC9A01_DESC_IDX_BUFFER1 + 6U),
  },
#endif
#if DISP_HW_BUFFERS >= 3U
  // The next descriptor is the first one of the chain that is updating from the third buffer.
  // 2c) Set the loop counter to the number of lines to transfer
  [GC9A01_DESC_IDX_BUFFER2] = {
    .ctrl = GC9A01_DMA_WRITE_REGISTER,
    .src = DISP_HEIGHT - 2U, // the first line is always unrolled, the loop counter has implicit +1, so the loop counter is the height minus two
    .dst = 0U, // address of the LDMA_CHx_LOOP register, to be patched in by the init function in runtime
    .link = GC9A01_DMA_LINK_NEXT,
  },
  // 3c) Clear the bus sync signal
  [GC9A01_DESC_IDX_BUFFER2 + 1U] = GC9A01_CLEAR_BUS_SYNC(GC9A01_DMA_LINK_NEXT),
  // 4c) Unroll the first line, setting the absolute source address
  [GC9A01_DESC_IDX_BUFFER2 + 2U] = {
    .ctrl = LDMA_CH_CTRL_DSTMODE_ABSOLUTE | LDMA_CH_CTRL_SRCMODE_ABSOLUTE | LDMA_CH_CTRL_DSTINC_NONE | GC9A01_TRANSFER_WIDTH | LDMA_CH_CTRL_SRCINC_ONE | LDMA_CH_CTRL_IGNORESREQ | LDMA_CH_CTRL_REQMODE_BLOCK
            | GC9A01_TRANSFER_UNITS | LDMA_CH_CTRL_STRUCTTYPE_TRANSFER | (((GC9A01_TRANSFER_COUNT * 2U) - 1U) << _LDMA_CH_CTRL_XFERCNT_SHIFT),
    .src = (uint32_t)&(hw_buffers[2U][0U]),
    .dst = 0U, // patched in by the init function in runtime to &(disp_eusart_dev->TXDATA)
    .link = GC9A01_DMA_LINK_NEXT,
  },
  // 5c) Copy the rest of the lines in relative source addressing mode in a loop
  [GC9A01_DESC_IDX_BUFFER2 + 3U] = {
    .ctrl = LDMA_CH_CTRL_DSTMODE_RELATIVE | LDMA_CH_CTRL_SRCMODE_RELATIVE | LDMA_CH_CTRL_DSTINC_NONE | GC9A01_TRANSFER_WIDTH | LDMA_CH_CTRL_SRCINC_ONE | LDMA_CH_CTRL_IGNORESREQ | LDMA_CH_CTRL_REQMODE_BLOCK
            | GC9A01_TRANSFER_UNITS | LDMA_CH_CTRL_STRUCTTYPE_TRANSFER | (((GC9A01_TRANSFER_COUNT * 2U) - 1U) << _LDMA_CH_CTRL_XFERCNT_SHIFT) | LDMA_CH_CTRL_DECLOOPCNT,
    .src = 0U, // continue right after the last increment
    .dst = 0U, // use the same FIFO
    .link = GC9A01_DMA_LOOP_SELF_AND_CONT,
  },
  // 6c) Update the buffer pointer (the link field of the VSYNC clear descriptor) from next_update
  [GC9A01_DESC_IDX_BUFFER2 + 4U] = {
    .ctrl = LDMA_CH_CTRL_DSTMODE_ABSOLUTE | LDMA_CH_CTRL_SRCMODE_ABSOLUTE | LDMA_CH_CTRL_DSTINC_NONE | LDMA_CH_CTRL_SIZE_WORD | LDMA_CH_CTRL_SRCINC_NONE | LDMA_CH_CTRL_IGNORESREQ | LDMA_CH_CTRL_REQMODE_ALL
            | LDMA_CH_CTRL_BLOCKSIZE_UNIT1 | LDMA_CH_CTRL_STRUCTREQ | LDMA_CH_CTRL_STRUCTTYPE_TRANSFER | 0U,
    .src = (uint32_t)&next_update,
    .dst = (uint32_t)&(gc9a01_update_machine[GC9A01_DESC_IDX_CLEAR_VSYNC].link),
    .link = GC9A01_DMA_LINK_NEXT,
  },
  // 7c) Clear next_update to block updating the same frame over again.
  //     If disp_update() is called right before this, it has already updated the link field directly.
  //     If disp_update() is called right after this, it will set a new value to next_update after updating the link field.
  //     The next copy above is going to refresh the link field from next_update, causing the next frame to be repeated,
  //     unless a new frame is submitted.
  [GC9A01_DESC_IDX_BUFFER2 + 5U] = {
    .ctrl = GC9A01_DMA_WRITE_REGISTER,
    .src = UPDATE_COMPLETE_LINK,
    .dst = (uint32_t)&next_update,
    .link = GC9A01_DMA_LINK_NEXT,
  },
  // 8c) Call the completion callback, but indicate the completed buffer before, and then start again.
  [GC9A01_DESC_IDX_BUFFER2 + 6U] = {
    .ctrl = GC9A01_DMA_WRITE_REGISTER | LDMA_CH_CTRL_DONEIEN,
    .src = (uint32_t)&(hw_buffers[2U][0U]),
    .dst = (uint32_t)&completed_buffer,
    .link = GC9A01_DMA_LOOP_BACK_AND_CONT(GC9A01_DESC_IDX_BUFFER2 + 6U),
  },
#endif
};
// NOLINTEND(cppcoreguidelines-avoid-magic-numbers,readability-magic-numbers)

#define DISP_CLONE_ABSOLUTE_CTRL(units, width)                                                                       \
  (LDMA_CH_CTRL_DSTMODE_ABSOLUTE | LDMA_CH_CTRL_SRCMODE_ABSOLUTE | LDMA_CH_CTRL_DSTINC_ONE | LDMA_CH_CTRL_SRCINC_ONE \
   | (units) | LDMA_CH_CTRL_IGNORESREQ | LDMA_CH_CTRL_REQMODE_BLOCK | LDMA_CH_CTRL_BLOCKSIZE_UNIT4                   \
   | LDMA_CH_CTRL_STRUCTTYPE_TRANSFER | (((width) - 1U) << _LDMA_CH_CTRL_XFERCNT_SHIFT))

#define DISP_CLONE_RELATIVE_CTRL(units, width)                                                                       \
  (LDMA_CH_CTRL_DSTMODE_RELATIVE | LDMA_CH_CTRL_SRCMODE_RELATIVE | LDMA_CH_CTRL_DSTINC_ONE | LDMA_CH_CTRL_SRCINC_ONE \
   | (units) | LDMA_CH_CTRL_IGNORESREQ | LDMA_CH_CTRL_REQMODE_BLOCK | LDMA_CH_CTRL_BLOCKSIZE_UNIT4                   \
   | LDMA_CH_CTRL_STRUCTTYPE_TRANSFER | (((width) - 1U) << _LDMA_CH_CTRL_XFERCNT_SHIFT) | LDMA_CH_CTRL_DECLOOPCNT)

static disp_dma_descriptor_t disp_clone_machine[] = {
  // The LOOP register is assumed to be set by disp_clone()
  // 1) Unroll the first line, setting the absolute addresses
  [0U] = {
    // The dimensions are arbitrary, so the copy can only be implemented in pixel units,
    // unless alignment requirements are met.
    // However, assuming that the frequency of doing clones is low compared to the other
    // users of LDMA (SPI is rate limited, audio samples are low data high frequency)
    // and the expected throughput is high, it might worth always combining many units
    // into a single grant.
    // The SPI FIFO is refilled at the same bus rate, and the two would race for resources
    // if running simultaneously, but the SPI outputs 1 bit/clock, while the copy moves
    // 16 or 32 bits/clock, capable of doing much more transfers without blocking the scanning.
    .ctrl = 0U, // patched in runtime by DISP_CLONE_ABSOLUTE_CTRL(region width)
    .src = 0U, // patched in runtime by the source address
    .dst = 0U, // patched in runtime by the destination address
    .link = 0U, // patched in runtime
  },
  // 2) Copy the rest of the lines in relative source addressing mode in a loop
  [1U] = {
    .ctrl = 0U, // patched in runtime by DISP_CLONE_RELATIVE_CTRL(region width)
    .src = 0U, // patched in runtime by the source displacement (display width - region width)
    .dst = 0U, // patched in runtime by the destination displacement (display width - region width)
    .link = GC9A01_DMA_LOOP_SELF_AND_CONT,
  },
  // 3) Call the completion callback
  [2U] = {
    .ctrl = GC9A01_DMA_WRITE_REGISTER | LDMA_CH_CTRL_DONEIEN,
    .src = GC9A01_DMA_LINK_NONE,
    .dst = (uint32_t)&(disp_clone_machine[0U].link),
    .link = GC9A01_DMA_LINK_NONE,
  }
};

#define GC9A01_DMA_LINK_START               (LDMA_CH_LINK_LINK | LDMA_CH_LINK_LINKMODE_ABSOLUTE | (uint32_t)&gc9a01_update_machine[GC9A01_DESC_IDX_START])
#define GC9A01_DMA_LINK_VSYNC_ONLY          (LDMA_CH_LINK_LINK | LDMA_CH_LINK_LINKMODE_ABSOLUTE | (uint32_t)&gc9a01_update_machine[GC9A01_DESC_IDX_VSYNC_ONLY])
#define GC9A01_DMA_LINK_BUFFER0             (LDMA_CH_LINK_LINK | LDMA_CH_LINK_LINKMODE_ABSOLUTE | (uint32_t)&gc9a01_update_machine[GC9A01_DESC_IDX_BUFFER0])
#if DISP_HW_BUFFERS >= 2U
#define GC9A01_DMA_LINK_BUFFER1             (LDMA_CH_LINK_LINK | LDMA_CH_LINK_LINKMODE_ABSOLUTE | (uint32_t)&gc9a01_update_machine[GC9A01_DESC_IDX_BUFFER1])
#endif
#if DISP_HW_BUFFERS >= 3U
#define GC9A01_DMA_LINK_BUFFER2             (LDMA_CH_LINK_LINK | LDMA_CH_LINK_LINKMODE_ABSOLUTE | (uint32_t)&gc9a01_update_machine[GC9A01_DESC_IDX_BUFFER2])
#endif

static void gc9a01_set_power(bool on)
{
  if (on) {
#if DISP_POWER_ACTIVE_LEVEL == 0U
    sl_hal_gpio_clear_pin(&gpio_disp_power);
#else
    sl_hal_gpio_set_pin(&gpio_disp_power);
#endif
    sl_hal_gpio_set_pin_mode(&gpio_disp_power, SL_GPIO_MODE_PUSH_PULL,
                             DISP_POWER_ACTIVE_LEVEL);
  } else {
#if DISP_POWER_ACTIVE_LEVEL == 0U
    sl_hal_gpio_set_pin(&gpio_disp_power);
#else
    sl_hal_gpio_clear_pin(&gpio_disp_power);
#endif
    sl_hal_gpio_set_pin_mode(&gpio_disp_power, SL_GPIO_MODE_PUSH_PULL,
                             DISP_POWER_ACTIVE_LEVEL == 0U);
  }

  sl_udelay_wait(GC9A01_RESET_TIME_US);
}

bool disp_update(const void *buffer)
{
  uint32_t next_update_link;
  CORE_DECLARE_IRQ_STATE;

  if (!disp_eusart_dev) {
    return false;
  }

  if (buffer == &hw_buffers[0U]) {
    next_update_link = GC9A01_DMA_LINK_BUFFER0;
  }
#if DISP_HW_BUFFERS >= 2U
  else if (buffer == &hw_buffers[1U]) {
    next_update_link = GC9A01_DMA_LINK_BUFFER1;
  }
#endif
#if DISP_HW_BUFFERS >= 3U
  else if (buffer == &hw_buffers[2U]) {
    next_update_link = GC9A01_DMA_LINK_BUFFER2;
  }
#endif
  else {
    return false;
  }

  // This function is asynchronous to the DMA update machine, so there is a race condition,
  // and there is a second race condition regarding the VSYNC completion interrupt, which is
  // asynchronous both to this function and to the DMA update machine.
  // To resolve this:
  // - the DMA update machine is momentarily stopped, to resolve the race condition between
  //   the DMA update machine and the VSYNC completion interrupt (as the latter is triggered
  //   by the last instruction of the DMA update machine)
  // - next_update is set, which might happen right before or right after the update machine
  //   has copied (or is copying) next_update to the link field of the VSYNC clear descriptor.
  // - if the update of next_update happens in time, that's fine, the latest frame is going
  //   to be displayed
  // - if the update of next_update happens too late, it might be just ignored if happening
  //   after the VSYNC completion interrupt, or might be cleared by the completion handling
  //   itself.
  // - to resolve this race condition, the correct buffer is explicitly set too by
  //   overwriting the link field of the VSYNC clear descriptor.
  // Actually there is one more race condition: if the rendering of the next frame has just
  // been started, it was already too late to update the buffer pointer, and the latest frame
  // is going to be displayed 1 VSYNC too late (unless it gets updated by a new call to this
  // function). To resolve this, the update could be forced by restarting the machine, but
  // then it would be meaningless and could be removed altogether, and tearing might happen
  // as a side effect.

  uint32_t chan_mask = (1U << disp_channel);

  if (update_machine_running) {
    __CORE_ENTER_CRITICAL();
    LDMA->CHDIS = chan_mask;
    __DSB();
    while ((LDMA->CHSTATUS & chan_mask) != 0) {
      // polling
    }

    __atomic_store(&next_update, next_update_link, memory_order_seq_cst);
    gc9a01_update_machine[GC9A01_DESC_IDX_CLEAR_VSYNC].link = next_update_link;
    __DSB();

    LDMA->CHEN = chan_mask;
    __DSB();
    __CORE_EXIT_CRITICAL();
  } else {
    __atomic_store(&next_update, next_update_link, memory_order_seq_cst);
  }

  return true;
}

bool disp_get_dimming(bool *state)
{
  if (!disp_eusart_dev || !state) {
    return false;
  }

  *state = dimming_state;
  return true;
}

bool disp_set_dimming(bool on)
{
  bool ret;
  bool update_was_running;

  if (!disp_eusart_dev) {
    return false;
  }

  if (on == dimming_state) {
    return true;
  }

  update_was_running = update_machine_running;

  // The scan engine leaves the bus in streaming data mode, so temporarily stop it
  // to return to 8-bit command mode before touching controller registers.
  if (update_was_running && !gc9a01_disable_update()) {
    return false;
  }

  if (on) {
    reg_display_ctrl = (uint8_t)(reg_display_ctrl | GC9A01_DISPLAY_CTRL_DIMMING_ON);
  } else {
    reg_display_ctrl = (uint8_t)(reg_display_ctrl & ~GC9A01_DISPLAY_CTRL_DIMMING_ON);
  }

  ret = gc9a01_write_command(GC9A01_WRITE_DISPLAY_CTRL(reg_display_ctrl));
  if (ret) {
    dimming_state = on;
  }

  if (update_was_running && !gc9a01_enable_update()) {
    ret = false;
  }

  return ret;
}

#if GC9A01_HAS_BACKLIGHT
bool disp_get_brightness(unsigned int *brightness)
{
  if (!disp_eusart_dev || !brightness) {
    return false;
  }

  *brightness = display_brightness;
  return true;
}
#endif

#if GC9A01_HAS_BACKLIGHT
bool disp_set_brightness(unsigned int brightness)
{
  bool update_was_running;
  bool ret;
  uint8_t clamped_brightness;

  if (!disp_eusart_dev) {
    return false;
  }

  clamped_brightness = brightness > UINT8_MAX ? UINT8_MAX : (uint8_t)brightness;

  if (clamped_brightness == display_brightness) {
    return true;
  }

  update_was_running = update_machine_running;

  // The scan engine leaves the bus in streaming data mode, so temporarily stop it
  // to return to 8-bit command mode before touching controller registers.
  if (update_was_running && !gc9a01_disable_update()) {
    return false;
  }

  ret = gc9a01_write_command(GC9A01_WRITE_DISPLAY_BRIGHTNESS(clamped_brightness));
  if (ret) {
#if GC9A01_HAS_BACKLIGHT_POWER
    if (display_brightness == 0U) {
      // Just turning on, enable backlight power.
#if DISP_BACKLIGHT_ACTIVE_LEVEL
      sl_hal_gpio_set_pin(&gpio_disp_backlight);
#else
      sl_hal_gpio_clear_pin(&gpio_disp_backlight);
#endif
    } else if (clamped_brightness == 0U) {
      // just turning off, disable backlight power.
#if DISP_BACKLIGHT_ACTIVE_LEVEL
      sl_hal_gpio_clear_pin(&gpio_disp_backlight);
#else
      sl_hal_gpio_set_pin(&gpio_disp_backlight);
#endif
    }
#endif

    display_brightness = clamped_brightness;
  }

  if (update_was_running && !gc9a01_enable_update()) {
    ret = false;
  }

  return ret;
}
#endif

bool disp_clone(uint8_t *to, const uint8_t *from, unsigned int sw, unsigned int sh,
                unsigned int sx, unsigned int sy, unsigned int width, unsigned int height)
{
  uintptr_t aligncheck = (uintptr_t)to | (uintptr_t)from;

  if (!disp_eusart_dev || !to || !from || aligncheck & 1U || sx > sw || width > (sw - sx) || sy > sh || height > (sh - sy)) {
    return false;
  }

  if (width == 0U || height == 0U || to == from) {
    return true;
  }

  uint32_t chan_mask = (1U << disp_clone_channel);

  // Return immediately if the channel is busy
  if (LDMA->CHSTATUS & chan_mask) {
    return false;
  }

  LDMA->CH_CLR[disp_clone_channel].CFG = LDMA_CH_CFG_SRCINCSIGN | LDMA_CH_CFG_DSTINCSIGN;
  __DSB();

  unsigned int start_offset = ((sy * sw) + sx) * 2U;
  uintptr_t src_start = (uintptr_t)from + start_offset;
  uintptr_t dst_start = (uintptr_t)to + start_offset;
  unsigned int displacement = (sw - width) * 2U;
  unsigned int units = LDMA_CH_CTRL_SIZE_HALFWORD;

  if ((width & 1U) == 0U
      && (dst_start & 3U) == 0U
      && (src_start & 3U) == 0U
      && (height == 1U || (sw & 1U) == 0U)) {
    units = LDMA_CH_CTRL_SIZE_WORD;
    width /= 2U;
  }

  disp_dma_descriptor_t *desc = &disp_clone_machine[0U];

  desc->src = (uint32_t)src_start;
  desc->dst = (uint32_t)dst_start;
  if (height >= 2U) {
    LDMA->CH[disp_clone_channel].LOOP = height - 2U;
    desc->ctrl = DISP_CLONE_ABSOLUTE_CTRL(units, width);
    desc->link = GC9A01_DMA_LINK_NEXT;
    desc++;

    // No DONEIEN here, it is set in the final dummy descriptor
    desc->ctrl = DISP_CLONE_RELATIVE_CTRL(units, width);
    desc->src = (uint32_t)displacement;
    desc->dst = (uint32_t)displacement;
    desc->link = GC9A01_DMA_LOOP_SELF_AND_CONT;
  } else {
    desc->ctrl = DISP_CLONE_ABSOLUTE_CTRL(units, width) | LDMA_CH_CTRL_DONEIEN;
    desc->link = GC9A01_DMA_LINK_NONE;
  }

  LDMA->CH[disp_clone_channel].LINK = GC9A01_DMA_LINK_ADDR(&disp_clone_machine[0U]);
  __DSB();
  LDMA->LINKLOAD = chan_mask;
  __DSB();

  return true;
}

bool disp_render(uint8_t *to, const uint8_t *image, unsigned int dw, unsigned int dh,
                 unsigned int dx, unsigned int dy, unsigned int width, unsigned int height)
{
  uintptr_t aligncheck = (uintptr_t)to | (uintptr_t)image;
  unsigned int temp, cw, ch;

  if (!disp_eusart_dev || !to || !image || aligncheck & 1U) {
    return false;
  }

  // The image is rendered off-screen
  if (dx >= dw || dy >= dh) {
    return true;
  }

  temp = dw - dx;
  cw = width < temp ? width : temp;

  temp = dh - dy;
  ch = height < temp ? height : temp;

  if (cw == 0U || ch == 0U) {
    return true;
  }

  uint32_t chan_mask = (1U << disp_clone_channel);

  // Return immediately if the channel is busy
  if (LDMA->CHSTATUS & chan_mask) {
    return false;
  }

  LDMA->CH_CLR[disp_clone_channel].CFG = LDMA_CH_CFG_SRCINCSIGN | LDMA_CH_CFG_DSTINCSIGN;
  __DSB();

  uintptr_t dst_start = (uintptr_t)to + (((dy * dw) + dx) * 2U);
  unsigned int src_displacement = (width - cw) * 2U;
  unsigned int dst_displacement = (dw - cw) * 2U;
  unsigned int units = LDMA_CH_CTRL_SIZE_HALFWORD;

  if ((cw & 1U) == 0U
      && (dst_start & 3U) == 0U
      && ((uintptr_t)image & 3U) == 0U
      && (ch == 1U || ((dw & 1U) == 0U && (width & 1U) == 0U))) {
    units = LDMA_CH_CTRL_SIZE_WORD;
    cw /= 2U;
  }

  disp_dma_descriptor_t *desc = &disp_clone_machine[0U];

  desc->src = (uint32_t)image;
  desc->dst = (uint32_t)dst_start;
  if (ch >= 2U) {
    LDMA->CH[disp_clone_channel].LOOP = ch - 2U;
    desc->ctrl = DISP_CLONE_ABSOLUTE_CTRL(units, cw);
    desc->link = GC9A01_DMA_LINK_NEXT;
    desc++;

    // No DONEIEN here, it is set in the final dummy descriptor
    desc->ctrl = DISP_CLONE_RELATIVE_CTRL(units, cw);
    desc->src = (uint32_t)src_displacement;
    desc->dst = (uint32_t)dst_displacement;
    desc->link = GC9A01_DMA_LOOP_SELF_AND_CONT;
  } else {
    desc->ctrl = DISP_CLONE_ABSOLUTE_CTRL(units, cw) | LDMA_CH_CTRL_DONEIEN;
    desc->link = GC9A01_DMA_LINK_NONE;
  }

  LDMA->CH[disp_clone_channel].LINK = GC9A01_DMA_LINK_ADDR(&disp_clone_machine[0U]);
  __DSB();
  LDMA->LINKLOAD = chan_mask;
  __DSB();

  return true;
}

bool disp_copy(uint8_t *to, const uint8_t *from, unsigned int sw, unsigned int sh,
               unsigned int sx, unsigned int sy, unsigned int dw, unsigned int dh,
               unsigned int dx, unsigned int dy, unsigned int width, unsigned int height)
{
  unsigned int temp, cw, ch;

  if (!disp_eusart_dev || !to || !from || (uintptr_t)to & 1U || (uintptr_t)from & 1U) {
    return false;
  }

  // The source or destination is off-screen
  if (sx >= sw || sy >= sh || dx >= dw || dy >= dh) {
    return true;
  }

  // No-op copy
  if (to == from && dx == sx && dy == sy) {
    return true;
  }

  temp = sw - sx;
  cw = width < temp ? width : temp;
  temp = dw - dx;
  cw = cw < temp ? cw : temp;

  temp = sh - sy;
  ch = height < temp ? height : temp;
  temp = dh - dy;
  ch = ch < temp ? ch : temp;

  if (cw == 0U || ch == 0U) {
    return true;
  }

  uint32_t chan_mask = (1U << disp_clone_channel);

  // Return immediately if the channel is busy
  if (LDMA->CHSTATUS & chan_mask) {
    return false;
  }

  uintptr_t src_start, dst_start, src_word_start, dst_word_start;
  unsigned int src_displacement = (sw - cw) * 2U;
  unsigned int dst_displacement = (dw - cw) * 2U;
  unsigned int units = LDMA_CH_CTRL_SIZE_HALFWORD;

  if (to != from || dy < sy || (dy == sy && dx < sx)) {
    // Copy-forward mode
    LDMA->CH_CLR[disp_clone_channel].CFG = LDMA_CH_CFG_SRCINCSIGN | LDMA_CH_CFG_DSTINCSIGN;
    __DSB();

    // Position of the upper left pixel
    src_word_start = src_start = (uintptr_t)from + (((sy * sw) + sx) * 2U);
    dst_word_start = dst_start = (uintptr_t)to + (((dy * dw) + dx) * 2U);
  } else {
    // Copy-backward mode
    LDMA->CH_SET[disp_clone_channel].CFG = LDMA_CH_CFG_SRCINCSIGN | LDMA_CH_CFG_DSTINCSIGN;
    __DSB();

    // Position of the lower right pixel
    src_start = (uintptr_t)from + ((((sy + ch - 1U) * sw) + sx + cw - 1U) * 2U);
    dst_start = (uintptr_t)to + ((((dy + ch - 1U) * dw) + dx + cw - 1U) * 2U);
    src_word_start = src_start - 2U;
    dst_word_start = dst_start - 2U;
  }

  if ((cw & 1U) == 0U
      && (dst_word_start & 3U) == 0U
      && (src_word_start & 3U) == 0U
      && (ch == 1U || ((dw & 1U) == 0U && (sw & 1U) == 0U))) {
    units = LDMA_CH_CTRL_SIZE_WORD;
    cw /= 2U;
    src_start = src_word_start;
    dst_start = dst_word_start;
  }

  disp_dma_descriptor_t *desc = &disp_clone_machine[0U];

  desc->src = (uint32_t)src_start;
  desc->dst = (uint32_t)dst_start;
  if (ch >= 2U) {
    LDMA->CH[disp_clone_channel].LOOP = ch - 2U;
    desc->ctrl = DISP_CLONE_ABSOLUTE_CTRL(units, cw);
    desc->link = GC9A01_DMA_LINK_NEXT;
    desc++;

    // No DONEIEN here, it is set in the final dummy descriptor
    desc->ctrl = DISP_CLONE_RELATIVE_CTRL(units, cw);
    desc->src = (uint32_t)src_displacement;
    desc->dst = (uint32_t)dst_displacement;
    desc->link = GC9A01_DMA_LOOP_SELF_AND_CONT;
  } else {
    desc->ctrl = DISP_CLONE_ABSOLUTE_CTRL(units, cw) | LDMA_CH_CTRL_DONEIEN;
    desc->link = GC9A01_DMA_LINK_NONE;
  }

  LDMA->CH[disp_clone_channel].LINK = GC9A01_DMA_LINK_ADDR(&disp_clone_machine[0U]);
  __DSB();
  LDMA->LINKLOAD = chan_mask;
  __DSB();

  return true;
}

void disp_set_buffer_done_callback(disp_buffer_done_cb_t callback)
{
  gc9a01_buffer_done_callback = callback;
}

#if DISP_VSYNC_PERIODIC
void disp_set_vsync_callback(disp_vsync_cb_t callback)
{
  gc9a01_vsync_callback = callback;
}
#endif

void disp_set_clone_done_callback(disp_clone_done_cb_t callback)
{
  gc9a01_clone_done_callback = callback;
}

__STATIC_INLINE void gc9a01_clear_tx_complete(void)
{
  LDMA->SYNCSWCLR = GC9A01_BUS_SYNC_PRS_BIT;
  __DSB();
}

__STATIC_INLINE void gc9a01_wait_tx_complete(void)
{
  while ((LDMA->SYNCSTATUS & GC9A01_BUS_SYNC_PRS_BIT) == 0U) {
    // Wait for transmit complete.
  }
}

bool gc9a01_write_command(uint8_t command, unsigned int data_length, const uint8_t data[data_length])
{
  if ((data != NULL) != (data_length != 0U)) {
    return false;
  }

  if (!disp_eusart_dev) {
    return false;
  }

  // Enter command mode.
  sl_hal_gpio_clear_pin(&gpio_disp_rs);
  // Select the display.
  sl_hal_gpio_clear_pin(&gpio_disp_cs);

  // Send the command.
  gc9a01_clear_tx_complete();
  sl_hal_eusart_tx(disp_eusart_dev, command);
  gc9a01_wait_tx_complete();

  if (data_length) {
    // Enter data mode.
    sl_hal_gpio_set_pin(&gpio_disp_rs);

    // Send the data.
    gc9a01_clear_tx_complete();
    for (unsigned int i = 0; i < data_length; i++) {
      sl_hal_eusart_tx(disp_eusart_dev, data[i]);
    }
    gc9a01_wait_tx_complete();

    // TODO: other places with completion->RS transition seem to work without this,
    // but reducing the NOP count here breaks the driver. However it seems to work
    // at lower bus frequencies.
    __NOP(); __NOP(); __NOP(); __NOP(); __NOP();

    // Leave data mode.
    sl_hal_gpio_clear_pin(&gpio_disp_rs);
  }

  // Deselect the display.
  sl_hal_gpio_set_pin(&gpio_disp_cs);

  return true;
}

static void gc9a01_write_start_command(void)
{
  // Enter command mode.
  sl_hal_gpio_clear_pin(&gpio_disp_rs);
  // Select the display.
  sl_hal_gpio_clear_pin(&gpio_disp_cs);

  // Send the command.
  gc9a01_clear_tx_complete();
  sl_hal_eusart_tx(disp_eusart_dev, GC9A01_CMD_WRITE_GRAM_START);
  gc9a01_wait_tx_complete();

  // Enter data mode.
  sl_hal_gpio_set_pin(&gpio_disp_rs);

  // Leave the controller selected in data mode.
}

bool gc9a01_clear_display(void)
{
  if (!disp_eusart_dev) {
    return false;
  }

  memset(hw_buffers, 0x00, sizeof(hw_buffers));

  gc9a01_write_start_command();

  // Send the data.
  gc9a01_clear_tx_complete();
  for (unsigned int i = 0; i < DISP_WIDTH * DISP_HEIGHT * 2U; i++) {
    sl_hal_eusart_tx(disp_eusart_dev, 0x00U);
  }
  gc9a01_wait_tx_complete();

  // Leave data mode.
  sl_hal_gpio_clear_pin(&gpio_disp_rs);

  // Deselect the display.
  sl_hal_gpio_set_pin(&gpio_disp_cs);

  return true;
}

bool gc9a01_apply_orientation(void)
{
  uint8_t memory_access;

  if (!disp_eusart_dev) {
    return false;
  }

  if (!gc9a01_resolve_memory_access(disp_rotation,
                                    disp_flipped_horizontal,
                                    disp_flipped_vertical,
                                    &memory_access)) {
    return false;
  }

  return gc9a01_write_memory_access(memory_access, NULL);
}

bool gc9a01_apply_display_ctrl(void)
{
  if (!disp_eusart_dev) {
    return false;
  }

  return gc9a01_write_command(GC9A01_WRITE_DISPLAY_CTRL(reg_display_ctrl));
}

bool gc9a01_enable_update(void)
{
  if (!disp_eusart_dev) {
    return false;
  }

  if (update_machine_running) {
    return true;
  }

  gc9a01_write_start_command();

  // The chip select is intentionally left enabled to continue the previously sent 8-bit
  // command by 16-bit-wide data. The controller keeps receiving the data in 8-bit units,
  // treating the 16-bit wide transfer as 2*8 bits. Due to the data being passed in MSB-first
  // order, the first data byte received by the controller is the MSB of the first 16-bit word,
  // and the second data byte is the LSB of the first 16-bit word, causing an implicit byte swap.
  // The transition is done at a byte boundary, and during it the clock is verified to be stable
  // at idle level (high), so the sync between the MCU peripheral and the display controller is
  // maintained.

#if GC9A01_BUS_UPCYCLING
  // Disable the peripheral
  sl_hal_eusart_disable_tx(disp_eusart_dev);
  sl_hal_eusart_clear_tx(disp_eusart_dev);
  sl_hal_eusart_disable(disp_eusart_dev);
  sl_hal_eusart_wait_ready(disp_eusart_dev);

  // Reconfigure to 16-bit data width
  disp_eusart_dev->FRAMECFG_CLR = _EUSART_FRAMECFG_DATABITS_MASK;
  disp_eusart_dev->FRAMECFG_SET = EUSART_FRAMECFG_DATABITS_SIXTEEN;
  disp_eusart_dev->CFG1_CLR = _EUSART_CFG1_RXFIW_MASK | _EUSART_CFG1_TXFIW_MASK;
  // Copying 1*16 bits at a time, so no need to wait for room for more than 1 frame
  disp_eusart_dev->CFG1_SET = EUSART_CFG1_RXFIW_ONEFRAME | EUSART_CFG1_TXFIW_ONEFRAME;

  // Enable the peripheral
  sl_hal_eusart_enable(disp_eusart_dev);
  sl_hal_eusart_enable_tx(disp_eusart_dev);
#endif

  // The controller is still selected in data mode, the DMA can continuously spew out the frames.

  uint32_t chan_mask = (1U << disp_channel);

  gc9a01_update_machine[GC9A01_DESC_IDX_START].link = GC9A01_DMA_LINK_NEXT;
  gc9a01_update_machine[GC9A01_DESC_IDX_CLEAR_VSYNC].link = __atomic_load(&next_update, memory_order_seq_cst);

  gc9a01_update_machine[GC9A01_DESC_IDX_BUFFER0].dst = (uint32_t)&(LDMA->CH[disp_channel].LOOP);
  gc9a01_update_machine[GC9A01_DESC_IDX_BUFFER0 + 2U].dst = (uint32_t)&(disp_eusart_dev->TXDATA);
#if DISP_HW_BUFFERS >= 2U
  gc9a01_update_machine[GC9A01_DESC_IDX_BUFFER1].dst = (uint32_t)&(LDMA->CH[disp_channel].LOOP);
  gc9a01_update_machine[GC9A01_DESC_IDX_BUFFER1 + 2U].dst = (uint32_t)&(disp_eusart_dev->TXDATA);
#endif
#if DISP_HW_BUFFERS >= 3U
  gc9a01_update_machine[GC9A01_DESC_IDX_BUFFER2].dst = (uint32_t)&(LDMA->CH[disp_channel].LOOP);
  gc9a01_update_machine[GC9A01_DESC_IDX_BUFFER2 + 2U].dst = (uint32_t)&(disp_eusart_dev->TXDATA);
#endif

  LDMA->CHDONE_CLR = chan_mask;
  __DSB();
  sl_hal_ldma_enable_interrupts(LDMA, chan_mask);

  // Start the update machine.
  LDMA->CH[disp_channel].LINK = GC9A01_DMA_LINK_ADDR(&gc9a01_update_machine[GC9A01_DESC_IDX_START]);
  // But make sure it starts with a fresh frame.
  LDMA->SYNCSWCLR = GC9A01_VSYNC_PRS_BIT;
  __DSB();
  LDMA->LINKLOAD = chan_mask;
  __DSB();

  update_machine_running = true;

  return true;
}

bool gc9a01_disable_update(void)
{
  if (!disp_eusart_dev) {
    return false;
  }

  if (!update_machine_running) {
    return true;
  }

  unsigned int chan_mask = (1U << disp_channel);

  // Stop the update machine.
  gc9a01_update_machine[GC9A01_DESC_IDX_START].link = GC9A01_DMA_LINK_NONE;
  __DSB();
  // Break a potential VSYNC loop.
  gc9a01_update_machine[GC9A01_DESC_IDX_CLEAR_VSYNC].link = GC9A01_DMA_LINK_START;
  __DSB();
  // Handle a potential deadlock due to a lost TE/VSYNC signal
  LDMA->SYNCSWSET = GC9A01_VSYNC_PRS_BIT;
  __DSB();

  while (LDMA->CHSTATUS & chan_mask) {
    // Wait for the update machine to stop.
  }

  // The DMA interrupts are not disabled, but nothing is transferred, so it makes no harm.

  // Wait for the last frame to be sent.
  gc9a01_wait_tx_complete();

  // Deselect the display.
  sl_hal_gpio_set_pin(&gpio_disp_cs);

  // Leave data mode.
  sl_hal_gpio_clear_pin(&gpio_disp_rs);

#if GC9A01_BUS_UPCYCLING
  // Disable the peripheral
  sl_hal_eusart_disable_tx(disp_eusart_dev);
  sl_hal_eusart_clear_tx(disp_eusart_dev);
  sl_hal_eusart_disable(disp_eusart_dev);
  sl_hal_eusart_wait_ready(disp_eusart_dev);

  // Reconfigure back to 8-bit data width
  disp_eusart_dev->FRAMECFG_CLR = _EUSART_FRAMECFG_DATABITS_MASK;
  disp_eusart_dev->FRAMECFG_SET = EUSART_FRAMECFG_DATABITS_EIGHT;
  // The FIFO watermark is kept as-is, does not change much for command mode

  // Enable the peripheral
  sl_hal_eusart_enable(disp_eusart_dev);
  sl_hal_eusart_enable_tx(disp_eusart_dev);
#endif

  update_machine_running = false;

  return true;
}

static bool gc9a01_xfer_callback(unsigned int ch, unsigned int sequenceNo, void *param)
{
  (void)ch;
  (void)sequenceNo;
  (void)param;
  const void *buffer;

  buffer = (const void *)__atomic_exchange(&completed_buffer, NULL, memory_order_seq_cst);
  if (gc9a01_buffer_done_callback && buffer) {
    gc9a01_buffer_done_callback(buffer);
  }

#if DISP_VSYNC_PERIODIC && DISP_EARLY_VSYNC_CALLBACK
  if (gc9a01_vsync_callback) {
    gc9a01_vsync_callback();
  }
#endif

  return false;
}

#if DISP_VSYNC_PERIODIC && !DISP_EARLY_VSYNC_CALLBACK
static void gc9a01_vsync_irq(uint8_t int_no, void *ctx)
{
  (void)int_no;
  (void)ctx;

  if (gc9a01_vsync_callback) {
    gc9a01_vsync_callback();
  }
}
#endif

static bool gc9a01_clone_callback(unsigned int ch, unsigned int sequenceNo, void *param)
{
  (void)ch;
  (void)sequenceNo;
  (void)param;

  if (gc9a01_clone_done_callback) {
    gc9a01_clone_done_callback();
  }

  return false;
}

bool gc9a01_reset(bool reset)
{
  if (!disp_eusart_dev) {
    return false;
  }

  if (reset) {
    sl_hal_gpio_clear_pin(&gpio_disp_reset);
  } else {
    sl_hal_gpio_set_pin(&gpio_disp_reset);
  }

  return true;
}

#if defined(_EUSART_CFG0_SYNC_MASK)
/***************************************************************************//**
 * Calculate clock divider for spi using baudrate.
 ******************************************************************************/
static uint32_t sl_hal_eusart_spi_calculate_clock_div_fixed(uint32_t ref_freq,
                                                            uint32_t baudrate)
{
  uint32_t clkdiv;
  // Prevent dividing by 0.
  EFM_ASSERT(baudrate);
  EFM_ASSERT(baudrate <= ref_freq);

  clkdiv = (ref_freq - 1U) / baudrate;

  // If the desired bit rate requires a divider larger than the Synchronous divider bitfield (CFG2_SDIV),
  // the resulting SPI master bus clock will be undefined because the result will be truncated.
  EFM_ASSERT(clkdiv <= (_EUSART_CFG2_SDIV_MASK >> _EUSART_CFG2_SDIV_SHIFT));

  return clkdiv;
}
#endif

bool gc9a01_init(void)
{
  EUSART_TypeDef *dev;

  if (disp_eusart_dev) {
    return true;
  }

#if GC9A01_HAS_BACKLIGHT
  display_brightness = 0U;
#endif

  dimming_state = false;
  reg_display_ctrl = GC9A01_DISPLAY_CTRL_DEFAULT;
  disp_rotation = DISP_ROTATION_0;
  disp_flipped_horizontal = false;
  disp_flipped_vertical = false;
  reg_memory_access = GC9A01_WIRING_MEMORY_ACCESS;
  reg_memory_access_valid = false;
  tearing_position = 8U; // default tearing position to Gate 1 by default (to be updated after testing)

  update_machine_running = false;

  __atomic_store(&next_update, UPDATE_COMPLETE_LINK, memory_order_seq_cst);
  __atomic_store(&completed_buffer, NULL, memory_order_seq_cst);

  sl_clock_manager_enable_bus_clock(SL_BUS_CLOCK_GPIO);
  sl_clock_manager_enable_bus_clock(SL_BUS_CLOCK_PRS);

  // TODO: move this to a common place
  sl_hal_gpio_set_slew_rate_alternate(gpio_disp_sda.port, 6);
  sl_hal_gpio_set_slew_rate_alternate(gpio_disp_scl.port, 6);

  // Keep the display in reset until the start of the initialization.
  sl_hal_gpio_clear_pin(&gpio_disp_reset);
  sl_hal_gpio_set_pin_mode(&gpio_disp_reset, SL_GPIO_MODE_PUSH_PULL, false);

  gc9a01_set_power(true);

  sl_hal_gpio_set_pin_mode(&gpio_disp_cs, SL_GPIO_MODE_PUSH_PULL, true);
  sl_hal_gpio_set_pin_mode(&gpio_disp_rs, SL_GPIO_MODE_PUSH_PULL, true);
  sl_hal_gpio_set_pin_mode(&gpio_disp_te, SL_GPIO_MODE_INPUT, false);
  sl_hal_gpio_set_pin_mode(&gpio_disp_sda, SL_GPIO_MODE_PUSH_PULL_ALTERNATE, false);
  sl_hal_gpio_set_pin_mode(&gpio_disp_scl, SL_GPIO_MODE_PUSH_PULL_ALTERNATE, false);
#if GC9A01_HAS_BACKLIGHT && defined(DISP_BACKLIGHT_PORT) && defined(DISP_BACKLIGHT_PIN)
  // If the backlight power is controllable, make sure to disable it when the brightness is 0 to avoid backfeeding.
  sl_hal_gpio_set_pin_mode(&gpio_disp_backlight, SL_GPIO_MODE_PUSH_PULL, DISP_BACKLIGHT_ACTIVE_LEVEL == 0U);
#endif

  // Allocate the EXTI for the VSYNC signal.
  sl_hal_gpio_configure_external_interrupt(&gpio_disp_te, GC9A01_VSYNC_EXTI, SL_GPIO_INTERRUPT_RISING_FALLING_EDGE);

  // Allocate the PRS channel for the VSYNC signal.
  sl_hal_prs_async_init_channel(&prs_disp_vsync);

  // Set up the EUSART interface for operating as I2S.
  GPIO->EUSARTROUTE[GC9A01_EUSART_IDX].ROUTEEN = 0;

  GPIO->EUSARTROUTE[GC9A01_EUSART_IDX].TXROUTE =
    (DISP_SDA_PORT << _GPIO_EUSART_TXROUTE_PORT_SHIFT)
    | (DISP_SDA_PIN << _GPIO_EUSART_TXROUTE_PIN_SHIFT);
  GPIO->EUSARTROUTE[GC9A01_EUSART_IDX].SCLKROUTE =
    (DISP_SCL_PORT << _GPIO_EUSART_SCLKROUTE_PORT_SHIFT)
    | (DISP_SCL_PIN << _GPIO_EUSART_SCLKROUTE_PIN_SHIFT);

  GPIO->EUSARTROUTE[GC9A01_EUSART_IDX].ROUTEEN =
    GPIO_EUSART_ROUTEEN_TXPEN
    | GPIO_EUSART_ROUTEEN_SCLKPEN;

  uint32_t spi_root_freq;

  sl_device_peripheral_enable_bus_clock(GC9A01_EUSART);
  sl_device_peripheral_get_clock_frequency(GC9A01_EUSART, &spi_root_freq);

  sl_hal_eusart_spi_init_t spi = SL_HAL_EUSART_SPI_MASTER_INIT_DEFAULT_HF;
  sl_hal_eusart_spi_advanced_init_t spi_adv = SL_HAL_EUSART_SPI_ADVANCED_INIT_DEFAULT;

  spi_adv.msb_first = true;
  spi_adv.auto_cs_enable = false;
  spi_adv.auto_tx_enable = false;
  spi_adv.default_tx_data = GC9A01_IDLE_DATA; // should not happen
  spi.data_bits = EUSART_FRAMECFG_DATABITS_EIGHT;
  // Set up for copying 2*8 bits back to back, so need room for 2 frames
  // gc9a01_enable_update() is going to update this too, if required
  spi_adv.rx_fifo_watermark = SL_HAL_EUSART_FIFO_INTERRUPT_WATERMARK_FRAMES_TWO;
  spi_adv.tx_fifo_watermark = SL_HAL_EUSART_FIFO_INTERRUPT_WATERMARK_FRAMES_TWO;
  spi.master = true;
  spi.clock_mode = SL_HAL_EUSART_CLOCK_MODE_0;
  spi.clock_div = sl_hal_eusart_spi_calculate_clock_div_fixed(spi_root_freq, GC9A01_BUS_FREQ);
  spi.advanced_config = &spi_adv;

  dev = sl_device_peripheral_eusart_get_base_addr(GC9A01_EUSART);

  sl_hal_eusart_reset(dev);
  sl_hal_eusart_init_spi(dev, &spi);
  sl_hal_eusart_enable(dev);

  sl_hal_eusart_disable_interrupts(dev, _EUSART_IEN_MASK);
  sl_hal_eusart_clear_interrupts(dev, _EUSART_IF_MASK);

  Ecode_t ret;

  ret = DMADRV_Init();
  if ((ret != ECODE_EMDRV_DMADRV_OK) && (ret != ECODE_EMDRV_DMADRV_ALREADY_INITIALIZED)) {
    goto free_eusart_dev;
  }

  ret = DMADRV_AllocateChannel(&disp_channel, NULL);
  if (ret != ECODE_EMDRV_DMADRV_OK) {
    goto free_eusart_dev;
  }

  ret = DMADRV_AllocateChannel(&disp_clone_channel, NULL);
  if (ret != ECODE_EMDRV_DMADRV_OK) {
    goto free_dma_channel;
  }

  if (DMADRV_SetCallback(disp_channel, gc9a01_xfer_callback, NULL) != ECODE_EMDRV_DMADRV_OK) {
    goto free_clone_channel;
  }

  if (DMADRV_SetCallback(disp_clone_channel, gc9a01_clone_callback, NULL) != ECODE_EMDRV_DMADRV_OK) {
    goto clear_dma_callback;
  }

#if DISP_VSYNC_PERIODIC && !DISP_EARLY_VSYNC_CALLBACK
  int32_t vsync_int = (int32_t)GC9A01_VSYNC_EXTI;

  if (sl_gpio_configure_external_interrupt(&gpio_disp_te, &vsync_int, SL_GPIO_INTERRUPT_RISING_EDGE, gc9a01_vsync_irq, NULL) != SL_STATUS_OK) {
    goto clear_clone_callback;
  }
#endif

  LDMA_CH_TypeDef *channel;
  LDMAXBAR_CH_TypeDef *xbar;

  sl_hal_ldma_disable_interrupts(LDMA, (1U << disp_channel) | (1U << disp_clone_channel));

  channel = &LDMA->CH[disp_channel];
  xbar = &LDMAXBAR->CH[disp_channel];

  xbar->REQSEL = DMAREQ_GC9A01_TXFIFO;
  channel->CFG = 0U;
  channel->LOOP = 0U;
  channel->CTRL = 0U;
  channel->SRC = 0U;
  channel->DST = 0U;
  channel->LINK = 0U;

  channel = &LDMA->CH[disp_clone_channel];
  xbar = &LDMAXBAR->CH[disp_clone_channel];

  xbar->REQSEL = SL_HAL_LDMA_PERIPHERAL_SIGNAL_NONE;
  channel->CFG = 0U;
  channel->LOOP = 0U;
  channel->CTRL = 0U;
  channel->SRC = 0U;
  channel->DST = 0U;
  channel->LINK = 0U;

  LDMA->CHDONE_CLR = (1U << disp_channel) | (1U << disp_clone_channel);
  LDMA->DBGHALT_SET = (1U << disp_channel) | (1U << disp_clone_channel);
  __DSB();

  sl_hal_ldma_clear_interrupts(LDMA, (1U << disp_channel) | (1U << disp_clone_channel));
  sl_hal_ldma_enable_interrupts(LDMA, (1U << disp_clone_channel));

  // Clear the SYNC signals.
  LDMA->SYNCSWCLR = GC9A01_VSYNC_PRS_BIT | GC9A01_BUS_SYNC_PRS_BIT;
  __DSB();

  // The SPI bus' TXC signal is active high, the trigger is the rising edge.
  // Configure the clearing edge to be the falling edge
  LDMA->SYNCHWSEL_SET = GC9A01_BUS_SYNC_PRS_BIT << _LDMA_SYNCHWSEL_SYNCCLREDGE_SHIFT;
  // Configure the setting edge to be the rising edge
  LDMA->SYNCHWSEL_CLR = GC9A01_BUS_SYNC_PRS_BIT << _LDMA_SYNCHWSEL_SYNCSETEDGE_SHIFT;
  // Disable the clearing edge
  LDMA->SYNCHWEN_CLR = GC9A01_BUS_SYNC_PRS_BIT << _LDMA_SYNCHWEN_SYNCCLREN_SHIFT;
  // Enable the setting edge
  LDMA->SYNCHWEN_SET = GC9A01_BUS_SYNC_PRS_BIT << _LDMA_SYNCHWEN_SYNCSETEN_SHIFT;
  __DSB();

  // The display's VSYNC signal is a positive pulse, the trigger is the rising edge.
  // Configure the setting edge to be the rising edge
  LDMA->SYNCHWSEL_CLR = GC9A01_VSYNC_PRS_BIT << _LDMA_SYNCHWSEL_SYNCSETEDGE_SHIFT;
  // Configure the clearing edge to be the falling edge
  LDMA->SYNCHWSEL_SET = GC9A01_VSYNC_PRS_BIT << _LDMA_SYNCHWSEL_SYNCCLREDGE_SHIFT;
  // Enable both the clearing and setting edges
  LDMA->SYNCHWEN_SET = (GC9A01_VSYNC_PRS_BIT << _LDMA_SYNCHWEN_SYNCCLREN_SHIFT) | (GC9A01_VSYNC_PRS_BIT << _LDMA_SYNCHWEN_SYNCSETEN_SHIFT);
  __DSB();

  // Configure GC9A01_BUS_SYNC_PRS to the EUSART's TXC signal
  sl_hal_prs_async_init_channel(&prs_disp_bus_sync);

  // The RX side is never meant to be enabled as it is not used for the display.
  sl_hal_eusart_enable_block_rx(dev);
  sl_hal_eusart_clear_tx(dev);
  sl_hal_eusart_enable_tx(dev);

  // The display is still in reset.

  disp_eusart_dev = dev;

  return true;

#if DISP_VSYNC_PERIODIC && !DISP_EARLY_VSYNC_CALLBACK
  clear_clone_callback:
  DMADRV_SetCallback(disp_clone_channel, NULL, NULL);
#endif

  clear_dma_callback:
  DMADRV_SetCallback(disp_channel, NULL, NULL);

  free_clone_channel:
  DMADRV_FreeChannel(disp_clone_channel);
  disp_clone_channel = DMA_CHANNEL_NONE;

  free_dma_channel:
  DMADRV_FreeChannel(disp_channel);
  disp_channel = DMA_CHANNEL_NONE;

  free_eusart_dev:
  sl_hal_eusart_disable(dev);
  sl_hal_eusart_wait_ready(dev);

  sl_device_peripheral_disable_bus_clock(GC9A01_EUSART);

  GPIO->EUSARTROUTE[GC9A01_EUSART_IDX].ROUTEEN = 0;

  sl_hal_prs_async_connect_channel_producer(GC9A01_VSYNC_PRS, SL_HAL_PRS_ASYNC_NONE);

  // Reconfigure the EXTI to 0:0 as if it were not configured.
  const sl_gpio_t dummy_gpio = {
    .port = SL_GPIO_PORT_A,
    .pin = GC9A01_VSYNC_EXTI & ~_GPIO_EXTIPINSELL_EXTIPINSEL0_MASK,
  };

  sl_hal_gpio_configure_external_interrupt(&dummy_gpio, GC9A01_VSYNC_EXTI, SL_GPIO_INTERRUPT_NO_EDGE);

  sl_hal_gpio_set_pin_mode(&gpio_disp_cs, SL_GPIO_MODE_DISABLED, false);
  sl_hal_gpio_set_pin_mode(&gpio_disp_rs, SL_GPIO_MODE_DISABLED, false);
  sl_hal_gpio_set_pin_mode(&gpio_disp_te, SL_GPIO_MODE_DISABLED, false);
  sl_hal_gpio_set_pin_mode(&gpio_disp_sda, SL_GPIO_MODE_DISABLED, false);
  sl_hal_gpio_set_pin_mode(&gpio_disp_scl, SL_GPIO_MODE_DISABLED, false);
#if GC9A01_HAS_BACKLIGHT_POWER
  // If the backlight power is controllable, make sure to disable it when the brightness is 0 to avoid backfeeding.
  sl_hal_gpio_set_pin_mode(&gpio_disp_backlight, SL_GPIO_MODE_DISABLED, DISP_BACKLIGHT_ACTIVE_LEVEL == 0U);
#endif

  // Keep the display in reset.
  sl_hal_gpio_clear_pin(&gpio_disp_reset);

  gc9a01_set_power(false);

  return false;
}

bool gc9a01_deinit(void)
{
  bool ret = true;
  Ecode_t ecode;

  if (!disp_eusart_dev) {
    return true;
  }

  uint32_t chan_mask = (1U << disp_channel) | (1U << disp_clone_channel);

  sl_hal_ldma_disable_interrupts(LDMA, chan_mask);
#if DISP_VSYNC_PERIODIC && !DISP_EARLY_VSYNC_CALLBACK
  sl_hal_gpio_disable_interrupts(1U << GC9A01_VSYNC_EXTI);
#endif

  sl_hal_eusart_disable_txrx(disp_eusart_dev);
  sl_hal_eusart_clear_tx(disp_eusart_dev);
  sl_hal_eusart_clear_rx(disp_eusart_dev);
  sl_hal_eusart_disable_block_rx(disp_eusart_dev);

  LDMA->CHDIS = chan_mask;
  __DSB();
  while ((LDMA->CHSTATUS & chan_mask) != 0) {
    // polling
  }

  sl_hal_ldma_clear_interrupts(LDMA, chan_mask);

  if (DMADRV_SetCallback(disp_channel, NULL, NULL) != ECODE_EMDRV_DMADRV_OK) {
    ret = false;
  }

  if (DMADRV_SetCallback(disp_clone_channel, NULL, NULL) != ECODE_EMDRV_DMADRV_OK) {
    ret = false;
  }

  ecode = DMADRV_FreeChannel(disp_clone_channel);
  disp_clone_channel = DMA_CHANNEL_NONE;
  if (ecode != ECODE_EMDRV_DMADRV_OK) {
    ret = false;
  }

  ecode = DMADRV_FreeChannel(disp_channel);
  disp_channel = DMA_CHANNEL_NONE;
  if (ecode != ECODE_EMDRV_DMADRV_OK) {
    ret = false;
  }

  sl_hal_eusart_disable(disp_eusart_dev);
  sl_hal_eusart_wait_ready(disp_eusart_dev);

  sl_device_peripheral_disable_bus_clock(GC9A01_EUSART);

  GPIO->EUSARTROUTE[GC9A01_EUSART_IDX].ROUTEEN = 0;

  sl_hal_prs_async_connect_channel_producer(GC9A01_VSYNC_PRS, SL_HAL_PRS_ASYNC_NONE);

  // Reconfigure the EXTI to 0:0 as if it were not configured.
  const sl_gpio_t dummy_gpio = {
    .port = SL_GPIO_PORT_A,
    .pin = GC9A01_VSYNC_EXTI & ~_GPIO_EXTIPINSELL_EXTIPINSEL0_MASK,
  };

  sl_hal_gpio_configure_external_interrupt(&dummy_gpio, GC9A01_VSYNC_EXTI, SL_GPIO_INTERRUPT_NO_EDGE);

  sl_hal_gpio_clear_pin(&gpio_disp_reset);
  sl_hal_gpio_set_pin_mode(&gpio_disp_reset, SL_GPIO_MODE_PUSH_PULL, false);

  sl_hal_gpio_set_pin_mode(&gpio_disp_cs, SL_GPIO_MODE_DISABLED, false);
  sl_hal_gpio_set_pin_mode(&gpio_disp_rs, SL_GPIO_MODE_DISABLED, false);
  sl_hal_gpio_set_pin_mode(&gpio_disp_te, SL_GPIO_MODE_DISABLED, false);
  sl_hal_gpio_set_pin_mode(&gpio_disp_sda, SL_GPIO_MODE_DISABLED, false);
  sl_hal_gpio_set_pin_mode(&gpio_disp_scl, SL_GPIO_MODE_DISABLED, false);
#if GC9A01_HAS_BACKLIGHT_POWER
  // If the backlight power is controllable, make sure to disable it when the brightness is 0 to avoid backfeeding.
  sl_hal_gpio_set_pin_mode(&gpio_disp_backlight, SL_GPIO_MODE_DISABLED, DISP_BACKLIGHT_ACTIVE_LEVEL == 0U);
#endif

  gc9a01_buffer_done_callback = NULL;
#if DISP_VSYNC_PERIODIC
  gc9a01_vsync_callback = NULL;
#endif
  gc9a01_clone_done_callback = NULL;

  gc9a01_set_power(false);

  disp_eusart_dev = NULL;

  return ret;
}

#endif // BOARD_HAVE_DLCT13CDS1
