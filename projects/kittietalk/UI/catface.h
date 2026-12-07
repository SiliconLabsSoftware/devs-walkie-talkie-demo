/***************************************************************************//**
 * @file catface.h
 * @brief Sprite and gauge declarations for the cat-face UI.
 ******************************************************************************/

#ifndef CATFACE__H
#define CATFACE__H

#include "sprite_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Left-eye sprite object with multiple size and direction variants. */
extern const object_data_t object_left_eye;

/** Right-eye sprite object with multiple size and direction variants. */
extern const object_data_t object_right_eye;

/** Nose sprite object with its available animation states. */
extern const object_data_t object_nose;

/** Static left-whisker sprite object that anchors the left gauge overlay. */
extern const object_data_t object_left_whisker;

/** Static right-whisker sprite object that anchors the right gauge overlay. */
extern const object_data_t object_right_whisker;

/** Tongue sprite object with multiple position variants. */
extern const object_data_t object_tongue;

/** Tens digit sprite object used for the displayed channel number. */
extern const object_data_t object_channel_tens;

/** Ones digit sprite object used for the displayed channel number. */
extern const object_data_t object_channel_ones;

/** Gauge definition used to render the left whisker fill level. */
extern const gauge_data_t gauge_left_whisker;

/** Gauge definition used to render the right whisker fill level. */
extern const gauge_data_t gauge_right_whisker;

#ifdef __cplusplus
}
#endif

#endif
