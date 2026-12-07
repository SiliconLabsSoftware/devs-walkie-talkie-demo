/***************************************************************************//**
 * @file opuscodec_config.h
 * @brief Opus encoder and decoder defaults for the application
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

/***************************************************************************//**
 * @brief Additional library-wide Opus switches live in `include/opus_config.h`.
 *
 * Useful options to review there include the fixed-point and floating-point
 * math toggles, as well as the custom-mode and small-footprint settings:
 *
 *   FIXED_POINT, ENABLE_RES24
 *     enable and configure fixed-point math
 *     (otherwise floating-point math is in effect)
 *   FLOAT_APPROX, DISABLE_FLOAT_API
 *     control floating-point math
 *     (compiler parameters like -ffast-math also worth checking)
 *   CUSTOM_MODES, CUSTOM_MODES_ONLY, SMALL_FOOTPRINT
 *     control library size/memory use
 ******************************************************************************/

#ifndef OPUSCODEC_CONFIG__H
#define OPUSCODEC_CONFIG__H

#include <opus_defines.h>

#include "audio_config.h"

/** Set to 1 to choose packet-loss recovery dynamically at runtime. */
#define OPUSCODEC_FEC_DYNAMIC               0

/** Frame duration in milliseconds passed to the codec wrapper. */
#define OPUS_FRAME_TIME_MS                  AUDIO_BUFFER_SIZE_MS
/** Channel count presented to the codec wrapper. */
#define OPUS_CHANNELS                       2U
/** Sample rate presented to the codec wrapper. */
#define OPUS_SAMPLE_RATE                    48000U

#if AUDIO_FORCE_MODE == AUDIO_FORCE_MODE_VOICE
#define OPUS_FORCE_MONO                     1U
#define OPUS_APPLICATION_TYPE               OPUS_APPLICATION_RESTRICTED_SILK
#define OPUS_DATA_RATE                      16000U
#define OPUS_SIGNAL_TYPE                    OPUS_SIGNAL_VOICE
#define OPUS_FORCED_MODE                    MODE_SILK_ONLY
#elif AUDIO_FORCE_MODE == AUDIO_FORCE_MODE_MUSIC
#define OPUS_FORCE_MONO                     0U
#define OPUS_APPLICATION_TYPE               OPUS_APPLICATION_RESTRICTED_CELT
#define OPUS_DATA_RATE                      24000U
#define OPUS_SIGNAL_TYPE                    OPUS_SIGNAL_MUSIC
#define OPUS_FORCED_MODE                    MODE_CELT_ONLY
#endif

/** Set to 1 to encode mono and duplicate the channel on playback when allowed. */
#ifndef OPUS_FORCE_MONO
#define OPUS_FORCE_MONO                     0
#endif

/** Default Opus application profile used when no audio-mode override selects one. */
#ifndef OPUS_APPLICATION_TYPE
#define OPUS_APPLICATION_TYPE               OPUS_APPLICATION_VOIP
#endif

/** Target encoder bitrate in bit/s. */
#ifndef OPUS_DATA_RATE
#define OPUS_DATA_RATE                      16000
#endif

/** Expected signal type used to tune the encoder. */
#ifndef OPUS_SIGNAL_TYPE
#define OPUS_SIGNAL_TYPE                    OPUS_SIGNAL_VOICE
#endif

/** Optional maximum bandwidth hint, or 0 to leave the default behavior unchanged. */
#ifndef OPUS_MAX_BADNWIDTH
#define OPUS_MAX_BADNWIDTH                  0
#endif

/** Optional forced codec mode, or 0 to let Opus choose automatically. */
#ifndef OPUS_FORCED_MODE
#define OPUS_FORCED_MODE                    0
#endif

/** Set to 1 to suppress packets during silence detection. */
#define OPUS_SKIP_SILENCE                   0

/** Number of low-order PCM bits ignored when estimating near-silence. */
#define OPUS_NOISE_BITS                     0

// can be -32768 to 32767 inclusive,
// effective gain = pow(10, value / (20.0 * 256))
// so the value = 20 * 256 * log10(gain)
// or value = 20 * 256 * ln(gain) / ln(10)
// or value = 2223.58774734464935757184 * ln(gain)
// (giving a gain range of 0.0000003981071705535..2510757.03075091759163161049 dB)
/** Decoder output gain in Opus Q8 dB units. */
#define OPUS_DECODER_GAIN                   0

/** Set to 1 to enable variable bitrate operation. */
#define OPUS_VBR_MODE                       0

/** Set to 1 to keep VBR output inside tighter instantaneous limits. */
#define OPUS_VBR_CONSTRAINED                0

/** Forward-error-correction mode used for packet-loss recovery. */
#define OPUS_ENABLE_FEC                     0

/** Expected packet-loss percentage reported to the encoder. */
#define OPUS_PACKET_LOSS_PERC               10

/** Encoder complexity from 0 (lowest load) to 10 (highest quality). */
#define OPUS_COMPLEXITY                     0

#endif
