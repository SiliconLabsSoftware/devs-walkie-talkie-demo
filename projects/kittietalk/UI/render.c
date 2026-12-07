#include "render.h"
#include "sprite_data.h"

#include <stddef.h>

void render_object(uint16_t *buf, unsigned int width, unsigned int height, const object_data_t *object, unsigned int variant, bool clear)
{
  const uint16_t black = P(0x00U, 0x00U, 0x00U);
  const uint16_t transparent = P(0x00U, 0x3FU, 0x00U);

  if (!buf || !object || !object->sprites || !width || !height || variant >= object->variants) {
    return;
  }

  const sprite_data_t *sprite = object->sprites[variant];

  if (!sprite || !sprite->pixels) {
    return;
  }

  /*
   * For even-sized objects, width / 2 - 1 and height / 2 - 1 select
   * the upper-left pixel adjacent to the geometrical center.
   */
  const int32_t hook_x = (int32_t)object->x1 + (int32_t)(object->width / 2U) - 1;
  const int32_t hook_y = (int32_t)object->y1 + (int32_t)(object->height / 2U) - 1;

  const int32_t sprite_x = hook_x - (int32_t)sprite->anchor_x;
  const int32_t sprite_y = hook_y - (int32_t)sprite->anchor_y;

  /*
   * Clip the sprite rectangle against the framebuffer.
   */
  int32_t dst_x1 = sprite_x;
  int32_t dst_y1 = sprite_y;
  int32_t dst_x2 = sprite_x + (int32_t)sprite->width;
  int32_t dst_y2 = sprite_y + (int32_t)sprite->height;

  if (dst_x1 < 0) {
    dst_x1 = 0;
  }

  if (dst_y1 < 0) {
    dst_y1 = 0;
  }

  if ((dst_x2 <= dst_x1) || (dst_y2 <= dst_y1) || ((uint32_t)dst_x1 >= width) || ((uint32_t)dst_y1 >= height)) {
    return;
  }

  if ((uint32_t)dst_x2 > width) {
    dst_x2 = (int32_t)width;
  }

  if ((uint32_t)dst_y2 > height) {
    dst_y2 = (int32_t)height;
  }

  /*
   * Copy the visible part of the sprite.
   *
   * Transparent green is explicitly converted to black. This also gives
   * defined behavior if a sprite accidentally extends beyond the object's
   * bounding box.
   */
  for (int32_t y = dst_y1; y < dst_y2; ++y) {
    const size_t source_y = (size_t)(y - sprite_y);
    const size_t source_x = (size_t)(dst_x1 - sprite_x);

    const uint16_t *src =  &sprite->pixels[(source_y * sprite->width) + source_x];
    uint16_t *dst = &buf[((size_t)y * (size_t)width) + (size_t)dst_x1];

    for (int32_t x = dst_x1; x < dst_x2; ++x) {
      const uint16_t pixel = *src++;
      if (pixel != transparent) {
        *dst = (clear) ? black : pixel;
      }

      dst++;
    }
  }
}

void render_gauge(uint16_t *buf, unsigned int width, unsigned int height, const gauge_data_t *gauge, unsigned int value)
{
  const uint16_t transparent = P(0x00U, 0x3FU, 0x00U);

  if (!buf || !width || !height || !gauge || !gauge->levels || !gauge->palette
      || !gauge->segments || !gauge->sub_segments || !gauge->positions
      || !gauge->sprites) {
    return;
  }

  const unsigned int segment_max = (unsigned int)gauge->levels * (unsigned int)gauge->sub_segments;
  const unsigned int gauge_max = segment_max * (unsigned int)gauge->segments;

  if (value > gauge_max) {
    return;
  }

  unsigned int remaining = value;

  for (unsigned int segment = 0U; segment < (unsigned int)gauge->segments; ++segment) {
    const unsigned int segment_value = (remaining < segment_max) ? remaining : segment_max;
    unsigned int sub_segment = 0U;
    unsigned int level = 0U;

    remaining -= segment_value;

    if (segment_value > 0U) {
      sub_segment = (segment_value - 1U) / (unsigned int)gauge->levels;
      level = ((segment_value - 1U) % (unsigned int)gauge->levels) + 1U;
    }

    const size_t sprite_index = ((size_t)segment * (size_t)gauge->sub_segments) + (size_t)sub_segment;
    const sprite_data_t *sprite = gauge->sprites[sprite_index];

    if (!sprite || !sprite->pixels) {
      continue;
    }

    const gauge_segment_position_t *position = &gauge->positions[segment];
    const uint16_t gauge_color = gauge->palette[level];

    for (unsigned int source_y = 0U; source_y < (unsigned int)sprite->height; ++source_y) {
      const unsigned int destination_y = (unsigned int)position->y + source_y;

      if (destination_y >= height) {
        continue;
      }

      for (unsigned int source_x = 0U; source_x < (unsigned int)sprite->width; ++source_x) {
        const unsigned int destination_x = (unsigned int)position->x + source_x;

        if (destination_x >= width) {
          continue;
        }

        uint16_t pixel = sprite->pixels[((size_t)source_y * (size_t)sprite->width) + (size_t)source_x];

        if (pixel == transparent) {
          continue;
        }

        if (pixel == gauge->gauge_color) {
          pixel = gauge_color;
        }

        buf[((size_t)destination_y * (size_t)width) + (size_t)destination_x] = pixel;
      }
    }
  }
}
