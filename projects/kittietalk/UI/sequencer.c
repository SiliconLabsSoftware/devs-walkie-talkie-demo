#include "sequencer.h"

#include "system.h"
#include "disp.h"
#include "catface.h"
#include "render.h"
#include "UI/sprite_types.h"

#include <sl_compiler.h>
#include <psa/crypto.h>

#include <stddef.h>

#define DISP_PIXEL_COUNT                     (DISP_WIDTH * DISP_HEIGHT)
#define DISP_FRAME_BUFFER_BYTES              (DISP_PIXEL_COUNT * sizeof(uint16_t))

#if DISP_REQUIRES_BYTE_SWAP
#define DISP_PIXEL(n)                        (uint16_t)__REV16(n)
#else
#define DISP_PIXEL(n)                        n
#endif

#define DISP_RGB565_BLACK                    0x0000U

static void *disp_buffer_handle = NULL;
static uint16_t *disp_pixels = NULL;
static atomic_bool disp_update_ready = ATOMIC_VAR_INIT(true);
static bool disp_initialized = false;

typedef enum eye_size {
  EYE_SIZE_1 = 0U,
  EYE_SIZE_2 = 1U,
  EYE_SIZE_3 = 2U,
  EYE_SIZE_4 = 3U,
  EYE_SIZE_5 = 4U,
  EYE_SIZES = 5U,
  EYE_SIZE_MIN = 0U,
  EYE_SIZE_MAX = 4U,
} eye_size_t;

typedef enum eye_direction {
  EYE_DIR_LEFT = 0U,
  EYE_DIR_CENTER = 1U,
  EYE_DIR_RIGHT = 2U,
  EYE_DIRECTIONS = 3U,
  EYE_DIR_MIN = 0U,
  EYE_DIR_MAX = 2U,
} eye_direction_t;

typedef enum nose_state {
  NOSE_STATE_NORMAL = 0U,
  NOSE_STATE_PRESSED = 1U,
  NOSE_STATES = 2U,
  NOSE_STATE_MIN = 0U,
  NOSE_STATE_MAX = 1U,
} nose_state_t;

typedef enum tongue_position {
  TONGUE_POS_LEFT = 0U,
  TONGUE_POS_CENTER = 1U,
  TONGUE_POS_RIGHT = 2U,
  TONGUE_POSITIONS = 3U,
  TONGUE_POS_MIN = 0U,
  TONGUE_POS_MAX = 2U,
} tongue_position_t;

typedef enum number {
  NUMBER_0 = 0U,
  NUMBER_1 = 1U,
  NUMBER_2 = 2U,
  NUMBER_3 = 3U,
  NUMBER_4 = 4U,
  NUMBER_5 = 5U,
  NUMBER_6 = 6U,
  NUMBER_7 = 7U,
  NUMBER_8 = 8U,
  NUMBER_9 = 9U,
  NUMBER_COUNT = 10U,
  NUMBER_MIN = 0U,
  NUMBER_MAX = 9U,
} number_t;

typedef enum variable_object {
  OBJECT_LEFT_EYE = 0U,
  OBJECT_RIGHT_EYE = 1U,
  OBJECT_NOSE = 2U,
  OBJECT_TONGUE = 3U,
  VARIABLE_OBJECTS = 4U,
  OBJECT_LEFT_WHISKER = 4U,
  OBJECT_RIGHT_WHISKER = 5U,
  OBJECT_CHANNEL_TENS_AND_ONES = 6U,
  OBJECT_COUNT = 7U,
} variable_object_t;

typedef void (*renderer_cb_t)(uint16_t *buf, unsigned int width, unsigned int height, bool clear);
typedef void (*mutator_cb_t)(void);

static eye_size_t left_eye_size = EYE_SIZE_3;
static eye_size_t right_eye_size = EYE_SIZE_3;
static eye_direction_t left_eye_direction = EYE_DIR_CENTER;
static eye_direction_t right_eye_direction = EYE_DIR_CENTER;
static nose_state_t nose_state = NOSE_STATE_NORMAL;
static tongue_position_t tongue_position = TONGUE_POS_CENTER;

static atomic_uint new_channel_id = ATOMIC_VAR_INIT(0U);
static unsigned int current_channel_id = 0U;
static atomic_uint new_left_gauge_value = ATOMIC_VAR_INIT(0U);
static atomic_uint new_right_gauge_value = ATOMIC_VAR_INIT(0U);
static unsigned int current_left_gauge_value = 0U;
static unsigned int current_right_gauge_value = 0U;

static atomic_bool refresh_channel  = ATOMIC_VAR_INIT(false);
static atomic_bool refresh_left_gauge = ATOMIC_VAR_INIT(false);
static atomic_bool refresh_right_gauge = ATOMIC_VAR_INIT(false);

typedef struct object_type {
  const object_data_t *data;
  mutator_cb_t mutator;
  renderer_cb_t renderer;
} object_type_t;

static void disp_buffer_done(const void *buffer)
{
  (void)buffer;
  __atomic_store(&disp_update_ready, true, memory_order_release);
}

static void disp_fill_color(uint16_t color)
{
  for (unsigned int i = 0U; i < DISP_PIXEL_COUNT; i++) {
    disp_pixels[i] = DISP_PIXEL(color);
  }
}

static bool disp_submit_frame(void)
{
  if (!disp_update(disp_buffer_handle)) {
    __atomic_store(&disp_update_ready, true, memory_order_release);
    return false;
  }

  return true;
}

static uint32_t random_bounded(uint32_t n)
{
  uint32_t value;
  uint32_t threshold;
  psa_status_t status;

  if (n == 0U) {
    return 0U;
  }

  /*
   * 2^32 modulo n.
   *
   * Unsigned wraparound makes 0U - n equal to 2^32 - n,
   * which has the same remainder modulo n as 2^32.
   */
  threshold = (uint32_t)(0U - n) % n;

  do {
    status = psa_generate_random((uint8_t *)&value, sizeof(value));
    if (status != PSA_SUCCESS) {
      EFM_ASSERT(false);
      return 0U;
    }
  } while (value < threshold);

  return (value % n);
}

static unsigned int step_with_reflection(unsigned int value, unsigned int minimum, unsigned int maximum, bool increase)
{
  if (increase) {
    /*
     * Reverse the requested direction when already at the upper limit.
     */
    return (value < maximum) ? value + 1U : value - 1U;
  }

  /*
   * Reverse the requested direction when already at the lower limit.
   */
  return (value > minimum) ? value - 1U : value + 1U;
}

static bool gauge_value_is_valid(const gauge_data_t *gauge, unsigned int value)
{
  if (!gauge || !gauge->levels || !gauge->segments || !gauge->sub_segments) {
    return false;
  }

  const unsigned int maximum = (unsigned int)gauge->levels
                               * (unsigned int)gauge->segments
                               * (unsigned int)gauge->sub_segments;

  return value <= maximum;
}

static void render_left_eye(uint16_t *buf, unsigned int width, unsigned int height, bool clear)
{
  unsigned int variant = ((unsigned int)left_eye_size * (unsigned int)EYE_DIRECTIONS) + (unsigned int)left_eye_direction;

  render_object(buf, width, height, &object_left_eye, variant, clear);
}

static void mutate_left_eye(void)
{
  bool increase = random_bounded(2U) != 0U;

  if (random_bounded(2U) == 0U) {
    left_eye_size = (eye_size_t)step_with_reflection((unsigned int)left_eye_size, (unsigned int)EYE_SIZE_MIN, (unsigned int)EYE_SIZE_MAX, increase);
  } else {
    left_eye_direction = (eye_direction_t)step_with_reflection((unsigned int)left_eye_direction, (unsigned int)EYE_DIR_MIN, (unsigned int)EYE_DIR_MAX, increase);
  }
}

static void render_right_eye(uint16_t *buf, unsigned int width, unsigned int height, bool clear)
{
  unsigned int variant = ((unsigned int)right_eye_size * (unsigned int)EYE_DIRECTIONS) + (unsigned int)right_eye_direction;

  render_object(buf, width, height, &object_right_eye, variant, clear);
}

static void mutate_right_eye(void)
{
  bool increase = random_bounded(2U) != 0U;

  if (random_bounded(2U) == 0U) {
    right_eye_size = (eye_size_t)step_with_reflection((unsigned int)right_eye_size, (unsigned int)EYE_SIZE_MIN, (unsigned int)EYE_SIZE_MAX, increase);
  } else {
    right_eye_direction = (eye_direction_t)step_with_reflection((unsigned int)right_eye_direction, (unsigned int)EYE_DIR_MIN, (unsigned int)EYE_DIR_MAX, increase);
  }
}

static void render_nose(uint16_t *buf, unsigned int width, unsigned int height, bool clear)
{
  unsigned int variant = (unsigned int)nose_state;

  render_object(buf, width, height, &object_nose, variant, clear);
}

static void mutate_nose(void)
{
  nose_state = (nose_state == NOSE_STATE_NORMAL) ? NOSE_STATE_PRESSED : NOSE_STATE_NORMAL;
}

static void render_tongue(uint16_t *buf, unsigned int width, unsigned int height, bool clear)
{
  unsigned int variant = (unsigned int)tongue_position;

  render_object(buf, width, height, &object_tongue, variant, clear);
}

static void mutate_tongue(void)
{
  bool move_right = random_bounded(2U) != 0U;

  tongue_position = (tongue_position_t)step_with_reflection((unsigned int)tongue_position, (unsigned int)TONGUE_POS_MIN, (unsigned int)TONGUE_POS_MAX, move_right);
}

static void render_left_whisker(uint16_t *buf, unsigned int width, unsigned int height, bool clear)
{
  render_object(buf, width, height, &object_left_whisker, 0U, clear);
}

static void render_left_whisker_gauge(uint16_t *buf, unsigned int width, unsigned int height)
{
  render_gauge(buf, width, height, &gauge_left_whisker, current_left_gauge_value);
}

static void render_right_whisker(uint16_t *buf, unsigned int width, unsigned int height, bool clear)
{
  render_object(buf, width, height, &object_right_whisker, 0U, clear);
}

static void render_right_whisker_gauge(uint16_t *buf, unsigned int width, unsigned int height)
{
  render_gauge(buf, width, height, &gauge_right_whisker, current_right_gauge_value);
}

static void render_channel_tens_and_ones(uint16_t *buf, unsigned int width, unsigned int height, bool clear)
{
  unsigned int tens, ones;

  tens = current_channel_id / 10U;
  ones = current_channel_id % 10U;

  render_object(buf, width, height, &object_channel_tens, tens, clear);
  render_object(buf, width, height, &object_channel_ones, ones, clear);
}

static void mutate_channel_tens_and_ones(void)
{
  current_channel_id = __atomic_load(&new_channel_id, memory_order_acquire);
}

static const object_type_t objects[] = {
  [OBJECT_LEFT_EYE] = {
    .renderer = render_left_eye,
    .mutator = mutate_left_eye,
  },

  [OBJECT_RIGHT_EYE] = {
    .renderer = render_right_eye,
    .mutator = mutate_right_eye,
  },

  [OBJECT_NOSE] = {
    .renderer = render_nose,
    .mutator = mutate_nose,
  },

  [OBJECT_TONGUE] = {
    .renderer = render_tongue,
    .mutator = mutate_tongue,
  },

  [OBJECT_LEFT_WHISKER] = {
    .renderer = render_left_whisker,
  },

  [OBJECT_RIGHT_WHISKER] = {
    .renderer = render_right_whisker,
  },

  [OBJECT_CHANNEL_TENS_AND_ONES] = {
    .renderer = render_channel_tens_and_ones,
    .mutator = mutate_channel_tens_and_ones,
  },
};

static void render_object_variant(unsigned int id, bool mutate)
{
  const object_type_t *obj;

  if (id >= OBJECT_COUNT) {
    return;
  }

  obj = &objects[id];

  if (mutate && obj->mutator) {
    obj->renderer(disp_pixels, DISP_WIDTH, DISP_HEIGHT, true);
    obj->mutator();
  }

  obj->renderer(disp_pixels, DISP_WIDTH, DISP_HEIGHT, false);
}

void sequencer_step(void)
{
  variable_object_t object;

  if (!disp_initialized) {
    return;
  }

  if (!__atomic_exchange(&disp_update_ready, false, memory_order_acq_rel)) {
    return;
  }

  object = (variable_object_t)random_bounded((unsigned int)VARIABLE_OBJECTS);

  render_object_variant(object, true);

  if (__atomic_exchange(&refresh_channel, false, memory_order_acq_rel)) {
    render_object_variant(OBJECT_CHANNEL_TENS_AND_ONES, true);
  }

#if 1
  static unsigned int gauge_render_cycle = 0U;

  if (!gauge_render_cycle) {
    static unsigned int gauge_value = 0U;
    static bool gauge_increment = true;

    sequencer_set_left_gauge(gauge_value);
    sequencer_set_right_gauge(gauge_value);

    if (gauge_increment) {
      if (gauge_value < 50U) {
        gauge_value++;
      } else {
        gauge_value--;
        gauge_increment = false;
      }
    } else if (gauge_value > 0U) {
      gauge_value--;
    } else {
      gauge_value++;
      gauge_increment = true;
    }
  }

  // gauge_render_cycle = (gauge_render_cycle + 1U) % 20U;
#endif

  if (__atomic_exchange(&refresh_left_gauge, false, memory_order_acq_rel)) {
    current_left_gauge_value = __atomic_load(&new_left_gauge_value, memory_order_acquire);
    render_left_whisker_gauge(disp_pixels, DISP_WIDTH, DISP_HEIGHT);
  }

  if (__atomic_exchange(&refresh_right_gauge, false, memory_order_acq_rel)) {
    current_right_gauge_value = __atomic_load(&new_right_gauge_value, memory_order_acquire);
    render_right_whisker_gauge(disp_pixels, DISP_WIDTH, DISP_HEIGHT);
  }

  disp_submit_frame();
}

void sequencer_set_channel(unsigned int channel)
{
  __atomic_store(&new_channel_id, channel, memory_order_release);
  __atomic_store(&refresh_channel, true, memory_order_release);
}

void sequencer_set_left_gauge(unsigned int value)
{
  if (!gauge_value_is_valid(&gauge_left_whisker, value)) {
    return;
  }

  __atomic_store(&new_left_gauge_value, value, memory_order_release);
  __atomic_store(&refresh_left_gauge, true, memory_order_release);
}

void sequencer_set_right_gauge(unsigned int value)
{
  if (!gauge_value_is_valid(&gauge_right_whisker, value)) {
    return;
  }

  __atomic_store(&new_right_gauge_value, value, memory_order_release);
  __atomic_store(&refresh_right_gauge, true, memory_order_release);
}

bool sequencer_init(void)
{
  void *buffer = NULL;

  if (disp_initialized) {
    return true;
  }

  left_eye_size = EYE_SIZE_3;
  right_eye_size = EYE_SIZE_3;
  left_eye_direction = EYE_DIR_CENTER;
  right_eye_direction = EYE_DIR_CENTER;
  nose_state = NOSE_STATE_NORMAL;
  tongue_position = TONGUE_POS_CENTER;
  current_channel_id = 0U;
  current_left_gauge_value = 0U;
  current_right_gauge_value = 0U;
  __atomic_store(&new_channel_id, 0U, memory_order_release);
  __atomic_store(&new_left_gauge_value, 0U, memory_order_release);
  __atomic_store(&new_right_gauge_value, 0U, memory_order_release);
  __atomic_store(&refresh_channel, false, memory_order_release);
  __atomic_store(&refresh_left_gauge, false, memory_order_release);
  __atomic_store(&refresh_right_gauge, false, memory_order_release);

  if (disp_get_frame_buffer_count() == 0U) {
    return false;
  }

  if (!disp_get_frame_buffer(0U, &buffer) || !buffer) {
    return false;
  }

  if (disp_get_frame_buffer_size() != DISP_FRAME_BUFFER_BYTES) {
    return false;
  }

  disp_buffer_handle = buffer;
  disp_pixels = (uint16_t *)buffer;
  __atomic_store(&disp_update_ready, true, memory_order_release);

  disp_set_buffer_done_callback(disp_buffer_done);

  disp_fill_color(DISP_RGB565_BLACK);

  for (unsigned int i = 0; i < OBJECT_COUNT; i++) {
    render_object_variant(i, false);
  }

  disp_initialized = true;

  __atomic_store(&disp_update_ready, false, memory_order_release);
  disp_submit_frame();

  return true;
}

bool sequencer_deinit(void)
{
  if (!disp_initialized) {
    return true;
  }

  disp_set_buffer_done_callback(NULL);
  disp_buffer_handle = NULL;
  disp_pixels = NULL;
  disp_initialized = false;
  __atomic_store(&disp_update_ready, false, memory_order_release);

  return true;
}
