/***************************************************************************//**
 * @file sprite_data.h
 * @brief Shared pixel-format helpers for the sprite assets.
 ******************************************************************************/

#ifndef SPRITE_DATA__H
#define SPRITE_DATA__H

#include "sprite_types.h"

/** Pack channel values into a 16-bit RGB565-style pixel constant. */
#define P(r, g, b)                 (uint16_t)(((unsigned int)(r) << 11U) | ((unsigned int)(g) << 5U) | (unsigned int)(b))

#ifdef __cplusplus
extern "C" {
#endif

#ifdef __cplusplus
}
#endif

#endif
