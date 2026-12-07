/***************************************************************************//**
 * @file max9867.h
 * @brief Driver for MAX9867 external I2S codec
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

#ifndef MAX9867__H
#define MAX9867__H

#if defined(__cplusplus)
extern "C" {
#endif

/**
 * @addtogroup MAX9867 Driver for MAX9867 I2S Codec
 * @{
 */

#define MAX9867_MCLK_FREQ_MIN               10000000U
#define MAX9867_MCLK_FREQ_MAX               60000000U
#define MAX9867_LRCLK_FREQ_MIN              8000U
#define MAX9867_LRCLK_FREQ_MAX              48000U

#define MAX9867_DEV_ADDR                    0x18U

#define MAX9867_REG_STATUS                  0x00U
#define MAX9867_STATUS_CLD                  (1U << 7U)
#define MAX9867_STATUS_SLD                  (1U << 6U)
#define MAX9867_STATUS_ULK                  (1U << 5U)
#define MAX9867_STATUS_JDET                 (1U << 1U)

#define MAX9867_REG_JACKSENSE               0x01U
#define MAX9867_JACKSENSE_LSNS              (1U << 7U)
#define MAX9867_JACKSENSE_JKSNS             (1U << 6U)
#define MAX9867_JACKSENSE_JKMIC             (1U << 5U)

#define MAX9867_REG_AUXH                    0x02U
#define MAX9867_REG_AUXL                    0x03U

#define MAX9867_REG_INTREN                  0x04U
#define MAX9867_INTREN_nSDODLY              (1U << 2U)

#define MAX9867_REG_SYSCLK                  0x05U
#define MAX9867_SYSCLK_PSCLK_SHIFT          4U
#define MAX9867_SYSCLK_PSCLK_MASK           0x03U
#define MAX9867_SYSCLK_PSCLK(n)             (((n) & MAX9867_SYSCLK_PSCLK_MASK) << MAX9867_SYSCLK_PSCLK_SHIFT)
#define MAX9867_SYSCLK_PSCLK_VAL(reg)       (((reg) >> MAX9867_SYSCLK_PSCLK_SHIFT) & MAX9867_SYSCLK_PSCLK_MASK)
/** @brief SYSCLK prescaler values used with `MAX9867_SYSCLK_PSCLK()`. */
#define MAX9867_SYSCLK_PSCLK_DISABLE        0x00U ///< Disable PSCLK generation.
#define MAX9867_SYSCLK_PSCLK_DIV1           0x01U ///< PCLK = MCLK / 1.
#define MAX9867_SYSCLK_PSCLK_DIV1_LIMIT     20000000U
#define MAX9867_SYSCLK_PSCLK_DIV2           0x02U ///< PCLK = MCLK / 2.
#define MAX9867_SYSCLK_PSCLK_DIV2_LIMIT     40000000U
#define MAX9867_SYSCLK_PSCLK_DIV4           0x03U ///< PCLK = MCLK / 4.
#define MAX9867_SYSCLK_PSCLK_DIV4_LIMIT     60000000U
#define MAX9867_SYSCLK_FREQ_SHIFT           0U
#define MAX9867_SYSCLK_FREQ_MASK            0x0FU
#define MAX9867_SYSCLK_FREQ(n)              (((n) & MAX9867_SYSCLK_FREQ_MASK) << MAX9867_SYSCLK_FREQ_SHIFT)
#define MAX9867_SYSCLK_FREQ_VAL(reg)        (((reg) >> MAX9867_SYSCLK_FREQ_SHIFT) & MAX9867_SYSCLK_FREQ_MASK)
/** @brief Fixed SYSCLK profile values used with `MAX9867_SYSCLK_FREQ()`. */
#define MAX9867_SYSCLK_FREQ_NORMAL              0x00U ///< Use normal programmable clocking mode.
#define MAX9867_SYSCLK_FREQ_12MHz_8kHz_1500     0x08U ///< Fixed profile: 12 MHz / 8 kHz / 1500.
#define MAX9867_SYSCLK_FREQ_12MHz_16kHz_750     0x09U ///< Fixed profile: 12 MHz / 16 kHz / 750.
#define MAX9867_SYSCLK_FREQ_13MHz_8kHz_1625     0x0AU ///< Fixed profile: 13 MHz / 8 kHz / 1625.
#define MAX9867_SYSCLK_FREQ_13MHz_16kHz_812p5   0x0BU ///< Fixed profile: 13 MHz / 16 kHz / 812.5.
#define MAX9867_SYSCLK_FREQ_16MHz_8kHz_2000     0x0CU ///< Fixed profile: 16 MHz / 8 kHz / 2000.
#define MAX9867_SYSCLK_FREQ_16MHz_16kHz_1000    0x0DU ///< Fixed profile: 16 MHz / 16 kHz / 1000.
#define MAX9867_SYSCLK_FREQ_19p2MHz_8kHz_2400   0x0EU ///< Fixed profile: 19.2 MHz / 8 kHz / 2400.
#define MAX9867_SYSCLK_FREQ_19p2MHz_16kHz_1200  0x0FU ///< Fixed profile: 19.2 MHz / 16 kHz / 1200.
#define MAX9867_PCLK_FREQ_12MHz             12000000U
#define MAX9867_PCLK_FREQ_13MHz             13000000U
#define MAX9867_PCLK_FREQ_16MHz             16000000U
#define MAX9867_PCLK_FREQ_19p2MHz           19200000U
#define MAX9867_LRCLK_FREQ_8kHz             8000U
#define MAX9867_LRCLK_FREQ_16kHz            16000U

#define MAX9867_REG_AUDIOCLKH               0x06U
#define MAX9867_AUDIOCLKH_PLL               (1U << 7U)
#define MAX9867_AUDIOCLKH_NIH_SHIFT         0U
#define MAX9867_AUDIOCLKH_NIH_MASK          0x7FU
#define MAX9867_AUDIOCLKH_NIH(n)            (((n) & MAX9867_AUDIOCLKH_NIH_MASK) << MAX9867_AUDIOCLKH_NIH_SHIFT)
#define MAX9867_AUDIOCLKH_NIH_VAL(reg)      (((reg) >> MAX9867_AUDIOCLKH_NIH_SHIFT) & MAX9867_AUDIOCLKH_NIH_MASK)

#define MAX9867_REG_AUDIOCLKL               0x07U
#define MAX9867_AUDIOCLKL_RLK               (1U << 0U)

#define MAX9867_REG_INTF0                   0x08U
#define MAX9867_INTF0_MAS                   (1U << 7U)
#define MAX9867_INTF0_WCI                   (1U << 6U)
#define MAX9867_INTF0_BCI                   (1U << 5U)
#define MAX9867_INTF0_DLY                   (1U << 4U)
#define MAX9867_INTF0_HIZOFF                (1U << 3U)
#define MAX9867_INTF0_TDM                   (1U << 2U)

#define MAX9867_REG_INTF1                   0x09U
#define MAX9867_INTF1_LVOLFIX               (1U << 4U)
#define MAX9867_INTF1_DMONO                 (1U << 3U)
#define MAX9867_INTF1_BSEL_SHIFT            0U
#define MAX9867_INTF1_BSEL_MASK             0x07U
#define MAX9867_INTF1_BSEL(n)               (((n) & MAX9867_INTF1_BSEL_MASK) << MAX9867_INTF1_BSEL_SHIFT)
#define MAX9867_INTF1_BSEL_VAL(reg)         (((reg) >> MAX9867_INTF1_BSEL_SHIFT) & MAX9867_INTF1_BSEL_MASK)
/** @brief BCLK source ratio values used with `MAX9867_INTF1_BSEL()`. */
#define MAX9867_INTF1_BSEL_OFF              0x00U ///< Disable BCLK output/source.
#define MAX9867_INTF1_BSEL_64x_LRCLK        0x01U ///< BCLK = 64 x LRCLK.
#define MAX9867_INTF1_BSEL_48x_LRCLK        0x02U ///< BCLK = 48 x LRCLK.
#define MAX9867_INTF1_BSEL_PCLK_DIV2        0x04U ///< BCLK = PCLK / 2.
#define MAX9867_INTF1_BSEL_PCLK_DIV4        0x05U ///< BCLK = PCLK / 4.
#define MAX9867_INTF1_BSEL_PCLK_DIV8        0x06U ///< BCLK = PCLK / 8.
#define MAX9867_INTF1_BSEL_PCLK_DIV16       0x07U ///< BCLK = PCLK / 16.

#define MAX9867_REG_FILT                    0x0AU
#define MAX9867_FILT_MODE_IIR               (0U << 7U)
#define MAX9867_FILT_MODE_FIR               (1U << 7U)
#define MAX9867_FILT_AVFLT_SHIFT            4U
#define MAX9867_FILT_AVFLT_MASK             0x07U
#define MAX9867_FILT_AVFLT(n)               (((n) & MAX9867_FILT_AVFLT_MASK) << MAX9867_FILT_AVFLT_SHIFT)
#define MAX9867_FILT_AVFLT_VAL(reg)         (((reg) >> MAX9867_FILT_AVFLT_SHIFT) & MAX9867_FILT_AVFLT_MASK)
#define MAX9867_FILT_DVFLT_SHIFT            0U
#define MAX9867_FILT_DVFLT_MASK             0x07U
#define MAX9867_FILT_DVFLT(n)               (((n) & MAX9867_FILT_DVFLT_MASK) << MAX9867_FILT_DVFLT_SHIFT)
#define MAX9867_FILT_DVFLT_VAL(reg)         (((reg) >> MAX9867_FILT_DVFLT_SHIFT) & MAX9867_FILT_DVFLT_MASK)
#define MAX9867_FILT_DISABLED               0x00U
#define MAX9867_FILT_16kHz_notch            0x01U
#define MAX9867_FILT_16kHz                  0x02U
#define MAX9867_FILT_8kHz_notch             0x03U
#define MAX9867_FILT_8kHz                   0x04U
#define MAX9867_FILT_8_24kHz                0x05U

#define MAX9867_REG_LEVEL0                  0x0BU
#define MAX9867_LEVEL0_DSTS_SHIFT           6U
#define MAX9867_LEVEL0_DSTS_MASK            0x03U
#define MAX9867_LEVEL0_DSTS(n)              (((n) & MAX9867_LEVEL0_DSTS_MASK) << MAX9867_LEVEL0_DSTS_SHIFT)
#define MAX9867_LEVEL0_DSTS_VAL(reg)        (((reg) >> MAX9867_LEVEL0_DSTS_SHIFT) & MAX9867_LEVEL0_DSTS_MASK)
/** @brief Digital sidetone source values used with `MAX9867_LEVEL0_DSTS()`. */
#define MAX9867_LEVEL0_DSTS_NONE            0x00U ///< Disable sidetone source.
#define MAX9867_LEVEL0_LEFT_ADC             0x01U ///< Route left ADC to sidetone.
#define MAX9867_LEVEL0_RIGHT_ADC            0x02U ///< Route right ADC to sidetone.
#define MAX9867_LEVEL0_BOTH_ADC             0x03U ///< Route both ADC channels to sidetone.
#define MAX9867_LEVEL0_DVST_SHIFT           0U
#define MAX9867_LEVEL0_DVST_MASK            0x1FU
#define MAX9867_LEVEL0_DVST(n)              (((n) & MAX9867_LEVEL0_DVST_MASK) << MAX9867_LEVEL0_DVST_SHIFT)
#define MAX9867_LEVEL0_DVST_VAL(reg)        (((reg) >> MAX9867_LEVEL0_DVST_SHIFT) & MAX9867_LEVEL0_DVST_MASK)

#define MAX9867_REG_LEVEL1                  0x0CU
#define MAX9867_LEVEL1_DACM                 (1U << 6U)
#define MAX9867_LEVEL1_DACG_SHIFT           4U
#define MAX9867_LEVEL1_DACG_MASK            0x03U
// effective only for voice (MODE_IIR)
#define MAX9867_LEVEL1_DACG(n)              (((n) & MAX9867_LEVEL1_DACG_MASK) << MAX9867_LEVEL1_DACG_SHIFT)
#define MAX9867_LEVEL1_DACG_VAL(reg)        (((reg) >> MAX9867_LEVEL1_DACG_SHIFT) & MAX9867_LEVEL1_DACG_MASK)
/** @brief Voice-mode DAC gain step values used with `MAX9867_LEVEL1_DACG()`. */
#define MAX9867_LEVEL1_DACG_0dB             0x00U ///< 0 dB DAC gain.
#define MAX9867_LEVEL1_DACG_6dB             0x01U ///< +6 dB DAC gain.
#define MAX9867_LEVEL1_DACG_12dB            0x02U ///< +12 dB DAC gain.
#define MAX9867_LEVEL1_DACG_18dB            0x03U ///< +18 dB DAC gain.
#define MAX9867_LEVEL1_DACG_STEP            6
#define MAX9867_LEVEL1_DACA_SHIFT           0U
#define MAX9867_LEVEL1_DACA_MASK            0x0FU
#define MAX9867_LEVEL1_DACA(n)              (((n) & MAX9867_LEVEL1_DACA_MASK) << MAX9867_LEVEL1_DACA_SHIFT)
#define MAX9867_LEVEL1_DACA_VAL(reg)        (((reg) >> MAX9867_LEVEL1_DACA_SHIFT) & MAX9867_LEVEL1_DACA_MASK)
#define MAX9867_DAC_GAIN_18dB               18
#define MAX9867_DAC_GAIN_12dB               12
#define MAX9867_DAC_GAIN_6dB                6
#define MAX9867_DAC_GAIN_0dB                0
#define MAX9867_DAC_VOLUME_LOWEST_cB        (-150)
#define MAX9867_DAC_VOLUME_HIGHEST_cB       0

#define MAX9867_REG_LEVEL2                  0x0DU
#define MAX9867_LEVEL2_AVL_SHIFT            4U
#define MAX9867_LEVEL2_AVL_MASK             0x0FU
#define MAX9867_LEVEL2_AVL(n)               (((n) & MAX9867_LEVEL2_AVL_MASK) << MAX9867_LEVEL2_AVL_SHIFT)
#define MAX9867_LEVEL2_AVL_VAL(reg)         (((reg) >> MAX9867_LEVEL2_AVL_SHIFT) & MAX9867_LEVEL2_AVL_MASK)
#define MAX9867_LEVEL2_AVR_SHIFT            0U
#define MAX9867_LEVEL2_AVR_MASK             0x0FU
#define MAX9867_LEVEL2_AVR(n)               (((n) & MAX9867_LEVEL2_AVR_MASK) << MAX9867_LEVEL2_AVR_SHIFT)
#define MAX9867_LEVEL2_AVR_VAL(reg)         (((reg) >> MAX9867_LEVEL2_AVR_SHIFT) & MAX9867_LEVEL2_AVR_MASK)

#define MAX9867_ADC_VOLUME_LOWEST_CODE      0x0FU
#define MAX9867_ADC_VOLUME_INDEX_TO_CODE(x) (uint8_t)(MAX9867_ADC_VOLUME_LOWEST_CODE - (x))
#define MAX9867_ADC_VOLUME_CODE_TO_INDEX(x) (uint8_t)(MAX9867_ADC_VOLUME_LOWEST_CODE - (x))

#define MAX9867_REG_LEVEL3                  0x0EU
#define MAX9867_LEVEL3_LILM                 (1U << 6U)
#define MAX9867_LEVEL3_LIGL_SHIFT           0U
#define MAX9867_LEVEL3_LIGL_MASK            0x0FU
#define MAX9867_LEVEL3_LIGL(n)              (((n) & MAX9867_LEVEL3_LIGL_MASK) << MAX9867_LEVEL3_LIGL_SHIFT)
#define MAX9867_LEVEL3_LIGL_VAL(reg)        (((reg) >> MAX9867_LEVEL3_LIGL_SHIFT) & MAX9867_LEVEL3_LIGL_MASK)

#define MAX9867_REG_LEVEL4                  0x0FU
#define MAX9867_LEVEL4_LIRM                 (1U << 6U)
#define MAX9867_LEVEL4_LIGR_SHIFT           0U
#define MAX9867_LEVEL4_LIGR_MASK            0x0FU
#define MAX9867_LEVEL4_LIGR(n)              (((n) & MAX9867_LEVEL4_LIGR_MASK) << MAX9867_LEVEL4_LIGR_SHIFT)
#define MAX9867_LEVEL4_LIGR_VAL(reg)        (((reg) >> MAX9867_LEVEL4_LIGR_SHIFT) & MAX9867_LEVEL4_LIGR_MASK)

#define MAX9867_LINE_INPUT_VOLUME_LOWEST_CODE   0x0FU
#define MAX9867_LINE_INPUT_VOLUME_INDEX_TO_CODE(x) (uint8_t)(MAX9867_LINE_INPUT_VOLUME_LOWEST_CODE - (x))
#define MAX9867_LINE_INPUT_VOLUME_CODE_TO_INDEX(x) (uint8_t)(MAX9867_LINE_INPUT_VOLUME_LOWEST_CODE - (x))

#define MAX9867_REG_LEVEL5                  0x10U
#define MAX9867_LEVEL5_VOLLM                (1U << 6U)
#define MAX9867_LEVEL5_VOLL_SHIFT           0U
#define MAX9867_LEVEL5_VOLL_MASK            0x3FU
#define MAX9867_LEVEL5_VOLL(n)              (((n) & MAX9867_LEVEL5_VOLL_MASK) << MAX9867_LEVEL5_VOLL_SHIFT)
#define MAX9867_LEVEL5_VOLL_VAL(reg)        (((reg) >> MAX9867_LEVEL5_VOLL_SHIFT) & MAX9867_LEVEL5_VOLL_MASK)

#define MAX9867_REG_LEVEL6                  0x11U
#define MAX9867_LEVEL6_VOLRM                (1U << 6U)
#define MAX9867_LEVEL6_VOLR_SHIFT           0U
#define MAX9867_LEVEL6_VOLR_MASK            0x3FU
#define MAX9867_LEVEL6_VOLR(n)              (((n) & MAX9867_LEVEL6_VOLR_MASK) << MAX9867_LEVEL6_VOLR_SHIFT)
#define MAX9867_LEVEL6_VOLR_VAL(reg)        (((reg) >> MAX9867_LEVEL6_VOLR_SHIFT) & MAX9867_LEVEL6_VOLR_MASK)

#define MAX9867_MASTER_VOLUME_LOWEST_CODE   0x27U
#define MAX9867_MASTER_VOLUME_INDEX_TO_CODE(x) (uint8_t)(MAX9867_MASTER_VOLUME_LOWEST_CODE - (x))
#define MAX9867_MASTER_VOLUME_CODE_TO_INDEX(x) (uint8_t)(MAX9867_MASTER_VOLUME_LOWEST_CODE - (x))
#define MAX9867_MASTER_VOLUME_OFFSET_cB     50

#define MAX9867_REG_LEVEL7                  0x12U
#define MAX9867_LEVEL7_PALEN_SHIFT          5U
#define MAX9867_LEVEL7_PALEN_MASK           0x03U
#define MAX9867_LEVEL7_PALEN(n)             (((n) & MAX9867_LEVEL7_PALEN_MASK) << MAX9867_LEVEL7_PALEN_SHIFT)
#define MAX9867_LEVEL7_PALEN_VAL(reg)       (((reg) >> MAX9867_LEVEL7_PALEN_SHIFT) & MAX9867_LEVEL7_PALEN_MASK)
/** @brief Left microphone preamp gain values used with `MAX9867_LEVEL7_PALEN()`. */
#define MAX9867_LEVEL7_PALEN_DISABLED       0x00U ///< Disable left microphone preamp.
#define MAX9867_LEVEL7_PALEN_0dB            0x01U ///< Enable left preamp at 0 dB.
#define MAX9867_LEVEL7_PALEN_20dB           0x02U ///< Enable left preamp at +20 dB.
#define MAX9867_LEVEL7_PALEN_30dB           0x03U ///< Enable left preamp at +30 dB.
#define MAX9867_LEVEL7_PGAML_SHIFT          0U
#define MAX9867_LEVEL7_PGAML_MASK           0x1FU
#define MAX9867_LEVEL7_PGAML(n)             (((n) & MAX9867_LEVEL7_PGAML_MASK) << MAX9867_LEVEL7_PGAML_SHIFT)
#define MAX9867_LEVEL7_PGAML_VAL(reg)       (((reg) >> MAX9867_LEVEL7_PGAML_SHIFT) & MAX9867_LEVEL7_PGAML_MASK)

#define MAX9867_REG_LEVEL8                  0x13U
#define MAX9867_LEVEL8_PAREN_SHIFT          5U
#define MAX9867_LEVEL8_PAREN_MASK           0x03U
#define MAX9867_LEVEL8_PAREN(n)             (((n) & MAX9867_LEVEL8_PAREN_MASK) << MAX9867_LEVEL8_PAREN_SHIFT)
#define MAX9867_LEVEL8_PAREN_VAL(reg)       (((reg) >> MAX9867_LEVEL8_PAREN_SHIFT) & MAX9867_LEVEL8_PAREN_MASK)
/** @brief Right microphone preamp gain values used with `MAX9867_LEVEL8_PAREN()`. */
#define MAX9867_LEVEL8_PAREN_DISABLED       0x00U ///< Disable right microphone preamp.
#define MAX9867_LEVEL8_PAREN_0dB            0x01U ///< Enable right preamp at 0 dB.
#define MAX9867_LEVEL8_PAREN_20dB           0x02U ///< Enable right preamp at +20 dB.
#define MAX9867_LEVEL8_PAREN_30dB           0x03U ///< Enable right preamp at +30 dB.
#define MAX9867_LEVEL8_PGAMR_SHIFT          0U
#define MAX9867_LEVEL8_PGAMR_MASK           0x1FU
#define MAX9867_LEVEL8_PGAMR(n)             (((n) & MAX9867_LEVEL8_PGAMR_MASK) << MAX9867_LEVEL8_PGAMR_SHIFT)
#define MAX9867_LEVEL8_PGAMR_VAL(reg)       (((reg) >> MAX9867_LEVEL8_PGAMR_SHIFT) & MAX9867_LEVEL8_PGAMR_MASK)

#define MAX9867_MIC_VOLUME_MIN_cB           0
#define MAX9867_MIC_VOLUME_MAX_cB           500
#define MAX9867_MIC_PREAMP_20dB_MIN         20
#define MAX9867_MIC_PREAMP_30dB_MIN         30
#define MAX9867_MIC_PGA_0dB_CODE            20

#define MAX9867_REG_CFG0                    0x14U
#define MAX9867_CFG0_MXINL_SHIFT            6U
#define MAX9867_CFG0_MXINL_MASK             0x03U
#define MAX9867_CFG0_MXINL(n)               (((n) & MAX9867_CFG0_MXINL_MASK) << MAX9867_CFG0_MXINL_SHIFT)
#define MAX9867_CFG0_MXINL_VAL(reg)         (((reg) >> MAX9867_CFG0_MXINL_SHIFT) & MAX9867_CFG0_MXINL_MASK)
/** @brief Left mixer input selection values used with `MAX9867_CFG0_MXINL()`. */
#define MAX9867_CFG0_MXINL_NONE             0x00U ///< Disable left mixer source.
#define MAX9867_CFG0_MXINL_MIC              0x01U ///< Select left microphone input.
#define MAX9867_CFG0_MXINL_LINE             0x02U ///< Select left line input.
#define MAX9867_CFG0_MXINL_BOTH             0x03U ///< Mix left microphone and line input.
#define MAX9867_CFG0_MXINR_SHIFT            4U
#define MAX9867_CFG0_MXINR_MASK             0x03U
#define MAX9867_CFG0_MXINR(n)               (((n) & MAX9867_CFG0_MXINR_MASK) << MAX9867_CFG0_MXINR_SHIFT)
#define MAX9867_CFG0_MXINR_VAL(reg)         (((reg) >> MAX9867_CFG0_MXINR_SHIFT) & MAX9867_CFG0_MXINR_MASK)
/** @brief Right mixer input selection values used with `MAX9867_CFG0_MXINR()`. */
#define MAX9867_CFG0_MXINR_NONE             0x00U ///< Disable right mixer source.
#define MAX9867_CFG0_MXINR_MIC              0x01U ///< Select right microphone input.
#define MAX9867_CFG0_MXINR_LINE             0x02U ///< Select right line input.
#define MAX9867_CFG0_MXINR_BOTH             0x03U ///< Mix right microphone and line input.
#define MAX9867_CFG0_AUXCAP                 (1U << 3U)
#define MAX9867_CFG0_AUXGAIN                (1U << 2U)
#define MAX9867_CFG0_AUXCAL                 (1U << 1U)
#define MAX9867_CFG0_AUXEN                  (1U << 0U)

#define MAX9867_REG_CFG1                    0x15U
#define MAX9867_CFG1_MICCLK_SHIFT           6U
#define MAX9867_CFG1_MICCLK_MASK            0x03U
#define MAX9867_CFG1_MICCLK(n)              (((n) & MAX9867_CFG1_MICCLK_MASK) << MAX9867_CFG1_MICCLK_SHIFT)
#define MAX9867_CFG1_MICCLK_VAL(reg)        (((reg) >> MAX9867_CFG1_MICCLK_SHIFT) & MAX9867_CFG1_MICCLK_MASK)
/** @brief Digital microphone clock divider values used with `MAX9867_CFG1_MICCLK()`. */
#define MAX9867_CFG1_MICCLK_PCLK_DIV8       0x00U ///< MICCLK = PCLK / 8.
#define MAX9867_CFG1_MICCLK_PCLK_DIV6       0x01U ///< MICCLK = PCLK / 6.
#define MAX9867_CFG1_DIGMICL_SHIFT          5U
#define MAX9867_CFG1_DIGMICR_SHIFT          4U
#define MAX9867_CFG1_DIGMICL                (1U << MAX9867_CFG1_DIGMICL_SHIFT)
#define MAX9867_CFG1_DIGMICR                (1U << MAX9867_CFG1_DIGMICR_SHIFT)

#define MAX9867_REG_CFG2                    0x16U
/** @brief De-emphasis volume slew values for `MAX9867_REG_CFG2`. */
#define MAX9867_CFG2_DSLEW_10ms             (0U << 7U) ///< Apply 10 ms slew.
#define MAX9867_CFG2_DSLEW_80ms             (1U << 7U) ///< Apply 80 ms slew.
/** @brief Volume-step enable behavior values for `MAX9867_REG_CFG2`. */
#define MAX9867_CFG2_nVSEN_SLEW             (0U << 6U) ///< Use configured slew behavior.
#define MAX9867_CFG2_nVSEN_IMMEDIATE        (1U << 6U) ///< Apply volume changes immediately.
/** @brief Zero-crossing detect behavior values for `MAX9867_REG_CFG2`. */
#define MAX9867_CFG2_nZDEN_ZEROCROSS        (0U << 5U) ///< Update gain/volume at zero crossing.
#define MAX9867_CFG2_nZDEN_IMMEDIATE        (1U << 5U) ///< Update gain/volume immediately.
#define MAX9867_CFG2_JDETEN                 (1U << 3U)
#define MAX9867_CFG2_HPMODE_SHIFT           0U
#define MAX9867_CFG2_HPMODE_MASK            0x07U
#define MAX9867_CFG2_HPMODE(n)              (((n) & MAX9867_CFG2_HPMODE_MASK) << MAX9867_CFG2_HPMODE_SHIFT)
#define MAX9867_CFG2_HPMODE_VAL(reg)        (((reg) >> MAX9867_CFG2_HPMODE_SHIFT) & MAX9867_CFG2_HPMODE_MASK)
/** @brief Headphone output topology values used with `MAX9867_CFG2_HPMODE()`. */
#define MAX9867_CFG2_HPMODE_STEREO_DIFFERENTIAL       0x00U ///< Stereo differential output.
#define MAX9867_CFG2_HPMODE_LEFT_DIFFERENTIAL         0x01U ///< Left-channel differential output.
#define MAX9867_CFG2_HPMODE_STEREO_CAPACITORLESS      0x02U ///< Stereo capacitorless output.
#define MAX9867_CFG2_HPMODE_LEFT_CAPACITORLESS        0x03U ///< Left-channel capacitorless output.
#define MAX9867_CFG2_HPMODE_STEREO_SINGLEENDED        0x04U ///< Stereo single-ended output.
#define MAX9867_CFG2_HPMODE_LEFT_SINGLEENDED          0x05U ///< Left-channel single-ended output.
#define MAX9867_CFG2_HPMODE_STEREO_SINGLEENDED_FAST   0x06U ///< Stereo single-ended fast-start mode.
#define MAX9867_CFG2_HPMODE_LEFT_SINGLEENDED_FAST     0x07U ///< Left single-ended fast-start mode.

#define MAX9867_REG_POWER                   0x17U
#define MAX9867_POWER_nSHDN                 (1U << 7U)
#define MAX9867_POWER_LNLEN                 (1U << 6U)
#define MAX9867_POWER_LNREN                 (1U << 5U)
#define MAX9867_POWER_DALEN                 (1U << 3U)
#define MAX9867_POWER_DAREN                 (1U << 2U)
#define MAX9867_POWER_ADLEN                 (1U << 1U)
#define MAX9867_POWER_ADREN                 (1U << 0U)

#define MAX9867_REG_REV                     0xFFU
#define MAX9867_REV_REV                     0x42U

/** @} */ // end of group MAX9867

#if defined(__cplusplus)
}
#endif

#endif /* MAX9867__H */
