/***************************************************************************//**
 * @file channel_buttons.c
 * @brief Optional channel button callbacks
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

#include "channel_buttons.h"

#include "channel_control.h"

void channel_buttons_up_cb(void *ctx, uint32_t when, btn_event_t event)
{
  (void)ctx;
  (void)when;

  if (event == 1U) {
    channel_control_step(1);
  }
}

void channel_buttons_down_cb(void *ctx, uint32_t when, btn_event_t event)
{
  (void)ctx;
  (void)when;

  if (event == 1U) {
    channel_control_step(-1);
  }
}
