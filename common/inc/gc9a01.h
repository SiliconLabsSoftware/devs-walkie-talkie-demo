/***************************************************************************//**
 * @file gc9a01.h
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

#ifndef GC9A01__H
#define GC9A01__H

#include <stdbool.h>
#include <stdint.h>

#if defined(__cplusplus)
extern "C" {
#endif

/***************************************************************************//**
 * @addtogroup gc9a01 GC9A01 LCD controller interface
 *
 * Command constants and low-level control functions for the GC9A01 display
 * controller.
 *
 * The driver's public API is documented in @ref disp.h. All functions declared
 * here are internal to the driver and should not be called directly by application code.
 *
 * @{
 ******************************************************************************/

#define GC9A01_RESET_TIME_US                50000U
#define GC9A01_INIT_TIME_US                 120000U

/***************************************************************************//**
 * @brief Build inline command arguments for @ref gc9a01_write_command.
 *
 * @param[in] ... Command argument bytes.
 *
 * @return A `(length, pointer)` pair for `gc9a01_write_command(...)`.
 ******************************************************************************/
#define GC9A01_ARG(...)                     sizeof((const uint8_t[]){ __VA_ARGS__ }), (const uint8_t[]){__VA_ARGS__ }

/***************************************************************************//**
 * @brief Express a command with no argument bytes.
 *
 * @return A zero-length `(length, pointer)` pair for
 *         `gc9a01_write_command(...)`.
 ******************************************************************************/
#define GC9A01_NO_ARG                       0U, NULL

/* Command values are 8-bit words, MSB first, sampled on the rising edge. */
#define GC9A01_CMD_SLEEP                    0x10U
#define GC9A01_SLEEP                        GC9A01_CMD_SLEEP, GC9A01_NO_ARG

#define GC9A01_CMD_WAKEUP                   0x11U
#define GC9A01_WAKEUP                       GC9A01_CMD_WAKEUP, GC9A01_NO_ARG

#define GC9A01_CMD_PARTIAL_ON               0x12U
#define GC9A01_PARTIAL_ON                   GC9A01_CMD_PARTIAL_ON, GC9A01_NO_ARG

#define GC9A01_CMD_PARTIAL_OFF              0x13U
#define GC9A01_PARTIAL_OFF                  GC9A01_CMD_PARTIAL_OFF, GC9A01_NO_ARG

#define GC9A01_CMD_INVERT_OFF               0x20U
#define GC9A01_INVERT_OFF                   GC9A01_CMD_INVERT_OFF, GC9A01_NO_ARG

#define GC9A01_CMD_INVERT_ON                0x21U
#define GC9A01_INVERT_ON                    GC9A01_CMD_INVERT_ON, GC9A01_NO_ARG

#define GC9A01_CMD_DISPLAY_OFF              0x28U
#define GC9A01_DISPLAY_OFF                  GC9A01_CMD_DISPLAY_OFF, GC9A01_NO_ARG

#define GC9A01_CMD_DISPLAY_ON               0x29U
#define GC9A01_DISPLAY_ON                   GC9A01_CMD_DISPLAY_ON, GC9A01_NO_ARG

#define GC9A01_CMD_SET_COLUMN_ADDR          0x2AU
#define GC9A01_SET_COLUMN_ADDR(start, end)  GC9A01_CMD_SET_COLUMN_ADDR, GC9A01_ARG( \
    (((start) >> 8U) & 0xFFU), ((start) & 0xFFU),                                   \
    (((end) >> 8U) & 0xFFU), ((end) & 0xFFU)                                        \
    )

#define GC9A01_CMD_SET_ROW_ADDR             0x2BU
#define GC9A01_SET_ROW_ADDR(start, end)     GC9A01_CMD_SET_ROW_ADDR, GC9A01_ARG( \
    (((start) >> 8U) & 0xFFU), ((start) & 0xFFU),                                \
    (((end) >> 8U) & 0xFFU), ((end) & 0xFFU)                                     \
    )

#define GC9A01_CMD_WRITE_GRAM_START         0x2CU
#define GC9A01_WRITE_GRAM_START             GC9A01_CMD_WRITE_GRAM_START, GC9A01_NO_ARG

#define GC9A01_CMD_SET_PARTIAL_AREA         0x30U
#define GC9A01_SET_PARTIAL_AREA(start, end) GC9A01_CMD_SET_PARTIAL_AREA, GC9A01_ARG( \
    (((start) >> 8U) & 0xFFU), ((start) & 0xFFU),                                    \
    (((end) >> 8U) & 0xFFU), ((end) & 0xFFU)                                         \
    )

#define GC9A01_CMD_SET_SCROLL_AREA          0x33U
#define GC9A01_SET_SCROLL_AREA(top, height) GC9A01_CMD_SET_SCROLL_AREA, GC9A01_ARG( \
    (((top) >> 8U) & 0xFFU), ((top) & 0xFFU),                                       \
    (((height) >> 8U) & 0xFFU), ((height) & 0xFFU)                                  \
    )

#define GC9A01_CMD_TEARING_LINE_OFF         0x34U
#define GC9A01_TEARING_LINE_OFF             GC9A01_CMD_TEARING_LINE_OFF, GC9A01_NO_ARG

#define GC9A01_CMD_TEARING_LINE_ON          0x35U
#define GC9A01_TEARING_LINE_ON(hblank)      GC9A01_CMD_TEARING_LINE_ON, GC9A01_ARG((hblank) != 0U)

#define GC9A01_CMD_MEMORY_ACCESS_CONTROL    0x36U
#define GC9A01_MEMORY_ACCESS_CONTROL(control) GC9A01_CMD_MEMORY_ACCESS_CONTROL, GC9A01_ARG(control)
// Start from one of the base rotations below, then XOR in the extra horizontal / vertical
// flip bits when composing the final MADCTL orientation value.
#define GC9A01_CONTROL_FLIP_VERTICAL        (1U << 7U) // MY
#define GC9A01_CONTROL_FLIP_HORIZONTAL      (1U << 6U) // MX
#define GC9A01_CONTROL_SWAP_ROW_COLUMN      (1U << 5U) // MV
#define GC9A01_CONTROL_VDIR_UP              (1U << 4U)
#define GC9A01_CONTROL_BGR_ORDER            (1U << 3U)
#define GC9A01_CONTROL_HDIR_LEFT            (1U << 2U)
#define GC9A01_CONTROL_ROTATE_0             0U
#define GC9A01_CONTROL_ROTATE_90            (GC9A01_CONTROL_SWAP_ROW_COLUMN | GC9A01_CONTROL_FLIP_HORIZONTAL)
#define GC9A01_CONTROL_ROTATE_180           (GC9A01_CONTROL_FLIP_VERTICAL | GC9A01_CONTROL_FLIP_HORIZONTAL)
#define GC9A01_CONTROL_ROTATE_270           (GC9A01_CONTROL_SWAP_ROW_COLUMN | GC9A01_CONTROL_FLIP_VERTICAL)

#define GC9A01_CMD_SET_SCROLL_START         0x37U
#define GC9A01_SET_SCROLL_START(start)      GC9A01_CMD_SET_SCROLL_START, GC9A01_ARG( \
    (((start) >> 8U) & 0xFFU), ((start) & 0xFFU)                                     \
    )

#define GC9A01_CMD_IDLE_MODE_OFF            0x38U
#define GC9A01_IDLE_MODE_OFF                GC9A01_CMD_IDLE_MODE_OFF, GC9A01_NO_ARG

#define GC9A01_CMD_IDLE_MODE_ON             0x39U
#define GC9A01_IDLE_MODE_ON                 GC9A01_CMD_IDLE_MODE_ON, GC9A01_NO_ARG

#define GC9A01_CMD_SET_PIXEL_FORMAT         0x3AU
#define GC9A01_SET_PIXEL_FORMAT(format)     GC9A01_CMD_SET_PIXEL_FORMAT, GC9A01_ARG(format)
#define GC9A01_PIXEL_FORMAT_DPI_16BIT       (0x05U << 4U)
#define GC9A01_PIXEL_FORMAT_DPI_18BIT       (0x06U << 4U)
#define GC9A01_PIXEL_FORMAT_DBI_12BIT       (0x03U << 0U)
#define GC9A01_PIXEL_FORMAT_DBI_16BIT       (0x05U << 0U)
#define GC9A01_PIXEL_FORMAT_DBI_18BIT       (0x06U << 0U)

#define GC9A01_CMD_WRITE_GRAM_CONTINUE      0x3CU
#define GC9A01_WRITE_GRAM_CONTINUE          GC9A01_CMD_WRITE_GRAM_CONTINUE, GC9A01_NO_ARG

#define GC9A01_CMD_SET_TEARING_POS          0x44U
#define GC9A01_SET_TEARING_POS(sts)         GC9A01_CMD_SET_TEARING_POS, GC9A01_ARG( \
    (((sts) >> 8U) & 0xFFU), ((sts) & 0xFFU)                                        \
    )
#define GC9A01_TEARING_POS_DEFAULT          8U
#define GC9A01_TEARING_POS_MAX              511U

#define GC9A01_CMD_WRITE_DISPLAY_BRIGHTNESS 0x51U
#define GC9A01_WRITE_DISPLAY_BRIGHTNESS(brightness) GC9A01_CMD_WRITE_DISPLAY_BRIGHTNESS, GC9A01_ARG(brightness)

#define GC9A01_CMD_WRITE_DISPLAY_CTRL       0x53U
#define GC9A01_WRITE_DISPLAY_CTRL(ctrl)     GC9A01_CMD_WRITE_DISPLAY_CTRL, GC9A01_ARG(ctrl)
#define GC9A01_DISPLAY_CTRL_BRIGHTNESS_ON   (0x01U << 5U)
#define GC9A01_DISPLAY_CTRL_DIMMING_ON      (0x01U << 3U)
#define GC9A01_DISPLAY_CTRL_BACKLIGHT_ON    (0x01U << 2U)

#define GC9A01_CMD_BLANKING_PORCH_CONTROL   0xB5U
#define GC9A01_BLANKING_PORCH_CONTROL(vfp, vbp, hbp) GC9A01_CMD_BLANKING_PORCH_CONTROL, GC9A01_ARG(vfp, vbp, hbp)

#define GC9A01_CMD_TEARING_EFFECT_CONTROL   0xBAU
#define GC9A01_TEARING_EFFECT(pol, width)   GC9A01_CMD_TEARING_EFFECT_CONTROL, GC9A01_ARG(((pol) << 7U) | (((width) - 1U) & 0x7FU))
#define GC9A01_TEARING_EFFECT_POSITIVE      0U
#define GC9A01_TEARING_EFFECT_NEGATIVE      1U

#define GC9A01_CMD_INTERFACE_CONTROL        0xF6U
#define GC9A01_INTERFACE_CONTROL(control)   GC9A01_CMD_INTERFACE_CONTROL, GC9A01_ARG(control)

#define GC9A01_CMD_FRAME_RATE               0xE8U
#define GC9A01_FRAME_RATE(rate)             GC9A01_CMD_FRAME_RATE, GC9A01_ARG(rate)
#define GC9A01_FRAME_RATE_RESERVED          (1U << 2U)
#define GC9A01_FRAME_RATE_INV_1COL          ((0x00U << 4U) | GC9A01_FRAME_RATE_RESERVED)
#define GC9A01_FRAME_RATE_INV_1DOT          ((0x01U << 4U) | GC9A01_FRAME_RATE_RESERVED)
#define GC9A01_FRAME_RATE_INV_2DOT          ((0x02U << 4U) | GC9A01_FRAME_RATE_RESERVED)
#define GC9A01_FRAME_RATE_INV_2COL          ((0x03U << 4U) | GC9A01_FRAME_RATE_RESERVED)

#define GC9A01_CMD_2DATA_CONTROL            0xE9U
#define GC9A01_2DATA_CONTROL(control)       GC9A01_CMD_2DATA_CONTROL, GC9A01_ARG(control)
#define GC9A01_2DATA_ENABLE                  (0x01U << 3U)
#define GC9A01_2DATA_MODE_RGB565_PACKED_8b   (0x00U << 0U)
#define GC9A01_2DATA_MODE_RGB666_PACKED_9b   (0x01U << 0U)
#define GC9A01_2DATA_MODE_RGB666_UNPACKED_8b (0x02U << 0U)
#define GC9A01_2DATA_MODE_RGB444_PACKED_8b   (0x04U << 0U)
#define GC9A01_2DATA_MODE_RGB444_UNPACKED_xb (0x06U << 0U)

#define GC9A01_CMD_INTERNAL_REGISTER_ENABLE1  0xFEU
#define GC9A01_INTERNAL_REGISTER_ENABLE1      GC9A01_CMD_INTERNAL_REGISTER_ENABLE1, GC9A01_NO_ARG

#define GC9A01_CMD_INTERNAL_REGISTER_ENABLE2  0xEFU
#define GC9A01_INTERNAL_REGISTER_ENABLE2      GC9A01_CMD_INTERNAL_REGISTER_ENABLE2, GC9A01_NO_ARG

/***************************************************************************//**
 * @brief Initialize the GC9A01 bus and DMA resources.
 *
 * @return `true` if initialization succeeded, or if the driver is already
 *         initialized.
 * @return `false` if hardware or DMA setup failed.
 ******************************************************************************/
bool gc9a01_init(void);

/***************************************************************************//**
 * @brief Release GC9A01 bus and DMA resources.
 *
 * @return `true` if deinitialization succeeded, or if the driver was already
 *         deinitialized.
 * @return `false` if one or more cleanup steps failed.
 *
 * @note The function is not concurrency-safe, and it is up to the application
 *       to guarantee that the function is not called while any of the display
 *       operations are in progress.
 ******************************************************************************/
bool gc9a01_deinit(void);

/***************************************************************************//**
 * @brief Assert or release the panel reset line.
 *
 * @param[in] reset `true` to assert reset, `false` to release reset.
 *
 * @return `true` if the reset line was updated.
 * @return `false` if the driver is not initialized.
 ******************************************************************************/
bool gc9a01_reset(bool reset);

/***************************************************************************//**
 * @brief Send one command byte and optional payload bytes.
 *
 * @param[in] command GC9A01 command byte.
 * @param[in] data_length Number of payload bytes in `data`.
 * @param[in] data Payload bytes, or `NULL` when `data_length == 0`.
 *
 * @return `true` if the full command transaction was sent.
 * @return `false` if the driver is not initialized, or if only one of
 *         `data_length` / `data` is zero.
 ******************************************************************************/
bool gc9a01_write_command(uint8_t command, unsigned int data_length, const uint8_t data[data_length]);

/***************************************************************************//**
 * @brief Apply the current logical orientation to the controller.
 *
 * Combines the platform-imposed defaults with the cached user-facing rotation
 * and flip state, then writes the resulting MADCTL value to the panel.
 *
 * @return `true` if the orientation was applied.
 * @return `false` if the driver is not initialized or the command could not be sent.
 ******************************************************************************/
bool gc9a01_apply_orientation(void);

/***************************************************************************//**
 * @brief Apply the current display control register setting
 *
 * @return `true` if the register was applied.
 * @return `false` if the driver is not initialized or the command could not be sent.
 ******************************************************************************/
bool gc9a01_apply_display_ctrl(void);

/***************************************************************************//**
 * @brief Clear the full display memory to black.
 *
 * @return `true` if the frame memory clear command was sent.
 * @return `false` if the driver is not initialized.
 *
 * @note This function is to be called internally by the display driver only,
 *       during the initialization sequence. Application code should not call
 *       this function, but use @ref disp_update instead.
 ******************************************************************************/
bool gc9a01_clear_display(void);

/***************************************************************************//**
 * @brief Start continuous frame updates synchronized to VSYNC.
 *
 * @return `true` if the DMA update engine was started.
 * @return `false` if the driver is not initialized.
 *
 * @note This function is automatically called during initialization to start
 *       dumping frames to the display. Before executing generic commands, the
 *       updates must be stopped by calling @ref gc9a01_disable_update, and
 *       resumed by calling @ref gc9a01_enable_update.
 ******************************************************************************/
bool gc9a01_enable_update(void);

/***************************************************************************//**
 * @brief Stop continuous frame updates synchronized to VSYNC.
 *
 * @return `true` if the DMA update engine was stopped.
 * @return `false` if the driver is not initialized.
 *
 * @note This function stops the frame updates. To resume updates, call
 *       @ref gc9a01_enable_update.
 ******************************************************************************/
bool gc9a01_disable_update(void);

/** @} (end addtogroup gc9a01) */

#if defined(__cplusplus)
}
#endif

#endif
