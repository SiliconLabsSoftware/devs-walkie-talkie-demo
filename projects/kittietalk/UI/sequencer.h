/***************************************************************************//**
 * @file sequencer.h
 * @brief Animation and display-update control for the face UI.
 ******************************************************************************/

#ifndef SEQUENCER__H
#define SEQUENCER__H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/***************************************************************************//**
 * @brief Initialize the face sequencer and render the first frame.
 *
 * @return `true` when a suitable display buffer was acquired,
 *         `false` otherwise.
 ******************************************************************************/
bool sequencer_init(void);

/***************************************************************************//**
 * @brief Shut down the face sequencer and release display callbacks.
 *
 * @return `true` when the sequencer is inactive or was already inactive,
 *         `false` otherwise.
 ******************************************************************************/
bool sequencer_deinit(void);

/***************************************************************************//**
 * @brief Advance the UI animation by one frame when the display is ready.
 ******************************************************************************/
void sequencer_step(void);

/***************************************************************************//**
 * @brief Queue a new channel number for the face UI.
 *
 * @param[in] channel Channel number to show on the cat-face display.
 ******************************************************************************/
void sequencer_set_channel(unsigned int channel);

/***************************************************************************//**
 * @brief Queue a new value for the left whisker gauge.
 *
 * Values outside the supported range are ignored.
 *
 * @param[in] value New gauge fill value.
 ******************************************************************************/
void sequencer_set_left_gauge(unsigned int value);

/***************************************************************************//**
 * @brief Queue a new value for the right whisker gauge.
 *
 * Values outside the supported range are ignored.
 *
 * @param[in] value New gauge fill value.
 ******************************************************************************/
void sequencer_set_right_gauge(unsigned int value);

#ifdef __cplusplus
}
#endif

#endif
