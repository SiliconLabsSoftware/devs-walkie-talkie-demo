/***************************************************************************//**
 * @file channel_buttons.h
 * @brief Button callbacks that step the active channel.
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

#ifndef CHANNEL_BUTTONS__H
#define CHANNEL_BUTTONS__H

#include "btn.h"

#ifdef __cplusplus
extern "C" {
#endif

/***************************************************************************//**
 * @brief Handle the "channel up" button event.
 *
 * @param[in] ctx User context supplied when the callback is registered.
 * @param[in] when Timestamp supplied by the button framework.
 * @param[in] event Button event that triggered the callback.
 ******************************************************************************/
void channel_buttons_up_cb(void *ctx, uint32_t when, btn_event_t event);

/***************************************************************************//**
 * @brief Handle the "channel down" button event.
 *
 * @param[in] ctx User context supplied when the callback is registered.
 * @param[in] when Timestamp supplied by the button framework.
 * @param[in] event Button event that triggered the callback.
 ******************************************************************************/
void channel_buttons_down_cb(void *ctx, uint32_t when, btn_event_t event);

#ifdef __cplusplus
}
#endif

#endif
