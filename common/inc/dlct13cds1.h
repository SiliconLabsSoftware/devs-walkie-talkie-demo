/***************************************************************************//**
 * @file dlct13cds1.h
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

#ifndef DLCT13CDS1__H
#define DLCT13CDS1__H

/***************************************************************************//**
 * @addtogroup dlct13cds1 DLC-T1.3CDS#1 display driver
 *
 * Board-specific implementation of the generic display interface in
 * @ref disp.h.
 *
 * This header does not declare extra runtime functions or structures. Use the
 * documented `disp_*` API for initialization, frame updates and VSYNC events.
 * @{
 ******************************************************************************/

// Additional controller orientation bits required by the panel wiring.
#define GC9A01_WIRING_MEMORY_ACCESS         (GC9A01_CONTROL_FLIP_HORIZONTAL | GC9A01_CONTROL_BGR_ORDER)

// The module does not connect the BC pin, the LEDs are powered directly
// or optionally through a FET to make it dimmable. In this case the common
// backlight driver shall be enabled to control the brightness of the LEDs
// instead.
#define GC9A01_HAS_BACKLIGHT                0U

/** @} (end addtogroup dlct13cds1) */

#endif
