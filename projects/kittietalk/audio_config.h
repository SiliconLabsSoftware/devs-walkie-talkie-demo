/***************************************************************************//**
 * @file audio_config.h
 * @brief Project-wide audio stream settings for Kittietalk.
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

#ifndef AUDIO_CONFIG__H
#define AUDIO_CONFIG__H

/***************************************************************************//**
 * @brief Audio sample rate in hertz for capture, processing, and playback.
 *
 * SILK naturally targets 8, 12, or 16 kHz, while CELT naturally targets 48 kHz.
 ******************************************************************************/
#define AUDIO_MAX_SAMPLE_RATE               48000U

/** PCM sample width in bits for each stored audio sample. */
#define AUDIO_SAMPLE_SIZE                   16U

/** Number of interleaved audio channels carried by the stream. */
#define AUDIO_MAX_CHANNELS                  2U

/** Number of generally available audio buffers. Must be a power of two. */
#define SHARED_AUDIO_BUFFERS                16U

/** Duration of one audio buffer in milliseconds. */
#define AUDIO_BUFFER_SIZE_MS                20U

/** Let the application choose between voice and music tuning at runtime. */
#define AUDIO_FORCE_MODE_AUTO               0U

/** Force the audio pipeline into the voice-oriented configuration. */
#define AUDIO_FORCE_MODE_VOICE              1U

/** Force the audio pipeline into the music-oriented configuration. */
#define AUDIO_FORCE_MODE_MUSIC              2U

/** Compile-time override for the preferred audio mode selection. */
#define AUDIO_FORCE_MODE                    AUDIO_FORCE_MODE_AUTO

/***************************************************************************//**
 * @brief Derived sample count used for one audio buffer interval.
 *
 * Keep the resulting transfer size within the LDMA limit of 2048 units.
 ******************************************************************************/
#define AUDIO_MAX_BUFFER_SIZE_SPC           (DMA_DESCRIPTOR_MAX_COUNT / AUDIO_MAX_CHANNELS)

/** Total buffer payload size in bytes derived from the sample count and sample width. */
#define AUDIO_MAX_BUFFER_SIZE_BYTES         (AUDIO_MAX_BUFFER_SIZE_SPC * AUDIO_SAMPLE_SIZE / BITS_PER_BYTE)

#endif
