#include "catface.h"

#include "sprite_left_eye_1_left.h"
#include "sprite_left_eye_1_center.h"
#include "sprite_left_eye_1_right.h"

#include "sprite_left_eye_2_left.h"
#include "sprite_left_eye_2_center.h"
#include "sprite_left_eye_2_right.h"

#include "sprite_left_eye_3_left.h"
#include "sprite_left_eye_3_center.h"
#include "sprite_left_eye_3_right.h"

#include "sprite_left_eye_4_left.h"
#include "sprite_left_eye_4_center.h"
#include "sprite_left_eye_4_right.h"

#include "sprite_left_eye_5_left.h"
#include "sprite_left_eye_5_center.h"
#include "sprite_left_eye_5_right.h"

#include "sprite_right_eye_1_left.h"
#include "sprite_right_eye_1_center.h"
#include "sprite_right_eye_1_right.h"

#include "sprite_right_eye_2_left.h"
#include "sprite_right_eye_2_center.h"
#include "sprite_right_eye_2_right.h"

#include "sprite_right_eye_3_left.h"
#include "sprite_right_eye_3_center.h"
#include "sprite_right_eye_3_right.h"

#include "sprite_right_eye_4_left.h"
#include "sprite_right_eye_4_center.h"
#include "sprite_right_eye_4_right.h"

#include "sprite_right_eye_5_left.h"
#include "sprite_right_eye_5_center.h"
#include "sprite_right_eye_5_right.h"

#include "sprite_nose_normal.h"
#include "sprite_nose_pressed.h"

#include "sprite_left_whisker_base.h"
#include "sprite_left_whisker_1_x0.h"
#include "sprite_left_whisker_1_5x.h"
#include "sprite_left_whisker_2_x0.h"
#include "sprite_left_whisker_2_5x.h"
#include "sprite_left_whisker_3_x0.h"
#include "sprite_left_whisker_3_5x.h"
#include "sprite_left_whisker_4_x0.h"
#include "sprite_left_whisker_4_5x.h"
#include "sprite_left_whisker_5_x0.h"
#include "sprite_left_whisker_5_5x.h"

#include "sprite_right_whisker_base.h"
#include "sprite_right_whisker_1_x0.h"
#include "sprite_right_whisker_1_5x.h"
#include "sprite_right_whisker_2_x0.h"
#include "sprite_right_whisker_2_5x.h"
#include "sprite_right_whisker_3_x0.h"
#include "sprite_right_whisker_3_5x.h"
#include "sprite_right_whisker_4_x0.h"
#include "sprite_right_whisker_4_5x.h"
#include "sprite_right_whisker_5_x0.h"
#include "sprite_right_whisker_5_5x.h"

#include "sprite_tongue_left.h"
#include "sprite_tongue_center.h"
#include "sprite_tongue_right.h"

#include "sprite_number_0.h"
#include "sprite_number_1.h"
#include "sprite_number_2.h"
#include "sprite_number_3.h"
#include "sprite_number_4.h"
#include "sprite_number_5.h"
#include "sprite_number_6.h"
#include "sprite_number_7.h"
#include "sprite_number_8.h"
#include "sprite_number_9.h"

static const sprite_data_t *object_left_eye_sprites[] = {
  &sprite_left_eye_1_left,
  &sprite_left_eye_1_center,
  &sprite_left_eye_1_right,

  &sprite_left_eye_2_left,
  &sprite_left_eye_2_center,
  &sprite_left_eye_2_right,

  &sprite_left_eye_3_left,
  &sprite_left_eye_3_center,
  &sprite_left_eye_3_right,

  &sprite_left_eye_4_left,
  &sprite_left_eye_4_center,
  &sprite_left_eye_4_right,

  &sprite_left_eye_5_left,
  &sprite_left_eye_5_center,
  &sprite_left_eye_5_right,
};

const object_data_t object_left_eye = {
  .x1 = 30U,
  .y1 = 37U,
  .width = 82U,
  .height = 70U,
  .variants = 15,
  .sprites = object_left_eye_sprites,
};

static const sprite_data_t *object_right_eye_sprites[] = {
  &sprite_right_eye_1_left,
  &sprite_right_eye_1_center,
  &sprite_right_eye_1_right,

  &sprite_right_eye_2_left,
  &sprite_right_eye_2_center,
  &sprite_right_eye_2_right,

  &sprite_right_eye_3_left,
  &sprite_right_eye_3_center,
  &sprite_right_eye_3_right,

  &sprite_right_eye_4_left,
  &sprite_right_eye_4_center,
  &sprite_right_eye_4_right,

  &sprite_right_eye_5_left,
  &sprite_right_eye_5_center,
  &sprite_right_eye_5_right,
};

const object_data_t object_right_eye = {
  .x1 = 128U,
  .y1 = 37U,
  .width = 82U,
  .height = 70U,
  .variants = 15,
  .sprites = object_right_eye_sprites,
};

static const sprite_data_t *object_nose_sprites[] = {
  &sprite_nose_normal,
  &sprite_nose_pressed,
};

const object_data_t object_nose = {
  .x1 = 81U,
  .y1 = 107U,
  .width = 78U,
  .height = 50U,
  .variants = 2,
  .sprites = object_nose_sprites,
};

static const sprite_data_t *object_left_whisker_sprites[] = {
  &sprite_left_whisker_base,
};

const object_data_t object_left_whisker = {
  .x1 = 4U,
  .y1 = 123U,
  .width = 88U,
  .height = 44U,
  .variants = 1U,
  .sprites = object_left_whisker_sprites,
};

static const sprite_data_t *object_right_whisker_sprites[] = {
  &sprite_right_whisker_base,
};

const object_data_t object_right_whisker = {
  .x1 = 148U,
  .y1 = 123U,
  .width = 88U,
  .height = 44U,
  .variants = 1U,
  .sprites = object_right_whisker_sprites,
};

/* Levels 0 and 5 are also embedded in the _x0 and _5x sprites. */
static const uint16_t whisker_gauge_palette[] = {
  P(19U, 58U, 31U),
  P(10U, 52U, 29U),
  P(5U, 41U, 27U),
  P(8U, 28U, 24U),
  P(11U, 15U, 19U),
  P(9U, 7U, 12U),
};

static const gauge_segment_position_t left_whisker_gauge_positions[] = {
  { .x = 79U, .y = 149U },
  { .x = 65U, .y = 146U },
  { .x = 47U, .y = 143U },
  { .x = 27U, .y = 136U },
  { .x = 8U, .y = 126U },
};

static const sprite_data_t * const left_whisker_gauge_sprites[] = {
  &sprite_left_whisker_1_x0,
  &sprite_left_whisker_1_5x,
  &sprite_left_whisker_2_x0,
  &sprite_left_whisker_2_5x,
  &sprite_left_whisker_3_x0,
  &sprite_left_whisker_3_5x,
  &sprite_left_whisker_4_x0,
  &sprite_left_whisker_4_5x,
  &sprite_left_whisker_5_x0,
  &sprite_left_whisker_5_5x,
};

const gauge_data_t gauge_left_whisker = {
  .gauge_color = P(31U, 0U, 0U),
  .levels = 5U,
  .palette = whisker_gauge_palette,
  .segments = 5U,
  .sub_segments = 2U,
  .positions = left_whisker_gauge_positions,
  .sprites = left_whisker_gauge_sprites,
};

static const gauge_segment_position_t right_whisker_gauge_positions[] = {
  { .x = 151U, .y = 149U },
  { .x = 163U, .y = 146U },
  { .x = 178U, .y = 143U },
  { .x = 196U, .y = 136U },
  { .x = 214U, .y = 126U },
};

static const sprite_data_t * const right_whisker_gauge_sprites[] = {
  &sprite_right_whisker_1_x0,
  &sprite_right_whisker_1_5x,
  &sprite_right_whisker_2_x0,
  &sprite_right_whisker_2_5x,
  &sprite_right_whisker_3_x0,
  &sprite_right_whisker_3_5x,
  &sprite_right_whisker_4_x0,
  &sprite_right_whisker_4_5x,
  &sprite_right_whisker_5_x0,
  &sprite_right_whisker_5_5x,
};

const gauge_data_t gauge_right_whisker = {
  .gauge_color = P(31U, 0U, 0U),
  .levels = 5U,
  .palette = whisker_gauge_palette,
  .segments = 5U,
  .sub_segments = 2U,
  .positions = right_whisker_gauge_positions,
  .sprites = right_whisker_gauge_sprites,
};

static const sprite_data_t *object_tongue_sprites[] = {
  &sprite_tongue_left,
  &sprite_tongue_center,
  &sprite_tongue_right,
};

const object_data_t object_tongue = {
  .x1 = 78U,
  .y1 = 161U,
  .width = 84U,
  .height = 70U,
  .variants = 3U,
  .sprites = object_tongue_sprites,
};

static const sprite_data_t *object_number_sprites[] = {
  &sprite_number_0,
  &sprite_number_1,
  &sprite_number_2,
  &sprite_number_3,
  &sprite_number_4,
  &sprite_number_5,
  &sprite_number_6,
  &sprite_number_7,
  &sprite_number_8,
  &sprite_number_9,
};

const object_data_t object_channel_tens = {
  .x1 = 88U,
  .y1 = 3U,
  .width = 32U,
  .height = 40U,
  .variants = 10U,
  .sprites = object_number_sprites,
};

const object_data_t object_channel_ones = {
  .x1 = 122U,
  .y1 = 3U,
  .width = 32U,
  .height = 40U,
  .variants = 10U,
  .sprites = object_number_sprites,
};
