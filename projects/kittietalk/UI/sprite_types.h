/***************************************************************************//**
 * @file sprite_types.h
 * @brief Public data structures for sprite and gauge assets.
 ******************************************************************************/

#ifndef SPRITE_TYPES__H
#define SPRITE_TYPES__H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/***************************************************************************//**
 * @brief One bitmap sprite variant used by the UI renderer.
 ******************************************************************************/
typedef struct sprite_data {
  uint8_t width;               /**< Sprite width in pixels. */
  uint8_t height;              /**< Sprite height in pixels. */
  uint8_t anchor_x;            /**< X coordinate inside the sprite aligned to the object's center hook. */
  uint8_t anchor_y;            /**< Y coordinate inside the sprite aligned to the object's center hook. */
  const uint16_t *pixels;      /**< Pointer to the sprite pixel data in RGB565 format. */
} sprite_data_t;

/***************************************************************************//**
 * @brief Top-left destination of one gauge segment in the framebuffer.
 ******************************************************************************/
typedef struct gauge_segment_position {
  uint8_t x;                   /**< Horizontal pixel position of the segment. */
  uint8_t y;                   /**< Vertical pixel position of the segment. */
} gauge_segment_position_t;

/***************************************************************************//**
 * @brief Metadata required to render a segmented gauge.
 *
 * The palette is indexed from 0 through `levels`, and the sprite table must
 * provide one entry for every `segments * sub_segments` combination.
 ******************************************************************************/
typedef struct gauge_data {
  uint16_t gauge_color;                             /**< Placeholder color inside the sprite that should be replaced by the active palette entry. */
  uint8_t levels;                                   /**< Number of brightness or fill levels available within one sub-segment. */
  const uint16_t *palette;                          /**< Color palette used to render level 0 through `levels`. */
  uint8_t segments;                                 /**< Number of gauge segments drawn across the gauge. */
  uint8_t sub_segments;                             /**< Number of fill steps represented within each segment sprite set. */
  const gauge_segment_position_t *positions;        /**< Segment positions in display coordinates. */
  const sprite_data_t * const *sprites;             /**< Segment sprites ordered by segment and sub-segment. */
} gauge_data_t;

/***************************************************************************//**
 * @brief Metadata required to render a positioned object with sprite variants.
 ******************************************************************************/
typedef struct object_data {
  uint8_t x1;                                       /**< Left edge of the object's placement box in display coordinates. */
  uint8_t y1;                                       /**< Top edge of the object's placement box in display coordinates. */
  uint8_t width;                                    /**< Width of the placement box in pixels. */
  uint8_t height;                                   /**< Height of the placement box in pixels. */
  uint8_t variants;                                 /**< Number of sprite variants available in `sprites`. */
  const sprite_data_t * const *sprites;             /**< Sprite variants that can be rendered for this object. */
} object_data_t;

#ifdef __cplusplus
}
#endif

#endif
