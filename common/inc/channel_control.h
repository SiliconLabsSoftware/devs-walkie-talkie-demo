/***************************************************************************//**
 * @file channel_control.h
 * @brief PTT channel selection interface
 *******************************************************************************
 * # License
 * <b>Copyright 2026 Silicon Laboratories Inc. www.silabs.com</b>
 *******************************************************************************
 *
 * SPDX-License-Identifier: LicenseRef-MSLA
 *
 ******************************************************************************/

#ifndef CHANNEL_CONTROL__H
#define CHANNEL_CONTROL__H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/***************************************************************************//**
 * @brief Callback type used when the selected channel changes.
 *
 * The callback receives the effective channel index after the control state has
 * been updated or synchronized with the radio.
 *
 * @param[in] channel Zero-based channel index currently selected by the module.
 ******************************************************************************/
typedef void (*channel_control_update_hook_t)(unsigned int channel);

/***************************************************************************//**
 * @brief Return the channel currently tracked by the control state.
 *
 * @return Zero-based channel index currently stored by the module.
 ******************************************************************************/
unsigned int channel_control_get_channel(void);

/***************************************************************************//**
 * @brief Check whether a channel change is still waiting to be applied.
 *
 * @return `true` when the requested channel still needs to be pushed to the
 *         radio, `false` when the tracked state is already synchronized.
 ******************************************************************************/
bool channel_control_has_pending(void);

/***************************************************************************//**
 * @brief Move the queued channel selection by one or more steps.
 *
 * Positive values step upward, negative values step downward, and zero leaves
 * the current selection unchanged. Requests that would move past the valid
 * range are ignored.
 *
 * @param[in] amount Signed step amount to apply.
 ******************************************************************************/
void channel_control_step(int amount);

/***************************************************************************//**
 * @brief Queue an explicit channel selection.
 *
 * @param[in] channel Zero-based channel index to request.
 *
 * @return `true` when the channel is within the configured range and the
 *         request was queued, `false` otherwise.
 ******************************************************************************/
bool channel_control_set_channel(unsigned int channel);

/***************************************************************************//**
 * @brief Reset channel tracking for a new PHY or channel table.
 *
 * The module forgets any previously queued selection, clamps the valid range to
 * `0 .. channels - 1`, and returns to channel `0`.
 *
 * @param[in] channels Number of valid channels in the active PHY.
 ******************************************************************************/
void channel_control_reset(unsigned int channels);

/***************************************************************************//**
 * @brief Mark a channel as already applied by some other path.
 *
 * Use this after an immediate radio update outside `channel_control_service()`
 * so the module can resynchronize its internal state.
 *
 * @param[in] channel Zero-based channel index already applied to the radio.
 ******************************************************************************/
void channel_control_channel_applied(unsigned int channel);

/***************************************************************************//**
 * @brief Apply the queued channel change to the radio immediately.
 *
 * @return `true` when the radio already matched the requested channel or the
 *         pending change was applied successfully, `false` otherwise.
 ******************************************************************************/
bool channel_control_apply_pending(void);

/***************************************************************************//**
 * @brief Service deferred channel changes when no session is holding them back.
 *
 * @return `true` when the control state remains valid after servicing,
 *         `false` when applying the pending channel failed.
 ******************************************************************************/
bool channel_control_service(void);

/***************************************************************************//**
 * @brief Begin a session that temporarily defers automatic channel updates.
 *
 * Nested sessions are supported. The first call synchronizes any already
 * pending channel before deferring later updates.
 ******************************************************************************/
void channel_control_session_begin(void);

/***************************************************************************//**
 * @brief End one deferred-update session.
 *
 * When the last active session ends, the module immediately services any
 * pending channel change.
 ******************************************************************************/
void channel_control_session_end(void);

/***************************************************************************//**
 * @brief Install or remove a notification hook.
 *
 * The hook is called immediately with the currently tracked channel so the
 * listener can refresh its state without waiting for a later change.
 *
 * @param[in] hook Callback to install, or `NULL` to disable notifications.
 ******************************************************************************/
void channel_control_set_update_hook(channel_control_update_hook_t hook);

#ifdef __cplusplus
}
#endif

#endif
