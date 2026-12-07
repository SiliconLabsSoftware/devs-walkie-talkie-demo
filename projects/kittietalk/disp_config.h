/***************************************************************************//**
 * @file disp_config.h
 * @brief Framebuffer and panel settings for the display stack.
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

#ifndef DISP_CONFIG__H
#define DISP_CONFIG__H

#include "board_config.h"

/** Native panel width in pixels. */
#define DISP_WIDTH                         240U

/** Native panel height in pixels. */
#define DISP_HEIGHT                        240U

/** Number of hardware-managed frame buffers: 1, 2, or 3 depending on the desired pipeline depth. */
#define DISP_HW_BUFFERS                    1U

/** Set to 1 to drive VSYNC periodically, or 0 to keep the controller in on-demand mode. */
#define DISP_VSYNC_PERIODIC                0U

/** Panel rotation that should appear as user-facing rotation 0 degrees. */
#define DISP_PHYSICAL_ROTATION             DISP_ROTATION_180

/** Set to 1 to report VSYNC as soon as buffer submission completes, or 0 to wait for scan-out start. */
#define DISP_EARLY_VSYNC_CALLBACK          1U

/** Active level for the panel power-enable signal. */
#define DISP_POWER_ACTIVE_LEVEL            1U

/** Active level for the panel backlight-enable signal. */
#define DISP_BACKLIGHT_ACTIVE_LEVEL        1U

/** Startup backlight brightness applied after the display is powered on. */
#define DISP_DEFAULT_BRIGHTNESS            48U

#if BOARD_HAVE_DLCT13CDS1
/** Panel-specific controller settings for the fitted display module. */
#include "dlct13cds1_config.h"
#endif

#endif
