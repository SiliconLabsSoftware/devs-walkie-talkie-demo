/***************************************************************************//**
 * @file tas2505.h
 * @brief Driver constants for TAS2505 external I2S codec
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

#ifndef TAS2505__H
#define TAS2505__H

#if defined(__cplusplus)
extern "C" {
#endif

/**
 * @addtogroup TAS2505 Driver for TAS2505 I2S Codec
 * @{
 */

#define TAS2505_DEV_ADDR                       0x18U
#define TAS2505_DEFAULT_PAGE                   0xFFU
#define TAS2505_PAGE_LAST_REG                  0x7FU

#define TAS2505_LOW_BYTE(value)                ((value) & 0xFFU)
#define TAS2505_HIGH_BYTE(value)               (((value) >> 8U) & 0xFFU)

#define TAS2505_PAGE_MAIN                      0x00U
#define TAS2505_PAGE_ANALOG                    0x01U
#define TAS2505_PAGE_DAC_COEFF_A_FIRST         0x2CU
#define TAS2505_PAGE_DAC_COEFF_A_LAST          0x34U
#define TAS2505_PAGE_DAC_COEFF_B_FIRST         0x3EU
#define TAS2505_PAGE_DAC_COEFF_B_LAST          0x46U

#define TAS2505_REG_PAGECTL                    0x00U

// Main page registers

#define TAS2505_REG_RESET                      0x0001U
#define TAS2505_RESET_POR                      (1U << 0U)

#define TAS2505_RESET_TIME_US                  1000U
#define TAS2505_PLL_STARTUP_TIME_US            15000U
#define TAS2505_STARTUP_TIME_US                10000U

#define TAS2505_REG_CLKMUX                     0x0004U
#define TAS2505_CLKMUX_CODEC_CLKIN_MASK        0x03U
#define TAS2505_CLKMUX_CODEC_CLKIN_SHIFT       0U
#define TAS2505_CLKMUX_CODEC_CLKIN(n)          (((n) & TAS2505_CLKMUX_CODEC_CLKIN_MASK) << TAS2505_CLKMUX_CODEC_CLKIN_SHIFT)
#define TAS2505_CLKMUX_CODEC_CLKIN_VAL(reg)    (((reg) >> TAS2505_CLKMUX_CODEC_CLKIN_SHIFT) & TAS2505_CLKMUX_CODEC_CLKIN_MASK)
#define TAS2505_CLKMUX_CODEC_CLKIN_MCLK        0x00U
#define TAS2505_CLKMUX_CODEC_CLKIN_BCLK        0x01U
#define TAS2505_CLKMUX_CODEC_CLKIN_GPIO        0x02U
#define TAS2505_CLKMUX_CODEC_CLKIN_PLL         0x03U
#define TAS2505_CLKMUX_PLL_CLKIN_MASK          0x03U
#define TAS2505_CLKMUX_PLL_CLKIN_SHIFT         2U
#define TAS2505_CLKMUX_PLL_CLKIN(n)            (((n) & TAS2505_CLKMUX_PLL_CLKIN_MASK) << TAS2505_CLKMUX_PLL_CLKIN_SHIFT)
#define TAS2505_CLKMUX_PLL_CLKIN_VAL(reg)      (((reg) >> TAS2505_CLKMUX_PLL_CLKIN_SHIFT) & TAS2505_CLKMUX_PLL_CLKIN_MASK)
#define TAS2505_CLKMUX_PLL_CLKIN_MCLK          0x00U
#define TAS2505_CLKMUX_PLL_CLKIN_BCLK          0x01U
#define TAS2505_CLKMUX_PLL_CLKIN_GPIO          0x02U
#define TAS2505_CLKMUX_PLL_CLKIN_DIN           0x03U
#define TAS2505_CLMKUX_PLL_HIGH_RANGE          (1U << 6U)

#define TAS2505_REG_PLLPR                      0x0005U
#define TAS2505_PLLPR_POWER                    (1U << 7U)
#define TAS2505_PLLPR_P_MASK                   0x07U
#define TAS2505_PLLPR_P_SHIFT                  4U
#define TAS2505_PLLPR_P(n)                     (((n) & TAS2505_PLLPR_P_MASK) << TAS2505_PLLPR_P_SHIFT)
#define TAS2505_PLLPR_P_VAL(reg)               (((reg) >> TAS2505_PLLPR_P_SHIFT) & TAS2505_PLLPR_P_MASK)
#define TAS2505_PLLPR_P_MIN                    1U
#define TAS2505_PLLPR_P_MAX                    8U
#define TAS2505_PLLPR_R_MASK                   0x0FU
#define TAS2505_PLLPR_R_SHIFT                  0U
#define TAS2505_PLLPR_R(n)                     (((n) & TAS2505_PLLPR_R_MASK) << TAS2505_PLLPR_R_SHIFT)
#define TAS2505_PLLPR_R_VAL(reg)               (((reg) >> TAS2505_PLLPR_R_SHIFT) & TAS2505_PLLPR_R_MASK)
#define TAS2505_PLLPR_R_MIN                    1U
#define TAS2505_PLLPR_R_MAX                    4U

#define TAS2505_REG_PLLJ                       0x0006U
#define TAS2505_PLLJ_MASK                      0x3FU
#define TAS2505_PLLJ_SHIFT                     0U
#define TAS2505_PLLJ(n)                        (((n) & TAS2505_PLLJ_MASK) << TAS2505_PLLJ_SHIFT)
#define TAS2505_PLLJ_VAL(reg)                  (((reg) >> TAS2505_PLLJ_SHIFT) & TAS2505_PLLJ_MASK)
#define TAS2505_PLLJ_MIN                       4U
#define TAS2505_PLLJ_MAX                       63U

#define TAS2505_REG_PLLDMSB                    0x0007U
#define TAS2505_PLLDMSB_MASK                   0x3FU
#define TAS2505_PLLDMSB_SHIFT                  0U
#define TAS2505_PLLDMSB(n)                     (((n) & TAS2505_PLLDMSB_MASK) << TAS2505_PLLDMSB_SHIFT)
#define TAS2505_PLLDMSB_VAL(reg)               (((reg) >> TAS2505_PLLDMSB_SHIFT) & TAS2505_PLLDMSB_MASK)

#define TAS2505_REG_PLLDLSB                    0x0008U
#define TAS2505_PLLDLSB_MASK                   0xFFU
#define TAS2505_PLLDLSB_SHIFT                  0U
#define TAS2505_PLLDLSB(n)                     (((n) & TAS2505_PLLDLSB_MASK) << TAS2505_PLLDLSB_SHIFT)
#define TAS2505_PLLDLSB_VAL(reg)               (((reg) >> TAS2505_PLLDLSB_SHIFT) & TAS2505_PLLDLSB_MASK)

#define TAS2505_PLL_D_SCALE                    10000U
#define TAS2505_PLL_JD_MIN                     (TAS2505_PLL_D_SCALE * TAS2505_PLLJ_MIN)
#define TAS2505_PLL_JD_MAX                     ((TAS2505_PLL_D_SCALE * TAS2505_PLLJ_MAX) + (TAS2505_PLL_D_SCALE - 1U))

#define TAS2505_REG_NDAC                       0x000BU
#define TAS2505_NDAC_POWER                     (1U << 7U)
#define TAS2505_NDAC_MASK                      0x7FU
#define TAS2505_NDAC_SHIFT                     0U
#define TAS2505_NDAC(n)                        (((n) & TAS2505_NDAC_MASK) << TAS2505_NDAC_SHIFT)
#define TAS2505_NDAC_VAL(reg)                  (((reg) >> TAS2505_NDAC_SHIFT) & TAS2505_NDAC_MASK)
#define TAS2505_NDAC_MIN                       1U
#define TAS2505_NDAC_MAX                       128U

#define TAS2505_REG_MDAC                       0x000CU
#define TAS2505_MDAC_POWER                     (1U << 7U)
#define TAS2505_MDAC_MASK                      0x7FU
#define TAS2505_MDAC_SHIFT                     0U
#define TAS2505_MDAC(n)                        (((n) & TAS2505_MDAC_MASK) << TAS2505_MDAC_SHIFT)
#define TAS2505_MDAC_VAL(reg)                  (((reg) >> TAS2505_MDAC_SHIFT) & TAS2505_MDAC_MASK)
#define TAS2505_MDAC_MIN                       1U
#define TAS2505_MDAC_MAX                       128U

#define TAS2505_REG_DOSRMSB                    0x000DU
#define TAS2505_DOSRMSB_MASK                   0x03U
#define TAS2505_DOSRMSB_SHIFT                  0U
#define TAS2505_DOSRMSB(n)                     (((n) & TAS2505_DOSRMSB_MASK) << TAS2505_DOSRMSB_SHIFT)
#define TAS2505_DOSRMSB_VAL(reg)               (((reg) >> TAS2505_DOSRMSB_SHIFT) & TAS2505_DOSRMSB_MASK)

#define TAS2505_REG_DOSRLSB                    0x000EU
#define TAS2505_DOSRLSB_MASK                   0xFFU
#define TAS2505_DOSRLSB_SHIFT                  0U
#define TAS2505_DOSRLSB(n)                     (((n) & TAS2505_DOSRLSB_MASK) << TAS2505_DOSRLSB_SHIFT)
#define TAS2505_DOSRLSB_VAL(reg)               (((reg) >> TAS2505_DOSRLSB_SHIFT) & TAS2505_DOSRLSB_MASK)

#define TAS2505_DOSR_MAX                       1024U

#define TAS2505_REG_CDIV                       0x0019U
#define TAS2505_CDIV_CLKIN_MASK                0x03U
#define TAS2505_CLKIN_SHIFT                    0U
#define TAS2505_CDIV_CLKIN(n)                  (((n) & TAS2505_CDIV_CLKIN_MASK) << TAS2505_CDIV_CLKIN_SHIFT)
#define TAS2505_CDIV_CLKIN_VAL(reg)            (((reg) >> TAS2505_CDIV_CLKIN_SHIFT) & TAS2505_CDIV_CLKIN_MASK)
#define TAS2505_CDIV_CLKIN_MCLK                0x00U
#define TAS2505_CDIV_CLKIN_BCLK                0x01U
#define TAS2505_CDIV_CLKIN_GPIO                0x02U
#define TAS2505_CDIV_CLKIN_PLL                 0x03U
#define TAS2505_CDIV_CLKIN_DAC                 0x04U
#define TAS2505_CDIV_CLKIN_DAC_MOD             0x05U

#define TAS2505_REG_CLKOUT                     0x001AU
#define TAS2505_CLKOUT_POWER                   (1U << 7U)
#define TAS2505_CLKOUT_M_MASK                  0x7FU
#define TAS2505_CLKOUT_M_SHIFT                 0U
#define TAS2505_CLKOUT_M(n)                    (((n) & TAS2505_CLKOUT_M_MASK) << TAS2505_CLKOUT_M_SHIFT)
#define TAS2505_CLKOUT_M_VAL(reg)              (((reg) >> TAS2505_CLKOUT_M_SHIFT) & TAS2505_CLKOUT_M_MASK)

#define TAS2505_REG_IFACE1                     0x001BU
#define TAS2505_IFACE1_INTERFACE_MASK          0x03U
#define TAS2505_IFACE1_INTERFACE_SHIFT         6U
#define TAS2505_IFACE1_INTERFACE(n)            (((n) & TAS2505_IFACE1_INTERFACE_MASK) << TAS2505_IFACE1_INTERFACE_SHIFT)
#define TAS2505_IFACE1_INTERFACE_VAL(reg)      (((reg) >> TAS2505_IFACE1_INTERFACE_SHIFT) & TAS2505_IFACE1_INTERFACE_MASK)
#define TAS2505_IFACE1_INTERFACE_I2S           0x00U
#define TAS2505_IFACE1_INTERFACE_DSP           0x01U
#define TAS2505_IFACE1_INTERFACE_RJF           0x02U
#define TAS2505_IFACE1_INTERFACE_LJF           0x03U
#define TAS2505_IFACE1_DATALEN_MASK            0x03U
#define TAS2505_IFACE1_DATALEN_SHIFT           4U
#define TAS2505_IFACE1_DATALEN(n)              (((n) & TAS2505_IFACE1_DATALEN_MASK) << TAS2505_IFACE1_DATALEN_SHIFT)
#define TAS2505_IFACE1_DATALEN_VAL(reg)        (((reg) >> TAS2505_IFACE1_DATALEN_SHIFT) & TAS2505_IFACE1_DATALEN_MASK)
#define TAS2505_IFACE1_DATALEN_16              0x00U
#define TAS2505_IFACE1_DATALEN_20              0x01U
#define TAS2505_IFACE1_DATALEN_24              0x02U
#define TAS2505_IFACE1_DATALEN_32              0x03U
#define TAS2505_IFACE1_BCLK_OUTPUT             (1U << 3U)
#define TAS2505_IFACE1_WCLK_OUTPUT             (1U << 2U)

#define TAS2505_REG_IFACE2                     0x001CU
#define TAS2505_IFACE2_BCLK_OFFSET_MASK        0xFFU
#define TAS2505_IFACE2_BCLK_OFFSET_SHIFT       0U
#define TAS2505_IFACE2_BCLK_OFFSET(n)          (((n) & TAS2505_IFACE2_BCLK_OFFSET_MASK) << TAS2505_IFACE2_BCLK_OFFSET_SHIFT)
#define TAS2505_IFACE2_BCLK_OFFSET_VAL(reg)    (((reg) >> TAS2505_IFACE2_BCLK_OFFSET_SHIFT) & TAS2505_IFACE2_BCLK_OFFSET_MASK)

#define TAS2505_REG_IFACE3                     0x001DU
#define TAS2505_IFACE3_BCLK_INVERTED           (1U << 3U)
#define TAS2505_IFACE3_BCLK_FORCE_POWER        (1U << 2U)
#define TAS2505_IFACE3_BDIV_CLKIN_MASK         0x03U
#define TAS2505_IFACE3_BDIV_CLKIN_SHIFT        0U
#define TAS2505_IFACE3_BDIV_CLKIN(n)           (((n) & TAS2505_IFACE3_BDIV_CLKIN_MASK) << TAS2505_IFACE3_BDIV_CLKIN_SHIFT)
#define TAS2505_IFACE3_BDIV_CLKIN_VAL(reg)     (((reg) >> TAS2505_IFACE3_BDIV_CLKIN_SHIFT) & TAS2505_IFACE3_BDIV_CLKIN_MASK)
#define TAS2505_IFACE3_BDIV_CLKIN_DAC          0x00U
#define TAS2505_IFACE3_BDIV_CLKIN_DAC_MOD      0x01U

#define TAS2505_REG_BCLK                       0x001EU
#define TAS2505_BCLK_POWER                     (1U << 7U)
#define TAS2505_BCLK_N_MASK                    0x7FU
#define TAS2505_BCLK_N_SHIFT                   0U
#define TAS2505_BCLK_N(n)                      (((n) & TAS2505_BCLK_N_MASK) << TAS2505_BCLK_N_SHIFT)
#define TAS2505_BCLK_N_VAL(reg)                (((reg) >> TAS2505_BCLK_N_SHIFT) & TAS2505_BCLK_N_MASK)

#define TAS2505_BCLK_N_MIN                     1U
#define TAS2505_BCLK_N_MAX                     128U

#define TAS2505_REG_DACINSTRSET                0x003CU
#define TAS2505_DACINSTRSET_MASK               0x1FU
#define TAS2505_DACINSTRSET_SHIFT              0U
#define TAS2505_DACINSTRSET(n)                 (((n) & TAS2505_DACINSTRSET_MASK) << TAS2505_DACINSTRSET_SHIFT)
#define TAS2505_DACINSTRSET_VAL(reg)           (((reg) >> TAS2505_DACINSTRSET_SHIFT) & TAS2505_DACINSTRSET_MASK)
#define TAS2505_DACINSTRSET_PRB_P1             0x01U
#define TAS2505_DACINSTRSET_PRB_P2             0x02U
#define TAS2505_DACINSTRSET_PRB_P3             0x03U

#define TAS2505_REG_DACSETUP1                  0x003FU
#define TAS2505_DACSETUP1_POWER                (1U << 7U)
#define TAS2505_DACSETUP1_PATH_CTRL_MASK       0x03U
#define TAS2505_DACSETUP1_PATH_CTRL_SHIFT      4U
#define TAS2505_DACSETUP1_PATH_CTRL(n)         (((n) & TAS2505_DACSETUP1_PATH_CTRL_MASK) << TAS2505_DACSETUP1_PATH_CTRL_SHIFT)
#define TAS2505_DACSETUP1_PATH_CTRL_VAL(reg)   (((reg) >> TAS2505_DACSETUP1_PATH_CTRL_SHIFT) & TAS2505_DACSETUP1_PATH_CTRL_MASK)
#define TAS2505_DACSETUP1_PATH_CTRL_OFF        0x00U
#define TAS2505_DACSETUP1_PATH_CTRL_LEFT       0x01U
#define TAS2505_DACSETUP1_PATH_CTRL_RIGHT      0x02U
#define TAS2505_DACSETUP1_PATH_CTRL_LRDIV2     0x03U
#define TAS2505_DACSETUP1_FADE_MASK            0x03U
#define TAS2505_DACSETUP1_FADE_SHIFT           0U
#define TAS2505_DACSETUP1_FADE(n)              (((n) & TAS2505_DACSETUP1_FADE_MASK) << TAS2505_DACSETUP1_FADE_SHIFT)
#define TAS2505_DACSETUP1_FADE_VAL(reg)        (((reg) >> TAS2505_DACSETUP1_FADE_SHIFT) & TAS2505_DACSETUP1_FADE_MASK)
#define TAS2505_DACSETUP1_FADE_FAST            0x00U
#define TAS2505_DACSETUP1_FADE_SLOW            0x01U
#define TAS2505_DACSETUP1_FADE_OFF             0x02U
#define TAS2505_DACSETUP1_RESERVED_1           (1U << 2U)

#define TAS2505_REG_DACSETUP2                  0x0040U
#define TAS2505_DACSETUP2_AUTOMUTE_MASK        0x07U
#define TAS2505_DACSETUP2_AUTOMUTE_SHIFT       4U
#define TAS2505_DACSETUP2_AUTOMUTE(n)          (((n) & TAS2505_DACSETUP2_AUTOMUTE_MASK) << TAS2505_DACSETUP2_AUTOMUTE_SHIFT)
#define TAS2505_DACSETUP2_AUTOMUTE_VAL(reg)    (((reg) >> TAS2505_DACSETUP2_AUTOMUTE_SHIFT) & TAS2505_DACSETUP2_AUTOMUTE_MASK)
#define TAS2505_DACSETUP2_AUTOMUTE_OFF         0x00U
#define TAS2505_DACSETUP2_AUTOMUTE_100         0x01U
#define TAS2505_DACSETUP2_AUTOMUTE_200         0x02U
#define TAS2505_DACSETUP2_AUTOMUTE_400         0x03U
#define TAS2505_DACSETUP2_AUTOMUTE_800         0x04U
#define TAS2505_DACSETUP2_AUTOMUTE_1600        0x05U
#define TAS2505_DACSETUP2_AUTOMUTE_3200        0x06U
#define TAS2505_DACSETUP2_AUTOMUTE_6400        0x07U
#define TAS2505_DACSETUP2_MUTE                 (1U << 3U)
#define TAS2505_DACSETUP2_RESERVED_1           (1U << 2U)

#define TAS2505_REG_DACVOL                     0x0041U
#define TAS2505_DACVOL_DIGITAL_GAIN_MASK       0xFFU
#define TAS2505_DACVOL_DIGITAL_GAIN_SHIFT      0U
#define TAS2505_DACVOL_DIGITAL_GAIN(n)         (((n) & TAS2505_DACVOL_DIGITAL_GAIN_MASK) << TAS2505_DACVOL_DIGITAL_GAIN_SHIFT)
#define TAS2505_DACVOL_DIGITAL_GAIN_VAL(reg)   (((reg) >> TAS2505_DACVOL_DIGITAL_GAIN_SHIFT) & TAS2505_DACVOL_DIGITAL_GAIN_MASK)
#define TAS2505_DACVOL_DIGITAL_GAIN_LOW_cB     (-635)
#define TAS2505_DACVOL_DIGITAL_GAIN_HIGH_cB    240
#define TAS2505_DACVOL_DIGITAL_GAIN_STEP_cB    5

// Using a set of fixed values for detection
#define TAS2505_REG_DETECT                     0x004BU
#define TAS2505_DETECT_COUNT                   5U
#define TAS2505_DETECT_VALUES                  { 0xEE, 0x10, 0xD8, 0x7E, 0xE3, }

// Analog page registers

#define TAS2505_REG_REF_CTRL                   0x0101U
#define TAS2505_REF_CTRL_MASTER_REF_POWER      (1U << 4U)
#define TAS2505_REF_CTRL_POR_OFF               (1U << 3U)
#define TAS2505_REF_CTRL_LDO_BANDGAP_OFF       (1U << 1U)

#define TAS2505_REG_LDO_CTRL                   0x0102U
#define TAS2505_REG_LDO_CTRL_VOLTAGE_MASK      0x03U
#define TAS2505_REG_LDO_CTRL_VOLTAGE_SHIFT     4U
#define TAS2505_REG_LDO_CTRL_VOLTAGE(n)        (((n) & TAS2505_REG_LDO_CTRL_VOLTAGE_MASK) << TAS2505_REG_LDO_CTRL_VOLTAGE_SHIFT)
#define TAS2505_REG_LDO_CTRL_VOLTAGE_VAL(reg)  (((reg) >> TAS2505_REG_LDO_CTRL_VOLTAGE_SHIFT) & TAS2505_REG_LDO_CTRL_VOLTAGE_MASK)
#define TAS2505_REG_LDO_CTRL_VOLTAGE_1V8      0x00U
#define TAS2505_REG_LDO_CTRL_VOLTAGE_1V6      0x01U
#define TAS2505_REG_LDO_CTRL_VOLTAGE_1V7      0x02U
#define TAS2505_REG_LDO_CTRL_VOLTAGE_1V5      0x03U
#define TAS2505_REG_LDO_CTRL_RESERVED_1        (1U << 2U)
#define TAS2505_REG_LDO_CTRL_SHORT             (1U << 1U)
#define TAS2505_REF_LDO_CTRL_SEL               (1U << 0U)

#define TAS2505_REG_DAC_MODE                   0x0103U
#define TAS2505_DAC_MODE_HIGH_PERFORMANCE      (1U << 5U)
#define TAS2505_DAC_MODE_PTM_MASK              0x07U
#define TAS2505_DAC_MODE_PTM_SHIFT             2U
#define TAS2505_DAC_MODE_PTM(n)                (((n) & TAS2505_DAC_MODE_PTM_MASK) << TAS2505_DAC_MODE_PTM_SHIFT)
#define TAS2505_DAC_MODE_PTM_VAL(reg)          (((reg) >> TAS2505_DAC_MODE_PTM_SHIFT) & TAS2505_DAC_MODE_PTM_MASK)
#define TAS2505_DAC_MODE_PTM_P3_P4             0x00U
#define TAS2505_DAC_MODE_PTM_P2                0x01U
#define TAS2505_DAC_MODE_PTM_P1                0x02U

#define TAS2505_REG_PGA_CTRL                   0x0108U
#define TAS2505_PGA_CTRL_FADE_OFF              (1U << 7U)
#define TAS2505_PGA_CTRL_FADE_SLOW             (1U << 6U)

#define TAS2505_REG_POWER_CTRL                 0x0109U
#define TAS2505_POWER_CTRL_HPL_POWER           (1U << 5U)
#define TAS2505_POWER_CTRL_AINL_POWER          (1U << 1U)
#define TAS2505_POWER_CTRL_AINR_POWER          (1U << 0U)

#define TAS2505_REG_COMMON_MODE                0x010AU
#define TAS2505_COMMON_MODE_VOLTAGE_LOW        (1U << 6U)
#define TAS2505_COMMON_MODE_HP_OUTPUT_LOW      (1U << 2U)

#define TAS2505_REG_MIXER_ROUTING              0x010CU
#define TAS2505_MIXER_ROUTING_MASK             0x0FU
#define TAS2505_MIXER_ROUTING_SHIFT            4U
#define TAS2505_MIXER_ROUTING(n)               (((n) & TAS2505_MIXER_ROUTING_MASK) << TAS2505_MIXER_ROUTING_SHIFT)
#define TAS2505_MIXER_ROUTING_VAL(reg)         (((reg) >> TAS2505_MIXER_ROUTING_SHIFT) & TAS2505_MIXER_ROUTING_MASK)
#define TAS2505_MIXER_ROUTING_AINLR_NONE       0x00U
#define TAS2505_MIXER_ROUTING_AINR_TO_P        0x04U
#define TAS2505_MIXER_ROUTING_AINLR_TO_M_P     0x06U
#define TAS2505_MIXER_ROUTING_AINL_TO_P        0x08U
#define TAS2505_MIXER_ROUTING_AINLR_TO_P_M     0x09U
#define TAS2505_MIXER_ROUTING_AINLRDIV2_TO_P   0x0CU
#define TAS2505_MIXER_CONNECT_DACM_TO_HP       (1U << 3U)
#define TAS2505_MIXER_CONNECT_P_TO_HP          (1U << 2U)
#define TAS2505_MIXER_CONNECT_AINL_TO_HP       (1U << 1U)
#define TAS2505_MIXER_CONNECT_AINR_TO_HP       (1U << 0U)

#define TAS2505_REG_HP_DRIVER                  0x0110U
#define TAS2505_HP_DRIVER_MUTE                 (1U << 6U)
#define TAS2505_HP_DRIVER_GAIN_MASK            0x3FU
#define TAS2505_HP_DRIVER_GAIN_SHIFT           0U
#define TAS2505_HP_DRIVER_GAIN(n)              (((n) & TAS2505_HP_DRIVER_GAIN_MASK) << TAS2505_HP_DRIVER_GAIN_SHIFT)
#define TAS2505_HP_DRIVER_GAIN_VAL(reg)        (((reg) >> TAS2505_HP_DRIVER_GAIN_SHIFT) & TAS2505_HP_DRIVER_GAIN_MASK)
#define TAS2505_HP_DRIVER_GAIN_MAX_dB          29U

#define TAS2505_REG_HP_DRIVER_STARTUP          0x0114U
#define TAS2505_HP_DRIVER_STARTUP_SOFTROUTE_MASK     0x03U
#define TAS2505_HP_DRIVER_STARTUP_SOFTROUTE_SHIFT    6U
#define TAS2505_HP_DRIVER_STARTUP_SOFTROUTE(n)       (((n) & TAS2505_HP_DRIVER_STARTUP_SOFTROUTE_MASK) << TAS2505_HP_DRIVER_STARTUP_SOFTROUTE_SHIFT)
#define TAS2505_HP_DRIVER_STARTUP_SOFTROUTE_VAL(reg) (((reg) >> TAS2505_HP_DRIVER_STARTUP_SOFTROUTE_SHIFT) & TAS2505_HP_DRIVER_STARTUP_SOFTROUTE_MASK)
#define TAS2505_HP_DRIVER_STARTUP_SOFTROUTE_0_ms     0x00U
#define TAS2505_HP_DRIVER_STARTUP_SOFTROUTE_50_ms    0x01U
#define TAS2505_HP_DRIVER_STARTUP_SOFTROUTE_100_ms   0x02U
#define TAS2505_HP_DRIVER_STARTUP_SOFTROUTE_200_ms   0x03U
#define TAS2505_HP_DRIVER_STARTUP_POWERUP_MASK       0x0FU
#define TAS2505_HP_DRIVER_STARTUP_POWERUP_SHIFT      2U
#define TAS2505_HP_DRIVER_STARTUP_POWERUP(n)         (((n) & TAS2505_HP_DRIVER_STARTUP_POWERUP_MASK) << TAS2505_HP_DRIVER_STARTUP_POWERUP_SHIFT)
#define TAS2505_HP_DRIVER_STARTUP_POWERUP_VAL(reg)   (((reg) >> TAS2505_HP_DRIVER_STARTUP_POWERUP_SHIFT) & TAS2505_HP_DRIVER_STARTUP_POWERUP_MASK)
#define TAS2505_HP_DRIVER_STARTUP_POWERUP_0_tc       0x00U
#define TAS2505_HP_DRIVER_STARTUP_POWERUP_0p5_tc     0x01U
#define TAS2505_HP_DRIVER_STARTUP_POWERUP_0p625_tc   0x02U
#define TAS2505_HP_DRIVER_STARTUP_POWERUP_0p725_tc   0x03U
#define TAS2505_HP_DRIVER_STARTUP_POWERUP_0p875_tc   0x04U
#define TAS2505_HP_DRIVER_STARTUP_POWERUP_1_tc       0x05U
#define TAS2505_HP_DRIVER_STARTUP_POWERUP_2_tc       0x06U
#define TAS2505_HP_DRIVER_STARTUP_POWERUP_3_tc       0x07U
#define TAS2505_HP_DRIVER_STARTUP_POWERUP_4_tc       0x08U
#define TAS2505_HP_DRIVER_STARTUP_POWERUP_5_tc       0x09U
#define TAS2505_HP_DRIVER_STARTUP_POWERUP_6_tc       0x0AU
#define TAS2505_HP_DRIVER_STARTUP_POWERUP_7_tc       0x0BU
#define TAS2505_HP_DRIVER_STARTUP_POWERUP_8_tc       0x0CU
#define TAS2505_HP_DRIVER_STARTUP_POWERUP_16_tc      0x0DU
#define TAS2505_HP_DRIVER_STARTUP_POWERUP_24_tc      0x0EU
#define TAS2505_HP_DRIVER_STARTUP_POWERUP_32_tc      0x0FU
#define TAS2505_HP_DRIVER_STARTUP_R_MASK             0x03U
#define TAS2505_HP_DRIVER_STARTUP_R_SHIFT            0U
#define TAS2505_HP_DRIVER_STARTUP_R(n)               (((n) & TAS2505_HP_DRIVER_STARTUP_R_MASK) << TAS2505_HP_DRIVER_STARTUP_R_SHIFT)
#define TAS2505_HP_DRIVER_STARTUP_R_VAL(reg)        (((reg) >> TAS2505_HP_DRIVER_STARTUP_R_SHIFT) & TAS2505_HP_DRIVER_STARTUP_R_MASK)
#define TAS2505_HP_DRIVER_STARTUP_R_25_Kohm          0x00U
#define TAS2505_HP_DRIVER_STARTUP_R_6_Kohm           0x01U
#define TAS2505_HP_DRIVER_STARTUP_R_2_Kohm           0x02U

#define TAS2505_REG_HP                         0x0116U
#define TAS2505_REG_AINL                       0x0118U
#define TAS2505_REG_AINR                       0x0119U
#define TAS2505_REG_SPK                        0x012EU
#define TAS2505_AINL_FORCE_MIXERS              (1U << 7U)
#define TAS2505_AINLRHPSPK_ATTN_MASK           0x7FU
#define TAS2505_AINLRHPSPK_ATTN_SHIFT          0U
#define TAS2505_AINLRHPSPK_ATTN(n)             (((n) & TAS2505_AINLRHPSPK_ATTN_MASK) << TAS2505_AINLRHPSPK_ATTN_SHIFT)
#define TAS2505_AINLRHPSPK_ATTN_VAL(reg)       (((reg) >> TAS2505_AINLRHPSPK_ATTN_SHIFT) & TAS2505_AINLRHPSPK_ATTN_MASK)
#define TAS2505_AINLRHPSPK_ATTN_LOWEST_CODE    0x74U
#define TAS2505_AINLRHPSPK_ATTN_0dB            0x00U
// the AINL, AINR and HP have the mute code 0x75, but the SPK has 0x7F
#define TAS2505_AINLRHP_ATTN_MUTE              0x75U
#define TAS2505_SPK_ATTN_MUTE                  0x7FU

#define TAS2505_AINLRHPSPK_ATTN_INDEX_TO_CODE(x) (uint8_t)(TAS2505_AINLRHPSPK_ATTN_LOWEST_CODE - (x))
#define TAS2505_AINLRHPSPK_ATTN_CODE_TO_INDEX(x) (uint8_t)(TAS2505_AINLRHPSPK_ATTN_LOWEST_CODE - (x))

#define TAS2505_REG_SPK_POWER                  0x012DU
#define TAS2505_SPK_POWER                      (1U << 1U)

#define TAS2505_REG_SPK_AMPLIFIER              0x0130U
#define TAS2505_SPK_AMPLIFIER_GAIN_MASK        0x07U
#define TAS2505_SPK_AMPLIFIER_GAIN_SHIFT       4U
#define TAS2505_SPK_AMPLIFIER_GAIN(n)          (((n) & TAS2505_SPK_AMPLIFIER_GAIN_MASK) << TAS2505_SPK_AMPLIFIER_GAIN_SHIFT)
#define TAS2505_SPK_AMPLIFIER_GAIN_VAL(reg)    (((reg) >> TAS2505_SPK_AMPLIFIER_GAIN_SHIFT) & TAS2505_SPK_AMPLIFIER_GAIN_MASK)
#define TAS2505_SPK_AMPLIFIER_GAIN_MUTE        0x00U
#define TAS2505_SPK_AMPLIFIER_GAIN_6_dB        0x01U
#define TAS2505_SPK_AMPLIFIER_GAIN_12_dB       0x02U
#define TAS2505_SPK_AMPLIFIER_GAIN_18_dB       0x03U
#define TAS2505_SPK_AMPLIFIER_GAIN_24_dB       0x04U
#define TAS2505_SPK_AMPLIFIER_GAIN_32_dB       0x05U

#define TAS2505_REG_SPK_DELAY                  0x0151U
#define TAS2505_SPK_DELAY_BYPASS               (1U << 7U)
#define TAS2505_SPK_DELAY_MASK                 0x03U
#define TAS2505_SPK_DELAY_SHIFT                5U
#define TAS2505_SPK_DELAY(n)                   (((n) & TAS2505_SPK_DELAY_MASK) << TAS2505_SPK_DELAY_SHIFT)
#define TAS2505_SPK_DELAY_VAL(reg)             (((reg) >> TAS2505_SPK_DELAY_SHIFT) & TAS2505_SPK_DELAY_MASK)
#define TAS2505_SPK_DELAY_512_cycles           0x00U
#define TAS2505_SPK_DELAY_1024_cycles          0x01U
#define TAS2505_SPK_DELAY_256_cycles           0x02U
#define TAS2505_SPK_DELAY_16_cycles            0x03U

#define TAS2505_REG_REFERENCE_DELAY            0x017AU
#define TAS2505_REFERENCE_FORCED               (1U << 2U)
#define TAS2505_REFERENCE_DELAY_MASK           0x03U
#define TAS2505_REFERENCE_DELAY_SHIFT          0U
#define TAS2505_REFERENCE_DELAY(n)             (((n) & TAS2505_REFERENCE_DELAY_MASK) << TAS2505_REFERENCE_DELAY_SHIFT)
#define TAS2505_REFERENCE_DELAY_VAL(reg)       (((reg) >> TAS2505_REFERENCE_DELAY_SHIFT) & TAS2505_REFERENCE_DELAY_MASK)
#define TAS2505_REFERENCE_DELAY_slowest        0x00U
#define TAS2505_REFERENCE_DELAY_fastest        0x01U
#define TAS2505_REFERENCE_DELAY_faster         0x02U
#define TAS2505_REFERENCE_DELAY_slower         0x03U

// DAC Buffer control

#define TAS2505_REG_DAC_FILTER                 0x2C01U
#define TAS2505_DAC_FILTER_DOUBLE_BUFFER       (1U << 2U)
#define TAS2505_DAC_FILTER_ACTIVE_B            (1U << 1U)
#define TAS2505_DAC_FILTER_SWITCH_BUFFER       (1U << 0U)

#define TAS2505_DAC_BUFFER_BASE_A              (TAS2505_PAGE_DAC_COEFF_A_FIRST << 8U)
#define TAS2505_DAC_BUFFER_BASE_B              (TAS2505_PAGE_DAC_COEFF_B_FIRST << 8U)
#define TAS2505_DAC_COEFF_PAGE(index)          (((index) / 30U) << 8U)
#define TAS2505_DAC_COEFF_BASE(index)          ((((index) % 30U) * 4U) + 8U)
#define TAS2505_DAC_COEFF_REL_ADDR(index)      (TAS2505_DAC_COEFF_PAGE(index) | TAS2505_DAC_COEFF_BASE(index))

// coefficients are in a range from -1.0 (0x800000) to 0.99999988079071044921875 (0x7FFFFF).

//          N0 + N1*z^-1
// H(z) = ----------------
//         2^23 - D1*z^-1

#define TAS2505_DAC_IIR_N0_COEFF               65
#define TAS2505_DAC_IIR_N1_COEFF               66
#define TAS2505_DAC_IIR_D1_COEFF               67

//          N0 + 2*N1*z^-1 + N2*z^-2
// H(z) = ----------------------------
//         2^23 - 2*D1*z^-1 + D2*z^-2

#define TAS2505_BIQUAD_N0_COEFF(idx)           (((idx) * 5U) + 1U)
#define TAS2505_BIQUAD_N1_COEFF(idx)           (((idx) * 5U) + 2U)
#define TAS2505_BIQUAD_N2_COEFF(idx)           (((idx) * 5U) + 3U)
#define TAS2505_BIQUAD_D1_COEFF(idx)           (((idx) * 5U) + 4U)
#define TAS2505_BIQUAD_D2_COEFF(idx)           (((idx) * 5U) + 5U)

/** @} */ // end of group TAS2505

#if defined(__cplusplus)
}
#endif

#endif /* TAS2505__H */
