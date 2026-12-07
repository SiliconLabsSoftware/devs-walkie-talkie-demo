/***************************************************************************//**
 * @file disp.h
 * @brief Generic interface for display drivers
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

#ifndef DISP__H
#define DISP__H

#include <stdbool.h>
#include <stdint.h>

#include "disp_config.h"

#if defined(__cplusplus)
extern "C" {
#endif

/***************************************************************************//**
 * @addtogroup disp Generic display interface
 * @{
 ******************************************************************************/

/***************************************************************************//**
 * @brief One past the highest logical brightness level accepted by `disp_set_brightness()`.
 ******************************************************************************/
#define DISP_MAX_BRIGHTNESS        256U

/***************************************************************************//**
 * @brief User-facing display rotation values.
 ******************************************************************************/
typedef enum disp_rotation {
  DISP_ROTATION_0 = 0,   /**< Native orientation defined by the board configuration. */
  DISP_ROTATION_90 = 1,  /**< Rotate the framebuffer view by 90 degrees clockwise. */
  DISP_ROTATION_180 = 2, /**< Rotate the framebuffer view by 180 degrees. */
  DISP_ROTATION_270 = 3, /**< Rotate the framebuffer view by 270 degrees clockwise. */
} disp_rotation_t;

/***************************************************************************//**
 * @brief Buffer done callback function type.
 *
 * The display backend calls this hook when a frame transfer has been completed
 * and the buffer is ready to be used by the application.
 *
 * @param[in] buffer Pointer to the completed buffer.
 ******************************************************************************/
typedef void (*disp_buffer_done_cb_t)(const void *buffer);

/***************************************************************************//**
 * @brief VSYNC callback function type.
 *
 * The display backend calls this hook when a VSYNC has been completed.
 *
 * @note The callback can be configured to be called right when the scanning of
 *       a new frame starts, or at the end of the current transfer (at the same
 *       time as the buffer done callback). The latter assumes that by the
 *       time the transfer is complete, the other buffer is already available,
 *       and this is going to buy frame_time - transfer_time extra time for
 *       the application to prepare the next frame, which shall be complete by
 *       the time current completed frame has been displayed.
 ******************************************************************************/
typedef void (*disp_vsync_cb_t)(void);

/***************************************************************************//**
 * @brief Clone callback function type.
 *
 * The display backend calls this hook when a clone operation initiated by
 * either one of disp_clone(), disp_render() or disp_copy() has been completed.
 ******************************************************************************/
typedef void (*disp_clone_done_cb_t)(void);

/***************************************************************************//**
 * @brief Initialize the selected display backend.
 *
 * @return `true` if the display interface is ready.
 * @return `false` if low-level initialization failed.
 ******************************************************************************/
bool disp_init(void);

/***************************************************************************//**
 * @brief Deinitialize the selected display backend.
 *
 * @return `true` if shutdown finished, or if the backend was already idle.
 * @return `false` if one or more resources could not be released.
 *
 * @note The function is not concurrency-safe, and it is up to the application
 *       to guarantee that the function is not called while any of the display
 *       operations are in progress.
 ******************************************************************************/
bool disp_deinit(void);

/***************************************************************************//**
 * @brief Queue a frame buffer for the next display update.
 *
 * @param[in] buffer Buffer handle understood by the active display backend.
 *
 * @return `true` if the buffer was accepted for the next VSYNC update.
 * @return `false` if `buffer` is invalid or the backend is not ready.
 ******************************************************************************/
bool disp_update(const void *buffer);

/***************************************************************************//**
 * @brief Set the dimming state.
 *
 * @param[in] state `true` to turn the dimming on, `false` to turn it off.
 *
 * @return `true` if the dimming setting was applied.
 * @return `false` if the backend is not ready or the setting could not be updated.
 ******************************************************************************/
bool disp_set_dimming(bool on);

/***************************************************************************//**
 * @brief Set the display brightness.
 *
 * @param[in] brightness Requested brightness level.
 *
 * @return `true` if the brightness setting was applied.
 * @return `false` if the backend is not ready or the setting could not be updated.
 *
 * @note Values outside the backend-supported range are clamped automatically.
 * @note Backends may suspend and resume background updates while applying the setting.
 ******************************************************************************/
bool disp_set_brightness(unsigned int brightness);

/***************************************************************************//**
 * @brief Get the display brightness.
 *
 * @param[out] brightness Current brightness level.
 *
 * @return `true` if the brightness was retrieved successfully.
 * @return `false` if the backend is not ready or the brightness could not be retrieved.
 ******************************************************************************/
bool disp_get_brightness(unsigned int *brightness);

/***************************************************************************//**
 * @brief Get the dimming state.
 *
 * @param[out] state Current dimming state.
 *
 * @return `true` if the dimming state was retrieved successfully.
 * @return `false` if the backend is not ready or the dimming state could not be retrieved.
 ******************************************************************************/
bool disp_get_dimming(bool *state);

/***************************************************************************//**
 * @brief Clone a region of a frame buffer to another frame buffer.
 *
 * @param[out] to Destination frame buffer.
 * @param[in] from Source frame buffer.
 * @param[in] sw Source width.
 * @param[in] sh Source height.
 * @param[in] sx Source x coordinate.
 * @param[in] sy Source y coordinate.
 * @param[in] width Source width.
 * @param[in] height Source height.
 *
 * @return `true` if the clone was started successfully.
 * @return `false` if the source or destination is invalid or the backend is not ready.
 *
 * @note to and from are assumed to represent the base address of the frame buffers.
 *
 * @note The function is not concurrency-safe, and disp_clone(), disp_render()
 *       and disp_copy() uses the same structure internally. It is up to the application
 *       to serialize the calls to these functions.
 *
 * @note The operation is asynchronous and will complete in the background.
 ******************************************************************************/
bool disp_clone(uint8_t *to, const uint8_t *from, unsigned int sw, unsigned int sh,
                unsigned int sx, unsigned int sy, unsigned int width, unsigned int height);

/***************************************************************************//**
 * @brief Render an image buffer to a frame buffer.
 *
 * @param[out] to Destination frame buffer.
 * @param[in] image Image buffer to render.
 * @param[in] dw Destination width.
 * @param[in] dh Destination height.
 * @param[in] dx Destination x coordinate.
 * @param[in] dy Destination y coordinate.
 * @param[in] width Image width.
 * @param[in] height Image height.
 *
 * @return `true` if the render was started successfully.
 * @return `false` if the source or destination is invalid or the backend is not ready.
 *
 * @note If the image does not fit starting from the destination coordinates,
 *       it will be cropped.
 *
 * @note The function is not concurrency-safe, and disp_clone(), disp_render()
 *       and disp_copy() uses the same structure internally. It is up to the application
 *       to serialize the calls to these functions.
 *
 * @note The operation is asynchronous and will complete in the background.
 ******************************************************************************/
bool disp_render(uint8_t *to, const uint8_t *image, unsigned int dw, unsigned int dh,
                 unsigned int dx, unsigned int dy, unsigned int width, unsigned int height);

/***************************************************************************//**
 * @brief Copy a region of a frame buffer to another frame buffer.
 *
 * @param[out] to Destination frame buffer.
 * @param[in] from Source frame buffer.
 * @param[in] sw Source width.
 * @param[in] sh Source height.
 * @param[in] sx Source x coordinate.
 * @param[in] sy Source y coordinate.
 * @param[in] dw Destination width.
 * @param[in] dh Destination height.
 * @param[in] dx Destination x coordinate.
 * @param[in] dy Destination y coordinate.
 * @param[in] width Region width.
 * @param[in] height Region height.
 *
 * @return `true` if the copy was started successfully.
 * @return `false` if the source or destination is invalid or the backend is not ready.
 *
 * @note to and from are assumed to represent the base address of the frame buffers.
 *
 * @note If the region does not fit starting from the source and destination coordinates,
 *       it will be cropped.
 *
 * @note The function is not concurrency-safe, and disp_clone(), disp_render()
 *       and disp_copy() uses the same structure internally. It is up to the application
 *       to serialize the calls to these functions.
 *
 * @note The operation is asynchronous and will complete in the background.
 ******************************************************************************/
bool disp_copy(uint8_t *to, const uint8_t *from, unsigned int sw, unsigned int sh,
               unsigned int sx, unsigned int sy, unsigned int dw, unsigned int dh,
               unsigned int dx, unsigned int dy, unsigned int width, unsigned int height);

/***************************************************************************//**
 * @brief Register a callback invoked on buffer completion.
 *
 * @param[in] callback Callback to invoke, or `NULL` to disable notifications.
 *
 * @note The callback runs in interrupt context.
 ******************************************************************************/
void disp_set_buffer_done_callback(disp_buffer_done_cb_t callback);

#if DISP_VSYNC_PERIODIC
/***************************************************************************//**
 * @brief Register a callback invoked on VSYNC completion.
 *
 * @param[in] callback Callback to invoke, or `NULL` to disable notifications.
 *
 * @note The callback runs in interrupt context.
 ******************************************************************************/
void disp_set_vsync_callback(disp_vsync_cb_t callback);
#endif

/***************************************************************************//**
 * @brief Register a callback invoked on clone completion.
 *
 * @param[in] callback Callback to invoke, or `NULL` to disable notifications.
 *
 * @note The callback runs in interrupt context.
 ******************************************************************************/
void disp_set_clone_done_callback(disp_clone_done_cb_t callback);

/***************************************************************************//**
 * @brief Get the number of frame buffers available.
 *
 * @return Number of frame buffers available.
 ******************************************************************************/
unsigned int disp_get_frame_buffer_count(void);

/***************************************************************************//**
 * @brief Get the address of a frame buffer.
 *
 * @param[in] index Frame buffer index to get.
 * @param[out] buffer Address of the frame buffer.
 *
 * @return `true` if the buffer was successfully retrieved.
 * @return `false` if the buffer index is invalid or the backend is not ready.
 ******************************************************************************/
bool disp_get_frame_buffer(unsigned int index, void **buffer);

/***************************************************************************//**
 * @brief Get the size of a frame buffer.
 *
 * @return Size of a frame buffer.
 ******************************************************************************/
unsigned int disp_get_frame_buffer_size(void);

/***************************************************************************//**
 * @brief Get the current rotation.
 *
 * @param[out] rotation Current rotation.
 *
 * @return `true` if the rotation was retrieved successfully.
 * @return `false` if the backend is not ready or the rotation could not be retrieved.
 ******************************************************************************/
bool disp_get_rotation(disp_rotation_t *rotation);

/***************************************************************************//**
 * @brief Set the rotation.
 *
 * @param[in] rotation New rotation.
 *
 * @return `true` if the rotation was set successfully.
 * @return `false` if the backend is not ready or the rotation could not be set.
 ******************************************************************************/
bool disp_set_rotation(disp_rotation_t rotation);

/***************************************************************************//**
 * @brief Flip the display horizontally.
 *
 * @return `true` if the display was flipped successfully.
 * @return `false` if the backend is not ready or the flip could not be performed.
 ******************************************************************************/
bool disp_flip_horizontal(void);

/***************************************************************************//**
 * @brief Flip the display vertically.
 *
 * @return `true` if the display was flipped successfully.
 * @return `false` if the backend is not ready or the flip could not be performed.
 ******************************************************************************/
bool disp_flip_vertical(void);

/***************************************************************************//**
 * @brief Get the horizontal flip state.
 *
 * @param[out] state Current horizontal flip state.
 *
 * @return `true` if the horizontal flip state was retrieved successfully.
 * @return `false` if the backend is not ready or the horizontal flip state could not be retrieved.
 ******************************************************************************/
bool disp_get_horizontal_flip(bool *state);

/***************************************************************************//**
 * @brief Get the vertical flip state.
 *
 * @param[out] state Current vertical flip state.
 *
 * @return `true` if the vertical flip state was retrieved successfully.
 * @return `false` if the backend is not ready or the vertical flip state could not be retrieved.
 ******************************************************************************/
bool disp_get_vertical_flip(bool *state);

/***************************************************************************//**
 * @brief Get the tearing position.
 *
 * @param[out] position Current tearing position.
 *
 * @return `true` if the tearing position was retrieved successfully.
 * @return `false` if the backend is not ready or the tearing position could not be retrieved.
 ******************************************************************************/
bool disp_get_tearing_position(unsigned int *position);

/***************************************************************************//**
 * @brief Set the tearing position.
 *
 * @param[in] position New tearing position.
 *
 * @return `true` if the tearing position was set successfully.
 * @return `false` if the backend is not ready or the tearing position could not be set.
 ******************************************************************************/
bool disp_set_tearing_position(unsigned int position);

/** @} (end addtogroup disp) */

#if defined(__cplusplus)
}
#endif

#endif
