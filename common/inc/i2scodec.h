/***************************************************************************//**
 * @file i2scodec.h
 * @brief External I2S codec interface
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

#ifndef I2SCODEC__H
#define I2SCODEC__H

#include <stdbool.h>
#include <stdint.h>

#if defined(__cplusplus)
extern "C" {
#endif

/**
 * @addtogroup i2scodec External Codec Interface
 * @{
 */

/***************************************************************************//**
 * @brief Generic behavior contract for unsupported features.
 *
 * To keep upper layers codec-agnostic, unsupported APIs should follow these
 * rules:
 * - setters should return `true` and perform no hardware changes unless a
 *   request is explicitly invalid for the active codec.
 * - getters should return neutral defaults (muted/disabled/off/0 cB), and
 *   return `true` unless called with invalid output pointers.
 ******************************************************************************/

/**
 * @brief Active codec backend type.
 */
typedef enum i2scodec_type {
  I2SCODEC_TYPE_MAX9867 = 0, ///< MAX9867 backend.
  I2SCODEC_TYPE_TAS2505,     ///< TAS2505 backend.

  I2SCODEC_TYPE__COUNT,      ///< Number of supported backend identifiers.
} i2scodec_type_t;

/// Codec supports line-input source selection.
#define I2SCODEC_CAP_HAS_ADC_INPUT          (1U << 0U)
#define I2SCODEC_CAP_HAS_SOURCE_MIXER       (1U << 1U)
/// Codec supports line-input source selection.
#define I2SCODEC_CAP_HAS_SOURCE_LINE_IN     (1U << 2U)
/// Codec supports analog microphone source selection.
#define I2SCODEC_CAP_HAS_SOURCE_ANALOG_MIC  (1U << 3U)
/// Codec supports digital microphone source selection.
#define I2SCODEC_CAP_HAS_SOURCE_DIGITAL_MIC (1U << 4U)
/// Codec exposes true stereo output controls.
#define I2SCODEC_CAP_IS_STEREO              (1U << 5U)
/// Codec has dedicated secondary output controls.
#define I2SCODEC_CAP_HAS_SECONDARY_OUTPUT   (1U << 6U)

/**
 * @brief Codec analog/digital mixer input source selection.
 */
typedef enum i2scodec_mixer_source {
  CODEC_SOURCE_DISABLED,           ///< Disable the mixer input path.
  CODEC_SOURCE_LINE_IN,            ///< Use line input only.
  CODEC_SOURCE_ANALOG_MIC,         ///< Use analog microphone input only.
  CODEC_SOURCE_LINE_IN_ANALOG_MIC, ///< Mix line input with analog microphone input.
  CODEC_SOURCE_DIGITAL_MIC,        ///< Use digital microphone input.

  CODEC_SOURCE__COUNT,             ///< Number of supported mixer source configurations.
} i2scodec_mixer_source_t;

/***************************************************************************//**
 * @brief Canonical mixer source names indexed by `i2scodec_mixer_source_t`.
 *
 * The command-line interface uses these names for both parsing and printing.
 ******************************************************************************/
extern const char * const i2scodec_mixer_source_names[CODEC_SOURCE__COUNT];

/***************************************************************************//**
 * @brief Get active codec backend type.
 *
 * @param[out] type Active backend type.
 *
 * @return `true` when backend type is returned successfully, `false`
 *         otherwise.
 ******************************************************************************/
bool i2scodec_get_codec_type(i2scodec_type_t *type);

/***************************************************************************//**
 * @brief Get active codec capability flags.
 *
 * @param[out] capabilities Bitwise OR of `I2SCODEC_CAP_*` flags.
 *
 * @return `true` when capability flags are returned successfully, `false`
 *         otherwise.
 ******************************************************************************/
bool i2scodec_get_capabilities(uint32_t *capabilities);

/***************************************************************************//**
 * @brief Set codec left and right mixer sources to the same configuration.
 *
 * @param[in] left_source Left mixer source configuration.
 * @param[in] right_source Right mixer source configuration.
 *
 * @return `true` when both mixer sources are programmed successfully, `false`
 *         otherwise.
 *
 * @note The functions controlling the I2S codec are not concurrency-safe.
 *       If concurrency-safety is a must, all operations shall be serialized
 *       by the callers with explicit locking.
 ******************************************************************************/
bool i2scodec_set_mixer_source(i2scodec_mixer_source_t left_source,
                               i2scodec_mixer_source_t right_source);

/***************************************************************************//**
 * @brief Get left and right codec mixer source.
 *
 * Reads both mixer sources and returns the source for both channels.
 *
 * @param[out] left_source Left mixer source configuration.
 * @param[out] right_source Right mixer source configuration.
 *
 * @return `true` when both channels are read successfully, `false`
 *         otherwise.
 *
 * @note The functions controlling the I2S codec are not concurrency-safe.
 *       If concurrency-safety is a must, all operations shall be serialized
 *       by the callers with explicit locking.
 ******************************************************************************/
bool i2scodec_get_mixer_source(i2scodec_mixer_source_t *left_source,
                               i2scodec_mixer_source_t *right_source);

/***************************************************************************//**
 * @brief Initialize and configure the external I2S codec.
 *
 * @param[in] mclk_freq Main clock frequency in Hz.
 * @param[in] bclk_freq Bit clock frequency in Hz.
 * @param[in] lrclk_freq LRCLK/sample-rate frequency in Hz.
 * @param[in] leader `true` when codec shall operate as I2S leader.
 *
 * @return `true` on successful codec detection and configuration, `false`
 *         otherwise.
 *
 * @note The functions controlling the I2S codec are not concurrency-safe.
 *       If concurrency-safety is a must, all operations shall be serialized
 *       by the callers with explicit locking.
 ******************************************************************************/
bool i2scodec_init(unsigned int mclk_freq, unsigned int bclk_freq, unsigned int lrclk_freq,
                   bool leader);

/***************************************************************************//**
 * @brief Deinitialize and power off the external I2S codec.
 *
 * @return `true` on successful codec deinitialization, `false`
 *         otherwise.
 *
 * @note The functions controlling the I2S codec are not concurrency-safe.
 *       If concurrency-safety is a must, all operations shall be serialized
 *       by the callers with explicit locking.
 ******************************************************************************/
bool i2scodec_deinit(void);

/***************************************************************************//**
 * @brief Quantize codec master output volume request.
 *
 * Snaps the requested master output volume values to the codec-supported
 * canonical levels.
 *
 * @param[in,out] left_cB Requested left-channel volume in cB (0.1 dB units),
 *   replaced with the quantized value on success.
 * @param[in,out] right_cB Requested right-channel volume in cB (0.1 dB units),
 *   replaced with the quantized value on success.
 *
 * @return `true` when both values are quantized successfully, `false`
 *         otherwise.
 *
 * @note This helper does not access hardware and is safe to call from
 *       interrupt context.
 ******************************************************************************/
bool i2scodec_quantize_master_volume(int16_t *left_cB, int16_t *right_cB);

/***************************************************************************//**
 * @brief Step codec master output volume to the next supported level.
 *
 * Advances the provided canonical master volume values in the direction of
 * `amount_cB` while trying to preserve the left-right balance. When both
 * channels can move, the helper guarantees a change to at least the next
 * supported codec level and may overshoot the requested cB amount to stay on
 * a valid hardware setting. If one channel is already pinned at the boundary,
 * the helper preserves the original values for both channels.
 *
 * @param[in] amount_cB Signed requested delta in cB (0.1 dB units). Positive
 *   values increase the volume, negative values decrease it, and zero leaves
 *   the values unchanged.
 * @param[in,out] left_cB Canonical left-channel master volume in cB, replaced
 *   with the stepped value on success.
 * @param[in,out] right_cB Canonical right-channel master volume in cB,
 *   replaced with the stepped value on success.
 *
 * @return `true` when the values are processed successfully, `false`
 *         otherwise.
 *
 * @note This helper does not access hardware and is safe to call from
 *       interrupt context.
 ******************************************************************************/
bool i2scodec_step_master_volume(int16_t amount_cB, int16_t *left_cB, int16_t *right_cB);

/***************************************************************************//**
 * @brief Apply codec master output volume.
 *
 * Programs already-quantized master output volume values to the codec.
 *
 * @param[in] left_cB Canonical left-channel volume in cB (0.1 dB units).
 * @param[in] right_cB Canonical right-channel volume in cB (0.1 dB units).
 *
 * @return `true` when both channels are programmed successfully, `false`
 *         otherwise.
 *
 * @note The functions controlling the I2S codec are not concurrency-safe.
 *       If concurrency-safety is a must, all operations shall be serialized
 *       by the callers with explicit locking.
 ******************************************************************************/
bool i2scodec_apply_master_volume(int16_t left_cB, int16_t right_cB);

/***************************************************************************//**
 * @brief Set codec master output volume.
 *
 * Quantizes the requested master output volume values and applies them to the
 * codec.
 *
 * @param[in] left_cB Requested left-channel volume in cB (0.1 dB units).
 * @param[in] right_cB Requested right-channel volume in cB (0.1 dB units).
 *
 * @return `true` when both channels are programmed successfully, `false`
 *         otherwise.
 *
 * @note The functions controlling the I2S codec are not concurrency-safe.
 *       If concurrency-safety is a must, all operations shall be serialized
 *       by the callers with explicit locking.
 ******************************************************************************/
bool i2scodec_set_master_volume(int16_t left_cB, int16_t right_cB);

/***************************************************************************//**
 * @brief Get codec master output volume.
 *
 * @param[out] left_cB Left-channel volume in cB (0.1 dB units).
 * @param[out] right_cB Right-channel volume in cB (0.1 dB units).
 *
 * @return `true` when both channel values are read successfully, `false`
 *         otherwise.
 *
 * @note The functions controlling the I2S codec are not concurrency-safe.
 *       If concurrency-safety is a must, all operations shall be serialized
 *       by the callers with explicit locking.
 ******************************************************************************/
bool i2scodec_get_master_volume(int16_t *left_cB, int16_t *right_cB);

/***************************************************************************//**
 * @brief Get codec master output volume range.
 *
 * @param[out] min_cB Minimum volume in cB (0.1 dB units).
 * @param[out] max_cB Maximum volume in cB (0.1 dB units).
 *
 * @return `true` when the limits are reported successfully, `false`
 *         otherwise.
 *
 * @note The functions controlling the I2S codec are not concurrency-safe.
 *       If concurrency-safety is a must, all operations shall be serialized
 *       by the callers with explicit locking.
 ******************************************************************************/
bool i2scodec_get_master_volume_range(int16_t *min_cB, int16_t *max_cB);

/***************************************************************************//**
 * @brief Set codec master output mute state.
 *
 * @param[in] mute_left `true` to mute left output, `false` to unmute.
 * @param[in] mute_right `true` to mute right output, `false` to unmute.
 *
 * @return `true` when both channel mute states are programmed successfully,
 *         `false` otherwise.
 *
 * @note The functions controlling the I2S codec are not concurrency-safe.
 *       If concurrency-safety is a must, all operations shall be serialized
 *       by the callers with explicit locking.
 ******************************************************************************/
bool i2scodec_set_master_mute(bool mute_left, bool mute_right);

/***************************************************************************//**
 * @brief Get codec master output mute state.
 *
 * @param[out] mute_left Left output mute state.
 * @param[out] mute_right Right output mute state.
 *
 * @return `true` when both channel mute states are read successfully, `false`
 *         otherwise.
 *
 * @note The functions controlling the I2S codec are not concurrency-safe.
 *       If concurrency-safety is a must, all operations shall be serialized
 *       by the callers with explicit locking.
 ******************************************************************************/
bool i2scodec_get_master_mute(bool *mute_left, bool *mute_right);

/***************************************************************************//**
 * @brief Set codec secondary output volume.
 *
 * @param[in] left_cB Requested left-channel volume in cB (0.1 dB units).
 * @param[in] right_cB Requested right-channel volume in cB (0.1 dB units).
 *
 * @return `true` when both channels are programmed successfully, `false`
 *         otherwise.
 *
 * @note The functions controlling the I2S codec are not concurrency-safe.
 *       If concurrency-safety is a must, all operations shall be serialized
 *       by the callers with explicit locking.
 ******************************************************************************/
bool i2scodec_set_secondary_volume(int16_t left_cB, int16_t right_cB);

/***************************************************************************//**
 * @brief Get codec secondary output volume.
 *
 * @param[out] left_cB Left-channel volume in cB (0.1 dB units).
 * @param[out] right_cB Right-channel volume in cB (0.1 dB units).
 *
 * @return `true` when both channel values are read successfully, `false`
 *         otherwise.
 *
 * @note The functions controlling the I2S codec are not concurrency-safe.
 *       If concurrency-safety is a must, all operations shall be serialized
 *       by the callers with explicit locking.
 ******************************************************************************/
bool i2scodec_get_secondary_volume(int16_t *left_cB, int16_t *right_cB);

/***************************************************************************//**
 * @brief Set codec secondary output mute state.
 *
 * @param[in] mute_left `true` to mute left output, `false` to unmute.
 * @param[in] mute_right `true` to mute right output, `false` to unmute.
 *
 * @return `true` when both channel mute states are programmed successfully,
 *         `false` otherwise.
 *
 * @note The functions controlling the I2S codec are not concurrency-safe.
 *       If concurrency-safety is a must, all operations shall be serialized
 *       by the callers with explicit locking.
 ******************************************************************************/
bool i2scodec_set_secondary_mute(bool mute_left, bool mute_right);

/***************************************************************************//**
 * @brief Get codec secondary output mute state.
 *
 * @param[out] mute_left Left output mute state.
 * @param[out] mute_right Right output mute state.
 *
 * @return `true` when both channel mute states are read successfully, `false`
 *         otherwise.
 *
 * @note The functions controlling the I2S codec are not concurrency-safe.
 *       If concurrency-safety is a must, all operations shall be serialized
 *       by the callers with explicit locking.
 ******************************************************************************/
bool i2scodec_get_secondary_mute(bool *mute_left, bool *mute_right);

/***************************************************************************//**
 * @brief Set codec line-input gain.
 *
 * @param[in] left_cB Requested left line-input gain in cB (0.1 dB units).
 * @param[in] right_cB Requested right line-input gain in cB (0.1 dB units).
 *
 * @return `true` when both channels are programmed successfully, `false`
 *         otherwise.
 *
 * @note The functions controlling the I2S codec are not concurrency-safe.
 *       If concurrency-safety is a must, all operations shall be serialized
 *       by the callers with explicit locking.
 ******************************************************************************/
bool i2scodec_set_line_volume(int16_t left_cB, int16_t right_cB);

/***************************************************************************//**
 * @brief Get codec line-input gain.
 *
 * @param[out] left_cB Left line-input gain in cB (0.1 dB units).
 * @param[out] right_cB Right line-input gain in cB (0.1 dB units).
 *
 * @return `true` when both channel values are read successfully, `false`
 *         otherwise.
 *
 * @note The functions controlling the I2S codec are not concurrency-safe.
 *       If concurrency-safety is a must, all operations shall be serialized
 *       by the callers with explicit locking.
 ******************************************************************************/
bool i2scodec_get_line_volume(int16_t *left_cB, int16_t *right_cB);

/***************************************************************************//**
 * @brief Set codec line-input mute state.
 *
 * @param[in] mute_left `true` to mute left line input, `false` to unmute.
 * @param[in] mute_right `true` to mute right line input, `false` to unmute.
 *
 * @return `true` when both channel mute states are programmed successfully,
 *         `false` otherwise.
 *
 * @note This function has no effect and silently ignored intentionally if
 *       the line input is not powered, or the muted state is going to be kept.
 *
 * @note The functions controlling the I2S codec are not concurrency-safe.
 *       If concurrency-safety is a must, all operations shall be serialized
 *       by the callers with explicit locking.
 ******************************************************************************/
bool i2scodec_set_line_mute(bool mute_left, bool mute_right);

/***************************************************************************//**
 * @brief Get codec line-input mute state.
 *
 * @param[out] mute_left Left line-input mute state.
 * @param[out] mute_right Right line-input mute state.
 *
 * @return `true` when both channel mute states are read successfully, `false`
 *         otherwise.
 *
 * @note The functions controlling the I2S codec are not concurrency-safe.
 *       If concurrency-safety is a must, all operations shall be serialized
 *       by the callers with explicit locking.
 ******************************************************************************/
bool i2scodec_get_line_mute(bool *mute_left, bool *mute_right);

/***************************************************************************//**
 * @brief Set codec ADC volume.
 *
 * @param[in] left_cB Requested left ADC volume in cB (0.1 dB units).
 * @param[in] right_cB Requested right ADC volume in cB (0.1 dB units).
 *
 * @return `true` when both channels are programmed successfully, `false`
 *         otherwise.
 *
 * @note The functions controlling the I2S codec are not concurrency-safe.
 *       If concurrency-safety is a must, all operations shall be serialized
 *       by the callers with explicit locking.
 ******************************************************************************/
bool i2scodec_set_adc_volume(int16_t left_cB, int16_t right_cB);

/***************************************************************************//**
 * @brief Set codec left ADC volume.
 *
 * @param[in] left_cB Requested left ADC volume in cB (0.1 dB units).
 *
 * @return `true` when left channel is programmed successfully, `false`
 *         otherwise.
 *
 * @note The functions controlling the I2S codec are not concurrency-safe.
 *       If concurrency-safety is a must, all operations shall be serialized
 *       by the callers with explicit locking.
 ******************************************************************************/
bool i2scodec_set_left_adc_volume(int16_t left_cB);

/***************************************************************************//**
 * @brief Set codec right ADC volume.
 *
 * @param[in] right_cB Requested right ADC volume in cB (0.1 dB units).
 *
 * @return `true` when right channel is programmed successfully, `false`
 *         otherwise.
 *
 * @note The functions controlling the I2S codec are not concurrency-safe.
 *       If concurrency-safety is a must, all operations shall be serialized
 *       by the callers with explicit locking.
 ******************************************************************************/
bool i2scodec_set_right_adc_volume(int16_t right_cB);

/***************************************************************************//**
 * @brief Get codec ADC volume.
 *
 * @param[out] left_cB Left ADC volume in cB (0.1 dB units).
 * @param[out] right_cB Right ADC volume in cB (0.1 dB units).
 *
 * @return `true` when both channel values are read successfully, `false`
 *         otherwise.
 *
 * @note The functions controlling the I2S codec are not concurrency-safe.
 *       If concurrency-safety is a must, all operations shall be serialized
 *       by the callers with explicit locking.
 ******************************************************************************/
bool i2scodec_get_adc_volume(int16_t *left_cB, int16_t *right_cB);

/***************************************************************************//**
 * @brief Get codec left ADC volume.
 *
 * @param[out] left_cB Left ADC volume in cB (0.1 dB units).
 *
 * @return `true` when left channel value is read successfully, `false`
 *         otherwise.
 *
 * @note The functions controlling the I2S codec are not concurrency-safe.
 *       If concurrency-safety is a must, all operations shall be serialized
 *       by the callers with explicit locking.
 ******************************************************************************/
bool i2scodec_get_left_adc_volume(int16_t *left_cB);

/***************************************************************************//**
 * @brief Get codec right ADC volume.
 *
 * @param[out] right_cB Right ADC volume in cB (0.1 dB units).
 *
 * @return `true` when right channel value is read successfully, `false`
 *         otherwise.
 *
 * @note The functions controlling the I2S codec are not concurrency-safe.
 *       If concurrency-safety is a must, all operations shall be serialized
 *       by the callers with explicit locking.
 ******************************************************************************/
bool i2scodec_get_right_adc_volume(int16_t *right_cB);

/***************************************************************************//**
 * @brief Turn both ADC channels on/off
 *
 * @param[in] left_on True if turning left ADC channel on.
 * @param[in] right_on True if turning right ADC channel on.
 *
 * @return `true` when both ADC channels power turned on/off successfully, `false`
 *         otherwise.
 *
 * @note Turning the right ADC channel on automatically enforces turning the
 *       left ADC channel on.
 *
 * @note The functions controlling the I2S codec are not concurrency-safe.
 *       If concurrency-safety is a must, all operations shall be serialized
 *       by the callers with explicit locking.
 ******************************************************************************/
bool i2scodec_set_adc_power(bool left_on, bool right_on);

/***************************************************************************//**
 * @brief Get the power state for both ADC channels
 *
 * @param[out] left_on True if left ADC channel is turned on.
 * @param[out] right_on True if right ADC channel is turned on.
 *
 * @return `true` when both ADC channels power retrieved successfully, `false`
 *         otherwise.
 *
 * @note The functions controlling the I2S codec are not concurrency-safe.
 *       If concurrency-safety is a must, all operations shall be serialized
 *       by the callers with explicit locking.
 ******************************************************************************/
bool i2scodec_get_adc_power(bool *left_on, bool *right_on);

/***************************************************************************//**
 * @brief Turn the left line channel on/off
 *
 * @param[in] on True if turning on.
 *
 * @return `true` when left line channel power turned on/off successfully, `false`
 *         otherwise.
 *
 * @note The functions controlling the I2S codec are not concurrency-safe.
 *       If concurrency-safety is a must, all operations shall be serialized
 *       by the callers with explicit locking.
 *
 * @note Before turning off the line input, it is muted to avoid noise. After
 *       turning it back on, the line input shall be unmuted explicitly.
 ******************************************************************************/
bool i2scodec_set_left_line_power(bool on);

/***************************************************************************//**
 * @brief Turn the right line channel on/off
 *
 * @param[in] on True if turning on.
 *
 * @return `true` when right line channel power turned on/off successfully, `false`
 *         otherwise.
 *
 * @note The functions controlling the I2S codec are not concurrency-safe.
 *       If concurrency-safety is a must, all operations shall be serialized
 *       by the callers with explicit locking.
 *
 * @note Before turning off the line input, it is muted to avoid noise. After
 *       turning it back on, the line input shall be unmuted explicitly.
 ******************************************************************************/
bool i2scodec_set_right_line_power(bool on);

/***************************************************************************//**
 * @brief Turn both line channels on/off
 *
 * @param[in] left_on True if turning left line channel on.
 * @param[in] right_on True if turning right line channel on.
 *
 * @return `true` when both line channels power turned on/off successfully, `false`
 *         otherwise.
 *
 * @note The functions controlling the I2S codec are not concurrency-safe.
 *       If concurrency-safety is a must, all operations shall be serialized
 *       by the callers with explicit locking.
 *
 * @note Before turning off the line inputs, they are muted to avoid noise. After
 *       turning them back on, the line inputs shall be unmuted explicitly.
 ******************************************************************************/
bool i2scodec_set_line_power(bool left_on, bool right_on);

/***************************************************************************//**
 * @brief Get the left line channel power state
 *
 * @param[out] on True if turned on.
 *
 * @return `true` when left line channel power retrieved successfully, `false`
 *         otherwise.
 *
 * @note The functions controlling the I2S codec are not concurrency-safe.
 *       If concurrency-safety is a must, all operations shall be serialized
 *       by the callers with explicit locking.
 ******************************************************************************/
bool i2scodec_get_left_line_power(bool *on);

/***************************************************************************//**
 * @brief Get the right line channel power state
 *
 * @param[out] on True if turned on.
 *
 * @return `true` when right line channel power retrieved successfully, `false`
 *         otherwise.
 *
 * @note The functions controlling the I2S codec are not concurrency-safe.
 *       If concurrency-safety is a must, all operations shall be serialized
 *       by the callers with explicit locking.
 ******************************************************************************/
bool i2scodec_get_right_line_power(bool *on);

/***************************************************************************//**
 * @brief Get the power state for both line channels
 *
 * @param[out] left_on True if left line channel is turned on.
 * @param[out] right_on True if right line channel is turned on.
 *
 * @return `true` when both line channels power retrieved successfully, `false`
 *         otherwise.
 *
 * @note The functions controlling the I2S codec are not concurrency-safe.
 *       If concurrency-safety is a must, all operations shall be serialized
 *       by the callers with explicit locking.
 ******************************************************************************/
bool i2scodec_get_line_power(bool *left_on, bool *right_on);

/***************************************************************************//**
 * @brief Set codec left microphone volume.
 *
 * @param[in] left_cB Requested left microphone volume in cB (0.1 dB units).
 *                    Supported range is 0..500 cB.
 *
 * @return `true` when left microphone gain is programmed successfully, `false`
 *         otherwise.
 *
 * @note The functions controlling the I2S codec are not concurrency-safe.
 *       If concurrency-safety is a must, all operations shall be serialized
 *       by the callers with explicit locking.
 ******************************************************************************/
bool i2scodec_set_left_mic_volume(int16_t left_cB);

/***************************************************************************//**
 * @brief Set codec right microphone volume.
 *
 * @param[in] right_cB Requested right microphone volume in cB (0.1 dB units).
 *                     Supported range is 0..500 cB.
 *
 * @return `true` when right microphone gain is programmed successfully, `false`
 *         otherwise.
 *
 * @note The functions controlling the I2S codec are not concurrency-safe.
 *       If concurrency-safety is a must, all operations shall be serialized
 *       by the callers with explicit locking.
 ******************************************************************************/
bool i2scodec_set_right_mic_volume(int16_t right_cB);

/***************************************************************************//**
 * @brief Get codec left microphone volume.
 *
 * @param[out] left_cB Left microphone volume in cB (0.1 dB units).
 *
 * @return `true` when the left microphone value is read successfully, `false`
 *         otherwise.
 *
 * @note The functions controlling the I2S codec are not concurrency-safe.
 *       If concurrency-safety is a must, all operations shall be serialized
 *       by the callers with explicit locking.
 ******************************************************************************/
bool i2scodec_get_left_mic_volume(int16_t *left_cB);

/***************************************************************************//**
 * @brief Get codec right microphone volume.
 *
 * @param[out] right_cB Right microphone volume in cB (0.1 dB units).
 *
 * @return `true` when the right microphone value is read successfully, `false`
 *         otherwise.
 *
 * @note The functions controlling the I2S codec are not concurrency-safe.
 *       If concurrency-safety is a must, all operations shall be serialized
 *       by the callers with explicit locking.
 ******************************************************************************/
bool i2scodec_get_right_mic_volume(int16_t *right_cB);

/***************************************************************************//**
 * @brief Get left microphone preamplifier enable state.
 *
 * @param[out] enabled `true` when left microphone preamplifier is enabled,
 *                     `false` when it is disabled.
 *
 * @return `true` when the left microphone state is read successfully, `false`
 *         otherwise.
 *
 * @note The functions controlling the I2S codec are not concurrency-safe.
 *       If concurrency-safety is a must, all operations shall be serialized
 *       by the callers with explicit locking.
 ******************************************************************************/
bool i2scodec_get_left_mic_power(bool *enabled);

/***************************************************************************//**
 * @brief Get right microphone preamplifier enable state.
 *
 * @param[out] enabled `true` when right microphone preamplifier is enabled,
 *                     `false` when it is disabled.
 *
 * @return `true` when the right microphone state is read successfully, `false`
 *         otherwise.
 *
 * @note The functions controlling the I2S codec are not concurrency-safe.
 *       If concurrency-safety is a must, all operations shall be serialized
 *       by the callers with explicit locking.
 ******************************************************************************/
bool i2scodec_get_right_mic_power(bool *enabled);

/***************************************************************************//**
 * @brief Control the left microphone preamplifier power.
 *
 * @param[in] enabled  `true` to enable the power of the left analog microphone
 *                      preamplifier.
 *
 * @return `true` when the left microphone power state is updated successfully,
 *         `false` otherwise.
 *
 * @note The functions controlling the I2S codec are not concurrency-safe.
 *       If concurrency-safety is a must, all operations shall be serialized
 *       by the callers with explicit locking.
 ******************************************************************************/
bool i2scodec_set_left_mic_power(bool enabled);

/***************************************************************************//**
 * @brief Control the right microphone preamplifier power.
 *
 * @param[in] enabled  `true` to enable the power of the right analog microphone
 *                      preamplifier.
 *
 * @return `true` when the right microphone power state is updated successfully,
 *         `false` otherwise.
 *
 * @note The functions controlling the I2S codec are not concurrency-safe.
 *       If concurrency-safety is a must, all operations shall be serialized
 *       by the callers with explicit locking.
 ******************************************************************************/
bool i2scodec_set_right_mic_power(bool enabled);

/***************************************************************************//**
 * @brief Set codec DAC volume.
 *
 * @param[in] volume_cB Requested DAC volume in cB (0.1 dB units).
 *
 * @return `true` when DAC volume is programmed successfully, `false`
 *         otherwise.
 *
 * @note The functions controlling the I2S codec are not concurrency-safe.
 *       If concurrency-safety is a must, all operations shall be serialized
 *       by the callers with explicit locking.
 ******************************************************************************/
bool i2scodec_set_dac_volume(int16_t volume_cB);

/***************************************************************************//**
 * @brief Get codec DAC volume.
 *
 * @param[out] volume_cB DAC volume in cB (0.1 dB units).
 *
 * @return `true` when DAC volume is read successfully, `false` otherwise.
 *
 * @note The functions controlling the I2S codec are not concurrency-safe.
 *       If concurrency-safety is a must, all operations shall be serialized
 *       by the callers with explicit locking.
 ******************************************************************************/
bool i2scodec_get_dac_volume(int16_t *volume_cB);

/***************************************************************************//**
 * @brief Set codec DAC mute state.
 *
 * @param[in] mute `true` to mute DAC output, `false` to unmute.
 *
 * @return `true` when DAC mute state is programmed successfully, `false`
 *         otherwise.
 *
 * @note The functions controlling the I2S codec are not concurrency-safe.
 *       If concurrency-safety is a must, all operations shall be serialized
 *       by the callers with explicit locking.
 ******************************************************************************/
bool i2scodec_set_dac_mute(bool mute);

/***************************************************************************//**
 * @brief Get codec DAC mute state.
 *
 * @param[out] mute DAC mute state.
 *
 * @return `true` when DAC mute state is read successfully, `false` otherwise.
 *
 * @note The functions controlling the I2S codec are not concurrency-safe.
 *       If concurrency-safety is a must, all operations shall be serialized
 *       by the callers with explicit locking.
 ******************************************************************************/
bool i2scodec_get_dac_mute(bool *mute);

/** @} */ // end of group i2scodec

#if defined(__cplusplus)
}
#endif

#endif /* I2SCODEC__H */
