/***************************************************************************//**
 * @file render.h
 * @brief Low-level sprite and gauge rendering helpers for the UI.
 ******************************************************************************/

#ifndef RENDER__H
#define RENDER__H

#include "sprite_types.h"

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/***************************************************************************//**
 * @brief Draw one sprite-object variant into a framebuffer.
 *
 * @param[out] buf Destination framebuffer in RGB565 pixels.
 * @param[in] width Framebuffer width in pixels.
 * @param[in] height Framebuffer height in pixels.
 * @param[in] object Object metadata describing placement and sprite variants.
 * @param[in] variant Variant index to draw from `object->sprites`.
 * @param[in] clear When `true`, erase the object's visible pixels to black
 *                  instead of drawing the sprite colors.
 ******************************************************************************/
void render_object(uint16_t *buf, unsigned int width, unsigned int height, const object_data_t *object, unsigned int variant, bool clear);

/***************************************************************************//**
 * @brief Draw a segmented gauge into a framebuffer.
 *
 * @param[out] buf Destination framebuffer in RGB565 pixels.
 * @param[in] width Framebuffer width in pixels.
 * @param[in] height Framebuffer height in pixels.
 * @param[in] gauge Gauge metadata describing segment positions and palette use.
 * @param[in] value Gauge fill value in the range supported by `gauge`.
 ******************************************************************************/
void render_gauge(uint16_t *buf, unsigned int width, unsigned int height, const gauge_data_t *gauge, unsigned int value);

#ifdef __cplusplus
}
#endif

#endif
