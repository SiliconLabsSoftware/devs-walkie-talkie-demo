/***************************************************************************//**
 * @file volume_control.h
 * @brief Volume control interface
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

#ifndef VOLUME_CONTROL__H
#define VOLUME_CONTROL__H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/***************************************************************************//**
 * @addtogroup volume_control Volume control interface
 *
 * Contract:
 * - Call `volume_control_init()` after the active codec backend has already
 *   been initialized.
 * - `volume_control_set_volume()` and `volume_control_adjust_relative()`
 *   update only the queued target volume. Hardware codec programming happens
 *   only in `volume_control_check_adjustment()`.
 * - The module tracks both the queued target volume and the last successfully
 *   applied codec volume.
 * - `volume_control_check_adjustment()` attempts at most one codec write per
 *   pending notification. It does not busy-retry failed writes; a later
 *   `volume_control_set_volume()` or `volume_control_adjust_relative()` call
 *   creates the next apply attempt.
 * @{
 ******************************************************************************/

/***************************************************************************//**
 * @brief Initialize volume control.
 *
 * Reads the codec's current master volume state and snapshots the supported
 * range.
 *
 * @return `true` when the module is ready for use or was already initialized,
 *         `false` otherwise.
 *
 * @pre The active codec backend has already been initialized.
 *
 * @note This function is not ISR-safe.
 * @note Call from normal thread mode and serialize it against
 *   `volume_control_deinit()`.
 ******************************************************************************/
bool volume_control_init(void);

/***************************************************************************//**
 * @brief Deinitialize volume control.
 *
 * Discards any queued but not yet applied volume change.
 *
 * @return `true` when the module is deinitialized or was already inactive.
 *
 * @note This function is not ISR-safe.
 * @note Call from normal thread mode and serialize it against
 *   `volume_control_init()`.
 ******************************************************************************/
bool volume_control_deinit(void);

/***************************************************************************//**
 * @brief Check for queued volume adjustments.
 *
 * Applies the queued target volume to the codec when a pending notification is
 * present.
 *
 * Each call performs at most one codec apply attempt. If the apply succeeds,
 * `volume_control_get_volume()` starts reporting the new value. If the apply
 * fails, the last applied volume remains unchanged and the next apply attempt
 * happens only after a later `volume_control_set_volume()` call or relative
 * adjustment re-arms the pending notification.
 *
 * @pre `volume_control_init()` has completed successfully.
 *
 * @note Call this function regularly from normal thread mode.
 * @note This function performs hardware codec access and shall be serialized
 *   against any other thread-mode code that programs the codec.
 ******************************************************************************/
void volume_control_check_adjustment(void);

/***************************************************************************//**
 * @brief Get the supported master volume range.
 *
 * @param[out] min_volume_cB Minimum supported volume in cB (0.1 dB units).
 * @param[out] max_volume_cB Maximum supported volume in cB (0.1 dB units).
 *
 * @return `true` when the range is reported successfully, `false` otherwise.
 *
 * @pre `volume_control_init()` has completed successfully.
 *
 * @note Callers shall not race this function against
 *   `volume_control_init()` or `volume_control_deinit()`.
 ******************************************************************************/
bool volume_control_get_volume_range(int16_t *min_volume_cB,
                                     int16_t *max_volume_cB);

/***************************************************************************//**
 * @brief Queue a master volume change request.
 *
 * Quantizes the requested volume values to codec-supported levels and queues
 * them for later application by `volume_control_check_adjustment()`.
 *
 * @param[in] left_volume_cB Requested left-channel volume in cB (0.1 dB
 *   units).
 * @param[in] right_volume_cB Requested right-channel volume in cB (0.1 dB
 *   units).
 *
 * @return `true` when the request is accepted successfully, `false`
 *         otherwise.
 *
 * @pre `volume_control_init()` has completed successfully.
 *
 * @note This function updates only the queued target volume. It does not
 *   program the codec directly.
 * @note Callers shall not race this function against
 *   `volume_control_init()` or `volume_control_deinit()`.
 ******************************************************************************/
bool volume_control_set_volume(int16_t left_volume_cB, int16_t right_volume_cB);

/***************************************************************************//**
 * @brief Queue a relative master volume adjustment.
 *
 * Steps the queued target volume by the next codec-supported level in the
 * direction of `amount_cB` and re-arms pending synchronization if needed.
 *
 * @param[in] amount_cB Signed requested delta in cB (0.1 dB units). Positive
 *   values increase the volume, negative values decrease it, and zero leaves
 *   the target unchanged.
 *
 * @return `true` when the queued request is processed successfully, `false`
 *         otherwise.
 *
 * @pre `volume_control_init()` has completed successfully.
 *
 * @note This function does not access hardware directly.
 * @note This function is safe to call from interrupt context.
 * @note Callers shall not race this function against
 *   `volume_control_init()` or `volume_control_deinit()`.
 ******************************************************************************/
bool volume_control_adjust_relative(int16_t amount_cB);

/***************************************************************************//**
 * @brief Get the last successfully applied master volume.
 *
 * Reports the cached last successfully applied codec volume. The returned
 * values do not include queued but not-yet-applied changes.
 *
 * @param[out] left_volume_cB Last applied left-channel volume in cB (0.1 dB
 *   units).
 * @param[out] right_volume_cB Last applied right-channel volume in cB (0.1 dB
 *   units).
 *
 * @return `true` when the cached volume is reported successfully, `false`
 *         otherwise.
 *
 * @pre `volume_control_init()` has completed successfully.
 *
 * @note The returned values remain unchanged until a queued request has been
 *   applied successfully by `volume_control_check_adjustment()`.
 * @note Callers shall not race this function against
 *   `volume_control_init()` or `volume_control_deinit()`.
 ******************************************************************************/
bool volume_control_get_volume(int16_t *left_volume_cB, int16_t *right_volume_cB);

/** @} (end addtogroup volume_control) */

#ifdef __cplusplus
}
#endif

#endif
