/***************************************************************************//**
 * @file opuscodec_config.h
 * @brief Configuration of the Opus codec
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

// other configuration options can be found in include/opus_config.h
// parameters worth checking:
//   FIXED_POINT, ENABLE_RES24
//     enable and configure fixed-point math
//     (otherwise floating-point math is in effect)
//   FLOAT_APPROX, DISABLE_FLOAT_API
//     control floating-point math
//     (compiler parameters like -ffast-math also worth checking)
//   CUSTOM_MODES, CUSTOM_MODES_ONLY, SMALL_FOOTPRINT
//     control library size/memory use

#ifndef OPUSCODEC_CONFIG__H
#define OPUSCODEC_CONFIG__H

#include <opus_defines.h>

#include "audio_config.h"

// make the FEC support dynamically configurable
#define OPUSCODEC_FEC_DYNAMIC               0U

#define OPUS_FRAME_TIME_MS                  AUDIO_BUFFER_SIZE_MS
#define OPUS_CHANNELS                       2U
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

// try to reduce the encoded frame length by downmixing and duplicating channels
#ifndef OPUS_FORCE_MONO
#define OPUS_FORCE_MONO                     0
#endif

// can be OPUS_APPLICATION_VOIP,
//        OPUS_APPLICATION_AUDIO,
//        OPUS_APPLICATION_RESTRICTED_LOWDELAY,
//        OPUS_APPLICATION_RESTRICTED_SILK,
//        OPUS_APPLICATION_RESTRICTED_CELT
#ifndef OPUS_APPLICATION_TYPE
#define OPUS_APPLICATION_TYPE               OPUS_APPLICATION_VOIP
#endif

// 24 kbps is recommended for CELT (should be at least 20 kbps for quality reasons)
// 16 kbps is recommended for SILK (should be in 12-20 kbps for quality reasons)
// might depend on the sample rate
#ifndef OPUS_DATA_RATE
#define OPUS_DATA_RATE                      16000
#endif

// can be OPUS_AUTO,
//        OPUS_SIGNAL_VOICE,
//        OPUS_SIGNAL_MUSIC
#ifndef OPUS_SIGNAL_TYPE
#define OPUS_SIGNAL_TYPE                    OPUS_SIGNAL_VOICE
#endif

// can be OPUS_BANDWIDTH_NARROWBAND,
//        OPUS_BANDWIDTH_MEDIUMBAND,
//        OPUS_BANDWIDTH_WIDEBAND,
//        OPUS_BANDWIDTH_SUPERWIDEBAND,
//        OPUS_BANDWIDTH_FULLBAND,
// or 0 to disable configuration
#ifndef OPUS_MAX_BADNWIDTH
#define OPUS_MAX_BADNWIDTH                  0
#endif

// can be MODE_HYBRID,
//        MODE_SILK_ONLY,
//        MODE_CELT_ONLY,
// or 0 to disable forcing
#ifndef OPUS_FORCED_MODE
#define OPUS_FORCED_MODE                    0
#endif

#define OPUS_SKIP_SILENCE                   0

// can be 0 to 8 inclusive,
// defines number of bits to ignore for low-amplitude noise detection
#define OPUS_NOISE_BITS                     0

// can be -32768 to 32767 inclusive,
// effective gain = pow(10, value / (20.0 * 256))
// so the value = 20 * 256 * logā”10(gain)
// or value = 20 * 256 * ln(gain) / ln(10)
// or value = 2223.58774734464935757184 * ln(gain)
// (giving a gain range of 0.0000003981071705535..2510757.03075091759163161049 dB)
#define OPUS_DECODER_GAIN                   0

#define OPUS_VBR_MODE                       0

#define OPUS_VBR_CONSTRAINED                0

// can be 0 = off,
//        1 = switch to SILK to recover,
//        2 = do not switch to SILK to recover
// actually this feature should be called BEC as it aims to reconstruct a
// previously lost packet from the data received in the future
// (unlike storing extra data to reconstruct a lost packet from the data
// collected in the past)
// this means that a delay of 1 frame is caused unless the playback has 1
// frame ahead, and the decoding process can put 0, 1 or 2 frames on the queue.
#define OPUS_ENABLE_FEC                     0

// can be 0 to 100 inclusive
#define OPUS_PACKET_LOSS_PERC               10

// can be 0 to 10 inclusive
#define OPUS_COMPLEXITY                     0

#endif
