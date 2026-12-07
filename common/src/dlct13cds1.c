/***************************************************************************//**
 * @file .c
 * @brief Display driver for the DLC-T1.3CDS#1(-OT) LCD display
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

#include "disp.h"
#include "gc9a01.h"

#include <sl_udelay.h>

#include <stddef.h>

#include "dlct13cds1_config.h"

static bool disp_inited = false;

// NOLINTBEGIN(cppcoreguidelines-avoid-magic-numbers,readability-magic-numbers)
bool disp_init(void)
{
  unsigned int tearing_position;

  if (disp_inited) {
    return true;
  }

  if (!gc9a01_init()) {
    return false;
  }

  if (!disp_get_tearing_position(&tearing_position)) {
    return false;
  }

  // gc9a01_init() keeps the display in reset, release it now
  gc9a01_reset(false);
  // make sure the controller is out of reset for at least 50ms
  sl_udelay_wait(GC9A01_INIT_TIME_US);
  // initiate a complete reset sequence
  gc9a01_reset(true);
  sl_udelay_wait(GC9A01_INIT_TIME_US);
  gc9a01_reset(false);
  sl_udelay_wait(GC9A01_INIT_TIME_US);

  // Pledge to write only valid commands to the display
  // right after init the device is assumed to be valid

  (void)gc9a01_write_command(GC9A01_INTERNAL_REGISTER_ENABLE2);
  (void)gc9a01_write_command(0xEB, GC9A01_ARG(0x14));
  (void)gc9a01_write_command(GC9A01_INTERNAL_REGISTER_ENABLE1);
  (void)gc9a01_write_command(GC9A01_INTERNAL_REGISTER_ENABLE2);
  (void)gc9a01_write_command(0xEB, GC9A01_ARG(0x14));

  (void)gc9a01_write_command(0x84, GC9A01_ARG(0x60));
  (void)gc9a01_write_command(0x85, GC9A01_ARG(0xF1));
  (void)gc9a01_write_command(0x86, GC9A01_ARG(0xFF));
  (void)gc9a01_write_command(0x87, GC9A01_ARG(0x28));
  (void)gc9a01_write_command(0x88, GC9A01_ARG(0x0A));
  (void)gc9a01_write_command(0x89, GC9A01_ARG(0x21));
  (void)gc9a01_write_command(0x8A, GC9A01_ARG(0x00));
  (void)gc9a01_write_command(0x8B, GC9A01_ARG(0x80));
  (void)gc9a01_write_command(0x8C, GC9A01_ARG(0x01));
  (void)gc9a01_write_command(0x8D, GC9A01_ARG(0x03));
  (void)gc9a01_write_command(0x8E, GC9A01_ARG(0xDF));
  (void)gc9a01_write_command(0x8F, GC9A01_ARG(0x52));
  (void)gc9a01_write_command(0xB6, GC9A01_ARG(0x00, 0x00));
  (void)gc9a01_apply_orientation();
  (void)gc9a01_write_command(GC9A01_SET_PIXEL_FORMAT(GC9A01_PIXEL_FORMAT_DBI_16BIT)); // 0x05
  (void)gc9a01_write_command(0x90, GC9A01_ARG(0x08, 0x08, 0x08, 0x08));
  (void)gc9a01_write_command(0xBD, GC9A01_ARG(0x06));
  (void)gc9a01_write_command(0xA6, GC9A01_ARG(0x74));
  (void)gc9a01_write_command(0xBF, GC9A01_ARG(0x1C));
  (void)gc9a01_write_command(0xA7, GC9A01_ARG(0x45));
  (void)gc9a01_write_command(0xA9, GC9A01_ARG(0xBB));
  (void)gc9a01_write_command(0xB8, GC9A01_ARG(0x63));
  (void)gc9a01_write_command(0xBC, GC9A01_ARG(0x00));
  (void)gc9a01_write_command(0xFF, GC9A01_ARG(0x60, 0x01, 0x04));
  (void)gc9a01_write_command(0xC0, GC9A01_ARG(0x0E));
  (void)gc9a01_write_command(0xC3, GC9A01_ARG(0x18));
  (void)gc9a01_write_command(0xC4, GC9A01_ARG(0x18));
  (void)gc9a01_write_command(0xC9, GC9A01_ARG(0x3F));
  (void)gc9a01_write_command(0xBE, GC9A01_ARG(0x11));
  (void)gc9a01_write_command(0xE1, GC9A01_ARG(0x10, 0x0E));
  (void)gc9a01_write_command(0xDF, GC9A01_ARG(0x21, 0x10, 0x02));
  (void)gc9a01_write_command(0xF0, GC9A01_ARG(0x4C, 0x10, 0x09, 0x09, 0x86, 0x32)); // set gamma1
  (void)gc9a01_write_command(0xF1, GC9A01_ARG(0x48, 0x75, 0x95, 0x2E, 0x34, 0x8F)); // set gamma2
  (void)gc9a01_write_command(0xF2, GC9A01_ARG(0x4C, 0x10, 0x09, 0x09, 0x86, 0x32)); // set gamma3
  (void)gc9a01_write_command(0xF3, GC9A01_ARG(0x48, 0x75, 0x95, 0x2E, 0x34, 0x8F)); // set gamma4
  (void)gc9a01_write_command(0xED, GC9A01_ARG(0x1B, 0x0B));
  (void)gc9a01_write_command(0xAC, GC9A01_ARG(0x47));
  (void)gc9a01_write_command(0xAE, GC9A01_ARG(0x77));
  (void)gc9a01_write_command(0xCB, GC9A01_ARG(0x02));
  (void)gc9a01_write_command(0xCD, GC9A01_ARG(0x63));
  (void)gc9a01_write_command(0x70, GC9A01_ARG(0x07, 0x07, 0x04, 0x0E, 0x0F, 0x09, 0x07, 0x08, 0x03));
  (void)gc9a01_write_command(GC9A01_FRAME_RATE(GC9A01_FRAME_RATE_INV_2COL)); // 0x34
  (void)gc9a01_write_command(0x62, GC9A01_ARG(0x18, 0x0D, 0x71, 0xED, 0x70, 0x70, 0x18, 0x0F, 0x71, 0xEF, 0x70, 0x70));
  (void)gc9a01_write_command(0x63, GC9A01_ARG(0x18, 0x11, 0x71, 0xF1, 0x70, 0x70, 0x18, 0x13, 0x71, 0xF3, 0x70, 0x70));
  (void)gc9a01_write_command(0x64, GC9A01_ARG(0x3B, 0x29, 0xF1, 0x01, 0xF1, 0x00, 0x0A));
  (void)gc9a01_write_command(0x66, GC9A01_ARG(0x3C, 0x00, 0xCD, 0x67, 0x45, 0x45, 0x10, 0x00, 0x00, 0x00));
  (void)gc9a01_write_command(0x67, GC9A01_ARG(0x00, 0x3C, 0x00, 0x00, 0x00, 0x01, 0x54, 0x10, 0x32, 0x98));

  // The default frame rate is about 91.5 Hz, bring it down to 50 Hz.
  // The horizontal front/back porch (third parameter) of 20 is supposedly the
  // default value (0x14).
  // Increasing it above 8 will shift the screen contents down, and introduce some
  // strange tilt too. Maybe this relates to the 8 virtual lines that should be
  // configured for TE to move it to the first line.
  // The vertical FRONT porch (first parameter) happens below the BOTTOM of the screen,
  // extending the number of virtual lines scanned, making the VSYNC period longer.
  (void)gc9a01_write_command(GC9A01_BLANKING_PORCH_CONTROL(218, 8, 20));

  (void)gc9a01_write_command(0x74, GC9A01_ARG(0x10, 0x69, 0x80, 0x00, 0x00, 0x4E, 0x00));
  (void)gc9a01_write_command(0x98, GC9A01_ARG(0x3E, 0x07));
  (void)gc9a01_write_command(GC9A01_INVERT_ON);
  (void)gc9a01_write_command(GC9A01_WAKEUP);
  sl_udelay_wait(GC9A01_INIT_TIME_US);

  (void)gc9a01_write_command(GC9A01_TEARING_EFFECT(GC9A01_TEARING_EFFECT_POSITIVE, 4U)); // set tearing effect to positive pulse and width of 4 lines
  (void)gc9a01_write_command(GC9A01_SET_TEARING_POS(tearing_position));
  (void)gc9a01_write_command(GC9A01_TEARING_LINE_ON(0)); // enable only the VSYNC signal for tearing detection
  (void)gc9a01_write_command(GC9A01_PARTIAL_OFF);
  (void)gc9a01_write_command(GC9A01_SET_ROW_ADDR(0U, DISP_HEIGHT - 1U));
  (void)gc9a01_write_command(GC9A01_SET_COLUMN_ADDR(0U, DISP_WIDTH - 1U));

  (void)gc9a01_clear_display();

  (void)gc9a01_write_command(GC9A01_DISPLAY_ON);
  sl_udelay_wait(GC9A01_INIT_TIME_US);

  gc9a01_write_command(GC9A01_WRITE_DISPLAY_BRIGHTNESS(0U));
  (void)gc9a01_apply_display_ctrl();

  (void)gc9a01_enable_update();

  disp_inited = true;

  return true;
}
// NOLINTEND(cppcoreguidelines-avoid-magic-numbers,readability-magic-numbers)

bool disp_deinit(void)
{
  bool ret = true;

  if (!disp_inited) {
    return true;
  }

  if (!gc9a01_deinit()) {
    ret = false;
  }

  disp_inited = false;

  return ret;
}

#endif // BOARD_HAVE_DLCT13CDS1
