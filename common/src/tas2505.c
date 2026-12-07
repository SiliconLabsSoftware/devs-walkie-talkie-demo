/***************************************************************************//**
 * @file tas2505.c
 * @brief Driver for TAS2505 external I2S codec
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

#include "board_config.h"

#if BOARD_HAVE_TAS2505

#include "i2scodec.h"
#include "tas2505.h"

#include <sl_hal_gpio.h>
#include <sl_i2cspm.h>
#include <sl_i2cspm_instances.h>
#include <sl_udelay.h>

#include <limits.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "pin_config.h"
#include "i2scodec_config.h"

#if !defined(TAS2505_DAC_POWERTUNE)
#error "TAS2505_DAC_POWERTUNE is not defined"
#elif TAS2505_DAC_POWERTUNE == TAS2505_DAC_MODE_PTM_P3_P4
#define TAS2505_HP_GAIN_OFFSET_dB           0U
#elif TAS2505_DAC_POWERTUNE == TAS2505_DAC_MODE_PTM_P2
#define TAS2505_HP_GAIN_OFFSET_dB           4U
#elif TAS2505_DAC_POWERTUNE == TAS2505_DAC_MODE_PTM_P1
#define TAS2505_HP_GAIN_OFFSET_dB           14U
#else
#error "Invalid TAS2505_DAC_POWERTUNE"
#endif

#if !defined(TAS2505_DAC_INSTRUCTION_SET)
#error "TAS2505_DAC_INSTRUCTION_SET is not defined"
#elif TAS2505_DAC_INSTRUCTION_SET == TAS2505_DACINSTRSET_PRB_P1
#define TAS2505_INTERPOLATION_FILTER_A      1U
#define TAS2505_INTERPOLATION_FILTER_B      0U
#define TAS2505_HAS_IIR                     1U
#define TAS2505_BIQUAD_COUNT                6U
#define TAS2505_RESOURCE_CLASS              6U
#elif TAS2505_DAC_INSTRUCTION_SET == TAS2505_DACINSTRSET_PRB_P2
#define TAS2505_INTERPOLATION_FILTER_A      0U
#define TAS2505_INTERPOLATION_FILTER_B      1U
#define TAS2505_HAS_IIR                     0U
#define TAS2505_BIQUAD_COUNT                3U
#define TAS2505_RESOURCE_CLASS              4U
#elif TAS2505_DAC_INSTRUCTION_SET == TAS2505_DACINSTRSET_PRB_P3
#define TAS2505_INTERPOLATION_FILTER_A      0U
#define TAS2505_INTERPOLATION_FILTER_B      1U
#define TAS2505_HAS_IIR                     1U
#define TAS2505_BIQUAD_COUNT                6U
#define TAS2505_RESOURCE_CLASS              4U
#else
#error "Invalid TAS2505_DAC_INSTRUCTION_SET"
#endif

#define TAS2505_INPUT_DISCONNECTED          0U
#define TAS2505_INPUT_LEFT_TO_MASTER        1U
#define TAS2505_INPUT_RIGHT_TO_MASTER       2U
#define TAS2505_INPUT_DOWNMIX_TO_MASTER     3U
#define TAS2505_INPUT_DIFFERENTIAL_M_P      4U
#define TAS2505_INPUT_DIFFERENTIAL_P_M      5U
#define TAS2505_INPUT_LEFT_TO_SECONDARY     8U
#define TAS2505_INPUT_RIGHT_TO_SECONDARY    16U
#define TAS2505_INPUT_DOWNMIX_TO_SECONDARY  (TAS2505_INPUT_LEFT_TO_SECONDARY | TAS2505_INPUT_RIGHT_TO_SECONDARY)

#define TAS2505_DAC_OUTPUT_DISCONNECTED       0U
#define TAS2505_DAC_OUTPUT_LEFT_TO_MASTER     1U
#define TAS2505_DAC_OUTPUT_RIGHT_TO_MASTER    2U
#define TAS2505_DAC_OUTPUT_DOWNMIX_TO_MASTER  3U

#if TAS2505_INTERPOLATION_FILTER_B
// DOSR must be a multiple of 4
#define TAS2505_DOSR_STEP                   4U
#else
// DOSR must be a multiple of 8
#define TAS2505_DOSR_STEP                   8U
#endif

// NDAC = 1..128, shall be as high as possible
// MDAC = 1..128, shall be adjusted to maintain DOSR range, so increase MDAC do decrease DOSR
// DOSR = 1..1024, must be a multiple of TAS2505_DOSR_STEP, a value between 32..128 is preferred
// DOSR * MDAC shall be greater than or equal to TAS2505_DOSRMDAC_MIN
// DOSR * LRCLK shall be between TAS2505_DOSRLRCLK_MIN and TAS2505_DOSRLRCLK_MAX

// R = 1..4
// J = 4..63
// D = 0..9999
// P = 1..8

// Assuming D=0, 4 <= R * J <= 259
// PLL_CLK = (PLL_CLKIN * R * J) / P
#define TAS2505_PLL_D0_CLKIN_DIV_P_MIN      512000U
#define TAS2505_PLL_D0_CLKIN_DIV_P_MAX      20000000U

// Assuming D!=0, R=1
// PLL_CLK = (PLL_CLKIN * (J + D/10000)) / P
// D = ((P * PLL_CLK / PLL_CLKIN) - J) * 10000
#define TAS2505_PLL_R1_CLKIN_DIV_P_MIN      10000000U
#define TAS2505_PLL_R1_CLKIN_DIV_P_MAX      20000000U

#define TAS2505_DAC_CLK_MAX                 49152000U
#define TAS2505_DAC_MOD_CLK_MAX             6758000U

// CODEC_CLKIN = PLL_CLKIN or MCLK, depending on the clocking mode,
// so the input MCLK shall not have a higher frequency than the documented limit.
#define TAS2505_CODEC_CLKIN_MAX             110000000U
// The actual BDIV_CLKIN has already much stronger constraints originating from DAC_CLK and DAC_MOD_CLK.
// Assuming a potential divisor of 1 it is assumed that the requested/input BCLK shall not have a higher
// frequency than the documented limit.

#define TAS2505_MCLK_MAX                    50000000U
#define TAS2505_BCLK_MAX                    14285000U
#define TAS2505_LRCLK_MAX                   192000U

#define TAS2505_DOSRLRCLK_MIN               2800000U
#define TAS2505_DOSRLRCLK_MAX               6200000U
#define TAS2505_DOSRMDAC_MIN                (32U * TAS2505_RESOURCE_CLASS)

// Assuming AVDD=1.8V
// Taking the upper limit of CODEC_CLKIN as there is no reason to let PLL_CLK going higher than it.
#if TAS2505_PLL_HIGH_RANGE
#define TAS2505_PLL_CLK_MIN                 90000000U
// #define TAS2505_PLL_CLK_MAX              150000000U
#define TAS2505_PLL_CLK_MAX                 TAS2505_CODEC_CLKIN_MAX
#else
#define TAS2505_PLL_CLK_MIN                 75000000U
// #define TAS2505_PLL_CLK_MAX              140000000U
#define TAS2505_PLL_CLK_MAX                 TAS2505_CODEC_CLKIN_MAX
#endif

#define TAS2505_BCLK_DIV_INVALID            0xFFFFFFFFU

#if TAS2505_DETECT_ENABLE
static const uint8_t tas2505_detect_values[TAS2505_DETECT_COUNT] = TAS2505_DETECT_VALUES;
#endif

static const int16_t tas2505_ainlr_volume_table[TAS2505_AINLRHPSPK_ATTN_LOWEST_CODE + 1] = {
  [0] = -723, [1] = -667, [2] = -662, [3] = -643, [4] = -627, [5] = -601, [6] = -583, [7] = -567, [8] = -554, [9] = -542,
  [10] = -537, [11] = -527, [12] = -523, [13] = -518, [14] = -514, [15] = -510, [16] = -503, [17] = -500, [18] = -493, [19] = -487,
  [20] = -482, [21] = -479, [22] = -474, [23] = -467, [24] = -462, [25] = -458, [26] = -452, [27] = -448, [28] = -443, [29] = -438,
  [30] = -432, [31] = -427, [32] = -421, [33] = -418, [34] = -412, [35] = -407, [36] = -402, [37] = -397, [38] = -392, [39] = -387,
  [40] = -382, [41] = -377, [42] = -372, [43] = -367, [44] = -361, [45] = -357, [46] = -352, [47] = -346, [48] = -341, [49] = -336,
  [50] = -331, [51] = -326, [52] = -321, [53] = -316, [54] = -311, [55] = -306, [56] = -301, [57] = -296, [58] = -291, [59] = -286,
  [60] = -281, [61] = -276, [62] = -271, [63] = -266, [64] = -261, [65] = -256, [66] = -251, [67] = -246, [68] = -241, [69] = -236,
  [70] = -231, [71] = -226, [72] = -221, [73] = -216, [74] = -211, [75] = -206, [76] = -201, [77] = -196, [78] = -191, [79] = -186,
  [80] = -181, [81] = -175, [82] = -171, [83] = -165, [84] = -160, [85] = -156, [86] = -151, [87] = -146, [88] = -141, [89] = -135,
  [90] = -130, [91] = -125, [92] = -120, [93] = -115, [94] = -110, [95] = -105, [96] = -100, [97] =  -95, [98] =  -90, [99] =  -85,
  [100] =  -80, [101] =  -75, [102] =  -70, [103] =  -65, [104] =  -60, [105] =  -55, [106] =  -50, [107] =  -45, [108] =  -40, [109] =  -35,
  [110] =  -30, [111] =  -25, [112] =  -20, [113] =  -15, [114] =  -10, [115] =   -5, [116] =    0,
};

#define TAS2505_HP_COMBINED_EXTRA_ENTRIES   58U
#define TAS2505_HP_COMBINED_ENTRIES         (TAS2505_AINLRHPSPK_ATTN_LOWEST_CODE + 1U + TAS2505_HP_COMBINED_EXTRA_ENTRIES)

#define TAS2505_HP_COMBINED_0dB_POS         TAS2505_AINLRHPSPK_ATTN_LOWEST_CODE

static const int16_t tas2505_hp_combined_volume_table[TAS2505_HP_COMBINED_ENTRIES] = {
  [0] = -723, [1] = -667, [2] = -662, [3] = -643, [4] = -627, [5] = -601, [6] = -583, [7] = -567, [8] = -554, [9] = -542,
  [10] = -537, [11] = -527, [12] = -523, [13] = -518, [14] = -514, [15] = -510, [16] = -503, [17] = -500, [18] = -493, [19] = -487,
  [20] = -482, [21] = -479, [22] = -474, [23] = -467, [24] = -462, [25] = -458, [26] = -452, [27] = -448, [28] = -443, [29] = -438,
  [30] = -432, [31] = -427, [32] = -421, [33] = -418, [34] = -412, [35] = -407, [36] = -402, [37] = -397, [38] = -392, [39] = -387,
  [40] = -382, [41] = -377, [42] = -372, [43] = -367, [44] = -361, [45] = -357, [46] = -352, [47] = -346, [48] = -341, [49] = -336,
  [50] = -331, [51] = -326, [52] = -321, [53] = -316, [54] = -311, [55] = -306, [56] = -301, [57] = -296, [58] = -291, [59] = -286,
  [60] = -281, [61] = -276, [62] = -271, [63] = -266, [64] = -261, [65] = -256, [66] = -251, [67] = -246, [68] = -241, [69] = -236,
  [70] = -231, [71] = -226, [72] = -221, [73] = -216, [74] = -211, [75] = -206, [76] = -201, [77] = -196, [78] = -191, [79] = -186,
  [80] = -181, [81] = -175, [82] = -171, [83] = -165, [84] = -160, [85] = -156, [86] = -151, [87] = -146, [88] = -141, [89] = -135,
  [90] = -130, [91] = -125, [92] = -120, [93] = -115, [94] = -110, [95] = -105, [96] = -100, [97] =  -95, [98] =  -90, [99] =  -85,
  [100] =  -80, [101] =  -75, [102] =  -70, [103] =  -65, [104] =  -60, [105] =  -55, [106] =  -50, [107] =  -45, [108] =  -40, [109] =  -35,
  [110] =  -30, [111] =  -25, [112] =  -20, [113] =  -15, [114] =  -10, [115] =   -5, [116] =    0, [117] =    5, [118] =   10, [119] =   15,
  [120] =   20, [121] =   25, [122] =   30, [123] =   35, [124] =   40, [125] =   45, [126] =   50, [127] =   55, [128] =   60, [129] =   65,
  [130] =   70, [131] =   75, [132] =   80, [133] =   85, [134] =   90, [135] =   95, [136] =  100, [137] =  105, [138] =  110, [139] =  115,
  [140] =  120, [141] =  125, [142] =  130, [143] =  135, [144] =  140, [145] =  145, [146] =  150, [147] =  155, [148] =  160, [149] =  165,
  [150] =  170, [151] =  175, [152] =  180, [153] =  185, [154] =  190, [155] =  195, [156] =  200, [157] =  205, [158] =  210, [159] =  215,
  [160] =  220, [161] =  225, [162] =  230, [163] =  235, [164] =  240, [165] =  245, [166] =  250, [167] =  255, [168] =  260, [169] =  265,
  [170] =  270, [171] =  275, [172] =  280, [173] =  285, [174] =  290,
};

typedef struct tas2505_spk_amplifier_config {
  uint8_t next;                 // Start of the next section.
  uint8_t entries;              // Number of entries in the current section. Shall be 0 for the base.
  uint8_t gain_code;            // SPK amplifier gain setting to use.
                                // For example, TAS2505_SPK_AMPLIFIER_GAIN_12_dB.
} tas2505_spk_amplifier_config_t;

#define TAS2505_SPK_COMBINED_6dB_START      0U
#define TAS2505_SPK_COMBINED_6dB_ENTRIES    117U
#define TAS2505_SPK_COMBINED_12dB_START     (TAS2505_SPK_COMBINED_6dB_START + TAS2505_SPK_COMBINED_6dB_ENTRIES)
#define TAS2505_SPK_COMBINED_12dB_ENTRIES   12U
#define TAS2505_SPK_COMBINED_18dB_START     (TAS2505_SPK_COMBINED_12dB_START + TAS2505_SPK_COMBINED_12dB_ENTRIES)
#define TAS2505_SPK_COMBINED_18dB_ENTRIES   12U
#define TAS2505_SPK_COMBINED_24dB_START     (TAS2505_SPK_COMBINED_18dB_START + TAS2505_SPK_COMBINED_18dB_ENTRIES)
#define TAS2505_SPK_COMBINED_24dB_ENTRIES   12U
#define TAS2505_SPK_COMBINED_32dB_START     (TAS2505_SPK_COMBINED_24dB_START + TAS2505_SPK_COMBINED_24dB_ENTRIES)
#define TAS2505_SPK_COMBINED_32dB_ENTRIES   16U

// How much extra entries present due to encoding the amplification in the SPK volume table.
#define TAS2505_SPK_COMBINED_ENTRIES        (TAS2505_SPK_COMBINED_6dB_ENTRIES + TAS2505_SPK_COMBINED_12dB_ENTRIES + TAS2505_SPK_COMBINED_18dB_ENTRIES + TAS2505_SPK_COMBINED_24dB_ENTRIES + TAS2505_SPK_COMBINED_32dB_ENTRIES)

#define TAS2505_SPK_COMBINED_6dB_POS        (TAS2505_SPK_COMBINED_6dB_START + TAS2505_SPK_COMBINED_6dB_ENTRIES - 1U)

#define TAS2505_SPK_AMPLIFIER_CONFIG_COUNT  5U

static const tas2505_spk_amplifier_config_t tas2505_spk_amplifier_config[TAS2505_SPK_AMPLIFIER_CONFIG_COUNT] = {
  {
    .next = TAS2505_SPK_COMBINED_12dB_START,
    .entries = 0U,
    .gain_code = TAS2505_SPK_AMPLIFIER_GAIN_6_dB,
  },

  {
    .next = TAS2505_SPK_COMBINED_18dB_START,
    .entries = TAS2505_SPK_COMBINED_12dB_ENTRIES,
    .gain_code = TAS2505_SPK_AMPLIFIER_GAIN_12_dB,
  },

  {
    .next = TAS2505_SPK_COMBINED_24dB_START,
    .entries = TAS2505_SPK_COMBINED_18dB_ENTRIES,
    .gain_code = TAS2505_SPK_AMPLIFIER_GAIN_18_dB,
  },

  {
    .next = TAS2505_SPK_COMBINED_32dB_START,
    .entries = TAS2505_SPK_COMBINED_24dB_ENTRIES,
    .gain_code = TAS2505_SPK_AMPLIFIER_GAIN_24_dB,
  },

  {
    .next = TAS2505_SPK_COMBINED_ENTRIES, // End of the table.
    .entries = TAS2505_SPK_COMBINED_32dB_ENTRIES,
    .gain_code = TAS2505_SPK_AMPLIFIER_GAIN_32_dB,
  },
};

static const int16_t tas2505_spk_combined_volume_table[TAS2505_SPK_COMBINED_ENTRIES] = {
  [0] = -663, [1] = -627, [2] = -602, [3] = -583, [4] = -567, [5] = -542, [6] = -523, [7] = -507, [8] = -494, [9] = -482,
  [10] = -477, [11] = -467, [12] = -463, [13] = -458, [14] = -454, [15] = -450, [16] = -443, [17] = -440, [18] = -433, [19] = -427,
  [20] = -422, [21] = -419, [22] = -414, [23] = -407, [24] = -402, [25] = -398, [26] = -392, [27] = -388, [28] = -383, [29] = -378,
  [30] = -372, [31] = -367, [32] = -361, [33] = -358, [34] = -352, [35] = -347, [36] = -342, [37] = -337, [38] = -332, [39] = -327,
  [40] = -322, [41] = -317, [42] = -311, [43] = -307, [44] = -301, [45] = -297, [46] = -292, [47] = -286, [48] = -281, [49] = -276,
  [50] = -271, [51] = -267, [52] = -261, [53] = -256, [54] = -251, [55] = -246, [56] = -241, [57] = -236, [58] = -231, [59] = -226,
  [60] = -221, [61] = -216, [62] = -211, [63] = -206, [64] = -201, [65] = -196, [66] = -191, [67] = -186, [68] = -181, [69] = -176,
  [70] = -171, [71] = -166, [72] = -161, [73] = -156, [74] = -151, [75] = -146, [76] = -141, [77] = -136, [78] = -131, [79] = -126,
  [80] = -121, [81] = -115, [82] = -111, [83] = -105, [84] = -100, [85] =  -96, [86] =  -91, [87] =  -86, [88] =  -81, [89] =  -75,
  [90] =  -70, [91] =  -65, [92] =  -60, [93] =  -55, [94] =  -50, [95] =  -45, [96] =  -40, [97] =  -35, [98] =  -30, [99] =  -25,
  [100] =  -20, [101] =  -15, [102] =  -10, [103] =   -5, [104] =    0, [105] =    5, [106] =   10, [107] =   15, [108] =   20, [109] =   25,
  [110] =   30, [111] =   35, [112] =   40, [113] =   45, [114] =   50, [115] =   55, [116] =   60, [117] =   65, [118] =   70, [119] =   75,
  [120] =   80, [121] =   85, [122] =   90, [123] =   95, [124] =  100, [125] =  105, [126] =  110, [127] =  115, [128] =  120, [129] =  125,
  [130] =  130, [131] =  135, [132] =  140, [133] =  145, [134] =  150, [135] =  155, [136] =  160, [137] =  165, [138] =  170, [139] =  175,
  [140] =  180, [141] =  185, [142] =  190, [143] =  195, [144] =  200, [145] =  205, [146] =  210, [147] =  215, [148] =  220, [149] =  225,
  [150] =  230, [151] =  235, [152] =  240, [153] =  245, [154] =  250, [155] =  255, [156] =  260, [157] =  265, [158] =  270, [159] =  275,
  [160] =  280, [161] =  285, [162] =  290, [163] =  295, [164] =  300, [165] =  305, [166] =  310, [167] =  315, [168] =  320,
};

typedef struct tas2505_iir_coefficients {
  int32_t n0;
  int32_t n1;
  int32_t d1;
} tas2505_iir_coefficients_t;

typedef struct tas2505_biquad_coefficients {
  int32_t n0;
  int32_t n1;
  int32_t n2;
  int32_t d1;
  int32_t d2;
} tas2505_biquad_coefficients_t;

typedef struct tas2505_filter_config {
  unsigned int has_iir : 1U;
  unsigned int biquad_count : 3U;

#if TAS2505_HAS_IIR
  tas2505_iir_coefficients_t iir;
#endif

  tas2505_biquad_coefficients_t biquads[TAS2505_BIQUAD_COUNT];
} tas2505_filter_config_t;

static const tas2505_filter_config_t filter_unity = {
  .has_iir = TAS2505_HAS_IIR,
  .biquad_count = TAS2505_BIQUAD_COUNT,

#if TAS2505_HAS_IIR
  .iir = { .n0 = 0x7FFFFF, },
#endif

  .biquads = {
    [0] = { .n0 = 0x7FFFFF, },
    [1] = { .n0 = 0x7FFFFF, },
    [2] = { .n0 = 0x7FFFFF, },
#if TAS2505_BIQUAD_COUNT == 6U
    [3] = { .n0 = 0x7FFFFF, },
    [4] = { .n0 = 0x7FFFFF, },
    [5] = { .n0 = 0x7FFFFF, },
#endif
  },
};

static const sl_gpio_t tas2505_reset_gpio = {
  .port = TAS2505_RST_PORT,
  .pin = TAS2505_RST_PIN,
};

typedef struct tas2505_clock_config {
  unsigned int dosr;
  unsigned int plld;
  unsigned int iface3_reg;
  unsigned int bclk_reg;
  unsigned int ndac_reg;
  unsigned int mdac_reg;
  unsigned int pllpr_reg;
  unsigned int pllj_reg;
  bool use_pll;
} tas2505_clock_config_t;

// NOLINTBEGIN(cppcoreguidelines-avoid-magic-numbers,readability-magic-numbers)
#define MCLK_FREQ_COUNT 14U
static const unsigned int mclk_freqs[MCLK_FREQ_COUNT] = { 48000000U, 19200000U, 16000000U, 13000000U, 12288000U, 12000000U, 11289600U, 8192000U, 6144000U, 5644800U, 4096000U, 3072000U, 2822400U, 2048000U, };

#define LRCLK_FREQ_COUNT 10U
static const unsigned int lrclk_freqs[LRCLK_FREQ_COUNT] = { 48000U, 44100U, 32000U, 24000U, 22050U, 16000U, 12000U, 11025U, 8000U, 4000U, };

#define BIT_DEPTH_COUNT 3U
static const unsigned int bit_depths[BIT_DEPTH_COUNT] = { 16U, 24U, 32U, };
// NOLINTEND(cppcoreguidelines-avoid-magic-numbers,readability-magic-numbers)

static bool i2scodec_inited = false;

static i2scodec_mixer_source_t mixer_left = CODEC_SOURCE_DISABLED;
static i2scodec_mixer_source_t mixer_right = CODEC_SOURCE_DISABLED;
static uint8_t inout_power_control = 0x00U;
static uint8_t master_volume_combined_code = TAS2505_SPK_COMBINED_6dB_POS;
static uint8_t secondary_volume_combined_code = TAS2505_HP_COMBINED_0dB_POS;
static uint8_t line_left_code = TAS2505_AINLRHPSPK_ATTN_0dB;
static uint8_t line_right_code = TAS2505_AINLRHPSPK_ATTN_0dB;
static int8_t dac_volume = 0U;
static bool master_muted = true;
static bool secondary_muted = true;
static bool line_left_muted = true;
static bool line_right_muted = true;
static bool line_left_power = false;
static bool line_right_power = false;
static bool dac_muted = true;

static uint8_t current_page = TAS2505_DEFAULT_PAGE;

static bool tas2505_write_page_register(uint8_t reg, uint8_t value)
{
  I2C_TransferReturn_TypeDef ret;
  I2C_TransferSeq_TypeDef seq = {
    .addr = TAS2505_DEV_ADDR << 1U,
      .flags = I2C_FLAG_WRITE_WRITE,
      .buf = {
      { .data = &reg, .len = sizeof(reg) },
      { .data = &value, .len = sizeof(value) },
      },
  };

  if (reg > TAS2505_PAGE_LAST_REG) {
    printf("%s: Register 0x%02x is out of bounds.\n", __func__, reg);

    return false;
  }

  ret = I2CSPM_Transfer(sl_i2cspm_inst, &seq);
  if (ret != i2cTransferDone) {
    printf("%s: Failed to write 0x%02x to register 0x%02x (%d)\n",
           __func__, value, reg, ret);

    return false;
  }

  return true;
}

static bool tas2505_set_page(uint8_t page)
{
  if ((page > TAS2505_PAGE_ANALOG && page < TAS2505_PAGE_DAC_COEFF_A_FIRST)
      || (page > TAS2505_PAGE_DAC_COEFF_A_LAST && page < TAS2505_PAGE_DAC_COEFF_B_FIRST)
      || (page > TAS2505_PAGE_DAC_COEFF_B_LAST)) {
    printf("%s: Invalid page %u.\n", __func__, (unsigned int)page);

    return false;
  }

  if (current_page == page) {
    return true;
  }

  if (!tas2505_write_page_register(TAS2505_REG_PAGECTL, page)) {
    return false;
  }

  current_page = page;

  return true;
}

static bool tas2505_write_paged_reg(unsigned int page_reg, uint8_t value)
{
  if (!tas2505_set_page((uint8_t)TAS2505_HIGH_BYTE(page_reg))) {
    return false;
  }

  return tas2505_write_page_register((uint8_t)TAS2505_LOW_BYTE(page_reg), value);
}

static bool tas2505_read_paged_regs(unsigned int page_reg, uint8_t *values, unsigned int count)
{
  I2C_TransferReturn_TypeDef ret;
  I2C_TransferSeq_TypeDef seq = {
    .addr = TAS2505_DEV_ADDR << 1U,
      .flags = I2C_FLAG_WRITE_READ,
      .buf = {
      // Little-endian assumed, the first byte is the register address.
      { .data = (uint8_t *)&page_reg, .len = sizeof(uint8_t) },
      { .data = values, .len = (uint16_t)(count * sizeof(uint8_t)) },
      },
  };

  if (!values || count == 0U) {
    printf("%s: Called with invalid parameters.\n", __func__);
    return false;
  }

  if (!tas2505_set_page((uint8_t)TAS2505_HIGH_BYTE(page_reg))) {
    return false;
  }

  ret = I2CSPM_Transfer(sl_i2cspm_inst, &seq);
  if (ret != i2cTransferDone) {
    printf("%s: Failed to read registers starting from P%u/R0x%02x (%d)\n",
           __func__, TAS2505_HIGH_BYTE(page_reg), TAS2505_LOW_BYTE(page_reg), ret);
    return false;
  }

  return true;
}

#if 0
static bool tas2505_write_paged_regs(unsigned int page_reg, uint8_t *values, unsigned int count)
{
  I2C_TransferReturn_TypeDef ret;
  I2C_TransferSeq_TypeDef seq = {
    .addr = TAS2505_DEV_ADDR << 1U,
      .flags = I2C_FLAG_WRITE_WRITE,
      .buf = {
      { .data = (uint8_t *)&page_reg, .len = sizeof(uint8_t) },
      { .data = values, .len = count * sizeof(uint8_t) },
      },
  };

  if (!values || count == 0U) {
    printf("%s: Called with invalid parameters.\n", __func__);
    return false;
  }

  if (!tas2505_set_page(page_reg >> 8U)) {
    return false;
  }

  ret = I2CSPM_Transfer(sl_i2cspm_inst, &seq);
  if (ret != i2cTransferDone) {
    printf("%s: Failed to write registers starting from P%u/R0x%02x (%d)\n",
           __func__, page_reg >> 8U, page_reg & 0xFFU, ret);

    return false;
  }

  return true;
}
#endif

// NOLINTBEGIN(cppcoreguidelines-avoid-magic-numbers,readability-magic-numbers)
static bool tas2505_load_filter_config(uint16_t base, const tas2505_filter_config_t *config)
{
  uint32_t iir_n0, iir_n1, iir_d1;

  if (!config) {
    printf("%s: Called with invalid parameters.\n", __func__);

    return false;
  }

  if (!TAS2505_HAS_IIR && config->has_iir) {
    printf("%s: IIR filter is not supported.\n", __func__);

    return false;
  }

  if (config->biquad_count > TAS2505_BIQUAD_COUNT) {
    printf("%s: Biquad count %d is out of bounds.\n", __func__, (int)config->biquad_count);

    return false;
  }

  if (config->has_iir) {
    iir_n0 = (uint32_t)config->iir.n0;
    iir_n1 = (uint32_t)config->iir.n1;
    iir_d1 = (uint32_t)config->iir.d1;
  } else {
    iir_n0 = 0x7FFFFF;
    iir_n1 = 0x000000;
    iir_d1 = 0x000000;
  }

  if (!tas2505_write_paged_reg(base + TAS2505_DAC_COEFF_REL_ADDR(TAS2505_DAC_IIR_N0_COEFF), (iir_n0 >> 16U) & 0xFFU)
      || !tas2505_write_paged_reg(base + TAS2505_DAC_COEFF_REL_ADDR(TAS2505_DAC_IIR_N0_COEFF) + 1U, (iir_n0 >> 8U) & 0xFFU)
      || !tas2505_write_paged_reg(base + TAS2505_DAC_COEFF_REL_ADDR(TAS2505_DAC_IIR_N0_COEFF) + 2U, (iir_n0 >> 0U) & 0xFFU)
      || !tas2505_write_paged_reg(base + TAS2505_DAC_COEFF_REL_ADDR(TAS2505_DAC_IIR_N1_COEFF), (iir_n1 >> 16U) & 0xFFU)
      || !tas2505_write_paged_reg(base + TAS2505_DAC_COEFF_REL_ADDR(TAS2505_DAC_IIR_N1_COEFF) + 1U, (iir_n1 >> 8U) & 0xFFU)
      || !tas2505_write_paged_reg(base + TAS2505_DAC_COEFF_REL_ADDR(TAS2505_DAC_IIR_N1_COEFF) + 2U, (iir_n1 >> 0U) & 0xFFU)
      || !tas2505_write_paged_reg(base + TAS2505_DAC_COEFF_REL_ADDR(TAS2505_DAC_IIR_D1_COEFF), (iir_d1 >> 16U) & 0xFFU)
      || !tas2505_write_paged_reg(base + TAS2505_DAC_COEFF_REL_ADDR(TAS2505_DAC_IIR_D1_COEFF) + 1U, (iir_d1 >> 8U) & 0xFFU)
      || !tas2505_write_paged_reg(base + TAS2505_DAC_COEFF_REL_ADDR(TAS2505_DAC_IIR_D1_COEFF) + 2U, (iir_d1 >> 0U) & 0xFFU)) {
    return false;
  }

  for (unsigned int i = 0U; i < config->biquad_count; i++) {
    uint32_t n0 = (uint32_t)config->biquads[i].n0;
    uint32_t n1 = (uint32_t)config->biquads[i].n1;
    uint32_t n2 = (uint32_t)config->biquads[i].n2;
    uint32_t d1 = (uint32_t)config->biquads[i].d1;
    uint32_t d2 = (uint32_t)config->biquads[i].d2;

    if (!tas2505_write_paged_reg(base + TAS2505_DAC_COEFF_REL_ADDR(TAS2505_BIQUAD_N0_COEFF(i)), (n0 >> 16U) & 0xFFU)
        || !tas2505_write_paged_reg(base + TAS2505_DAC_COEFF_REL_ADDR(TAS2505_BIQUAD_N0_COEFF(i)) + 1U, (n0 >> 8U) & 0xFFU)
        || !tas2505_write_paged_reg(base + TAS2505_DAC_COEFF_REL_ADDR(TAS2505_BIQUAD_N0_COEFF(i)) + 2U, (n0 >> 0U) & 0xFFU)
        || !tas2505_write_paged_reg(base + TAS2505_DAC_COEFF_REL_ADDR(TAS2505_BIQUAD_N1_COEFF(i)), (n1 >> 16U) & 0xFFU)
        || !tas2505_write_paged_reg(base + TAS2505_DAC_COEFF_REL_ADDR(TAS2505_BIQUAD_N1_COEFF(i)) + 1U, (n1 >> 8U) & 0xFFU)
        || !tas2505_write_paged_reg(base + TAS2505_DAC_COEFF_REL_ADDR(TAS2505_BIQUAD_N1_COEFF(i)) + 2U, (n1 >> 0U) & 0xFFU)
        || !tas2505_write_paged_reg(base + TAS2505_DAC_COEFF_REL_ADDR(TAS2505_BIQUAD_N2_COEFF(i)), (n2 >> 16U) & 0xFFU)
        || !tas2505_write_paged_reg(base + TAS2505_DAC_COEFF_REL_ADDR(TAS2505_BIQUAD_N2_COEFF(i)) + 1U, (n2 >> 8U) & 0xFFU)
        || !tas2505_write_paged_reg(base + TAS2505_DAC_COEFF_REL_ADDR(TAS2505_BIQUAD_N2_COEFF(i)) + 2U, (n2 >> 0U) & 0xFFU)
        || !tas2505_write_paged_reg(base + TAS2505_DAC_COEFF_REL_ADDR(TAS2505_BIQUAD_D1_COEFF(i)), (d1 >> 16U) & 0xFFU)
        || !tas2505_write_paged_reg(base + TAS2505_DAC_COEFF_REL_ADDR(TAS2505_BIQUAD_D1_COEFF(i)) + 1U, (d1 >> 8U) & 0xFFU)
        || !tas2505_write_paged_reg(base + TAS2505_DAC_COEFF_REL_ADDR(TAS2505_BIQUAD_D1_COEFF(i)) + 2U, (d1 >> 0U) & 0xFFU)
        || !tas2505_write_paged_reg(base + TAS2505_DAC_COEFF_REL_ADDR(TAS2505_BIQUAD_D2_COEFF(i)), (d2 >> 16U) & 0xFFU)
        || !tas2505_write_paged_reg(base + TAS2505_DAC_COEFF_REL_ADDR(TAS2505_BIQUAD_D2_COEFF(i)) + 1U, (d2 >> 8U) & 0xFFU)
        || !tas2505_write_paged_reg(base + TAS2505_DAC_COEFF_REL_ADDR(TAS2505_BIQUAD_D2_COEFF(i)) + 2U, (d2 >> 0U) & 0xFFU)) {
      return false;
    }
  }

  return true;
}
// NOLINTEND(cppcoreguidelines-avoid-magic-numbers,readability-magic-numbers)

bool tas2505_update_filter_config(const tas2505_filter_config_t *config)
{
  bool ret;
  uint8_t filter_reg;

  if (!i2scodec_inited) {
    return false;
  }

  if (!tas2505_read_paged_regs(TAS2505_REG_DAC_FILTER, &filter_reg, 1U)) {
    return false;
  }

  ret = tas2505_load_filter_config((filter_reg & TAS2505_DAC_FILTER_ACTIVE_B) ? TAS2505_DAC_BUFFER_BASE_A : TAS2505_DAC_BUFFER_BASE_B, config);
  if (!ret) {
    return false;
  }

  filter_reg |= TAS2505_DAC_FILTER_SWITCH_BUFFER;

  if (!tas2505_write_paged_reg(TAS2505_REG_DAC_FILTER, filter_reg)) {
    return false;
  }

  return true;
}

// TODO: shall BCLK frequency be configured for follower mode as well?
static bool tas2505_find_direct_clock(tas2505_clock_config_t *config,
                                      unsigned int codec_clkin,
                                      unsigned int bclk_freq,
                                      unsigned int lrclk_freq,
                                      bool leader)
{
  if (!config || !codec_clkin || !bclk_freq || !lrclk_freq) {
    printf("%s: Called with invalid parameters.\n", __func__);

    return false;
  }

  // TODO: is prefiltering possible?

  for (unsigned int dosr = TAS2505_DOSR_MAX; dosr > TAS2505_DOSR_STEP; dosr -= TAS2505_DOSR_STEP) {
    unsigned int bclk_dac_mod_div = TAS2505_BCLK_DIV_INVALID;
    unsigned int dac_mod_clk = lrclk_freq * dosr;

    if (dac_mod_clk < TAS2505_DOSRLRCLK_MIN) {
      // Too low, impossible.
      return false;
    }

    // The reference guide seems to be outdated at places and has contradicting information about clocking limits.
    // For example, the PLL calculations have fixed ranges:
    //    80 MHz ≤ (PLL_CLKIN × J × R / P) ≤ 110 MHz
    //    80 MHz ≤ (PLL_CLKIN × J.D / P) ≤ 110 MHz
    // While Table 3-15. PLL_CLK Frequency Range lists downwards/upwards-wise wider ranges depending on the AVDD voltage
    // and the PLL mode.
    // But, oh, CODEC_CLKIN also has a limit, so there is no reason to let PLL_CLK going higher than it.
    // The same happens with DAC_CLK and DAC_MOD_CLK. Table 3-14. Maximum TAS2505 Clock Frequencies lists explicit upper limits,
    // while the DAC setup section shows a narrower constraint:
    //    2.8 MHz < DOSR x DAC_fS < 6.2 MHz

    if (dac_mod_clk > TAS2505_DOSRLRCLK_MAX) {
      // Too high, continue with next (lower) DOSR.
      continue;
    }

    if (leader) {
      unsigned int divisor = dac_mod_clk / bclk_freq;

      if (divisor >= TAS2505_BCLK_N_MIN && divisor <= TAS2505_BCLK_N_MAX && (dac_mod_clk % bclk_freq) == 0U) {
        bclk_dac_mod_div = divisor;
      }
    }

    // Using the lowest working mdac guarantees the highest working ndac possible.
    for (unsigned int mdac_div = 1U; mdac_div <= TAS2505_MDAC_MAX; mdac_div++) {
      unsigned int bclk_dac_div = TAS2505_BCLK_DIV_INVALID;
      unsigned int dac_clk = dac_mod_clk * mdac_div;

      if (dac_clk > TAS2505_DAC_CLK_MAX) {
        // Too high, continue with next (lower) DOSR.
        break;
      }

      unsigned int combined = dosr * mdac_div;

      if (combined < TAS2505_DOSRMDAC_MIN) {
        // Too low, continue with next (higher) MDAC.
        continue;
      }

      if (leader) {
        unsigned int divisor = dac_clk / bclk_freq;

        if (divisor < TAS2505_BCLK_N_MIN || divisor > TAS2505_BCLK_N_MAX || (dac_clk % bclk_freq) != 0U) {
          // If DAC_MOD clock is not a good source for generating BCLK,
          // DAC clock must be the only option, so if it is not OK, keep going
          if (bclk_dac_mod_div == TAS2505_BCLK_DIV_INVALID) {
            continue;
          }
        } else {
          bclk_dac_div = divisor;
        }
      }

      unsigned int ndac_div = codec_clkin / dac_clk;
      unsigned int ndac_mod = codec_clkin % dac_clk;

      if (ndac_div < TAS2505_NDAC_MIN || ndac_div > TAS2505_NDAC_MAX || ndac_mod != 0U) {
        continue;
      }

      // Since mdac_div is going up, ndac_div will go down, so the first found is going to be the highest.
      config->dosr = dosr;
      config->mdac_reg = TAS2505_MDAC(mdac_div);
      config->ndac_reg = TAS2505_NDAC(ndac_div);

      // Prefer deriving BCLK from DAC clock if possible.
      if (bclk_dac_div != TAS2505_BCLK_DIV_INVALID) {
        config->iface3_reg = TAS2505_IFACE3_BDIV_CLKIN(TAS2505_IFACE3_BDIV_CLKIN_DAC);
        config->bclk_reg = TAS2505_BCLK_N(bclk_dac_div);
      } else {
        config->iface3_reg = TAS2505_IFACE3_BDIV_CLKIN(TAS2505_IFACE3_BDIV_CLKIN_DAC_MOD);
        config->bclk_reg = TAS2505_BCLK_N(bclk_dac_mod_div);
      }

      return true;
    }
  }

  return false;
}

static bool tas2505_find_pll_clock(tas2505_clock_config_t *config,
                                   unsigned int pll_clkin,
                                   unsigned int bclk_freq,
                                   unsigned int lrclk_freq,
                                   bool leader)
{
  if (!config || !pll_clkin || !bclk_freq || !lrclk_freq) {
    printf("%s: Called with invalid parameters.\n", __func__);

    return false;
  }

  // Try with D=0 first.

  for (unsigned int p = TAS2505_PLLPR_P_MIN; p <= TAS2505_PLLPR_P_MAX; p++) {
    // TODO: how to handle if pll_clkin is not a multiple of p?
    // the example configurations has only entries where PLLP is a divisor of PLL_CLKIN
    unsigned int pll_clkin_div_p = pll_clkin / p;

    if (pll_clkin_div_p < TAS2505_PLL_D0_CLKIN_DIV_P_MIN) {
      break;
    }

    if (pll_clkin_div_p > TAS2505_PLL_D0_CLKIN_DIV_P_MAX) {
      // Too high, continue with next P.
      continue;
    }

    unsigned int rj_min = TAS2505_PLL_CLK_MIN * p / pll_clkin;
    if (rj_min > TAS2505_PLLPR_R_MAX * TAS2505_PLLJ_MAX) {
      // Too high, impossible.
      break;
    }

    unsigned int rj_max = ((TAS2505_PLL_CLK_MAX * p) + (pll_clkin - 1U)) / pll_clkin;
    if (rj_max < TAS2505_PLLPR_R_MIN * TAS2505_PLLJ_MIN) {
      // Too low, continue with next P.
      continue;
    }

    if (rj_min < TAS2505_PLLPR_R_MIN * TAS2505_PLLJ_MIN) {
      rj_min = TAS2505_PLLPR_R_MIN * TAS2505_PLLJ_MIN;
    }

    if (rj_max > TAS2505_PLLPR_R_MAX * TAS2505_PLLJ_MAX) {
      rj_max = TAS2505_PLLPR_R_MAX * TAS2505_PLLJ_MAX;
    }

    for (unsigned int rj = rj_min; rj <= rj_max; rj++) {
      for (unsigned int r = TAS2505_PLLPR_R_MIN; r <= TAS2505_PLLPR_R_MAX; r++) {
        unsigned int j = rj / r;

        if (j < TAS2505_PLLJ_MIN || j > TAS2505_PLLJ_MAX || (rj % r)) {
          // Too high, continue with next R.
          continue;
        }

        uint64_t num = (uint64_t)pll_clkin * rj;

        // TODO: how to handle if num is not a multiple of p?
        unsigned int pll_clk = (unsigned int)(num / p);

        if (pll_clk < TAS2505_PLL_CLK_MIN) {
          // Too low, continue with next RJ.
          break;
        }

        if (pll_clk > TAS2505_PLL_CLK_MAX) {
          // Too high, continue with next P.
          goto next_p;
        }

        bool ret = tas2505_find_direct_clock(config, pll_clk, bclk_freq, lrclk_freq, leader);
        if (ret) {
          config->pllpr_reg = TAS2505_PLLPR_P(p) | TAS2505_PLLPR_R(r);
          config->pllj_reg = TAS2505_PLLJ(j);
          config->plld = 0U;

          return true;
        }
      }
    }
    next_p:;
  }

  // Try with R=1 next.

  for (unsigned int p = TAS2505_PLLPR_P_MIN; p <= TAS2505_PLLPR_P_MAX; p++) {
    // TODO: how to handle if pll_clkin is not a multiple of p?
    // the example configurations has only entries where PLLP is a divisor of PLL_CLKIN
    unsigned int pll_clkin_div_p = pll_clkin / p;

    if (pll_clkin_div_p < TAS2505_PLL_R1_CLKIN_DIV_P_MIN) {
      // Too low, impossible.
      return false;
    }

    if (pll_clkin_div_p > TAS2505_PLL_R1_CLKIN_DIV_P_MAX) {
      // Too high, continue with next P.
      continue;
    }

    unsigned int jd_min = (unsigned int)(((uint64_t)TAS2505_PLL_CLK_MIN * p * TAS2505_PLL_D_SCALE) / pll_clkin);
    if (jd_min > TAS2505_PLL_JD_MAX) {
      // Too high, impossible.
      return false;
    }

    unsigned int jd_max = (unsigned int)((((uint64_t)TAS2505_PLL_CLK_MAX * p * TAS2505_PLL_D_SCALE) + (pll_clkin - 1U)) / pll_clkin);
    if (jd_max < TAS2505_PLL_JD_MIN) {
      // Too low, continue with next P.
      continue;
    }

    if (jd_min < TAS2505_PLL_JD_MIN) {
      jd_min = TAS2505_PLL_JD_MIN;
    }

    if (jd_max > TAS2505_PLL_JD_MAX) {
      jd_max = TAS2505_PLL_JD_MAX;
    }

    for (unsigned int jd = jd_min; jd <= jd_max; jd++) {
      unsigned int pll_clk = (unsigned int)(((uint64_t)pll_clkin * jd) / (uint32_t)(p * TAS2505_PLL_D_SCALE));

      if (pll_clk < TAS2505_PLL_CLK_MIN) {
        // Too low, continue with next JD.
        continue;
      }

      if (pll_clk > TAS2505_PLL_CLK_MAX) {
        // Too high, continue with next P.
        break;
      }

      bool ret = tas2505_find_direct_clock(config, pll_clk, bclk_freq, lrclk_freq, leader);
      if (ret) {
        config->pllpr_reg = TAS2505_PLLPR_P(p) | TAS2505_PLLPR_R(1U);
        config->pllj_reg = TAS2505_PLLJ(jd / TAS2505_PLL_D_SCALE);
        config->plld = jd % TAS2505_PLL_D_SCALE;

        return true;
      }
    }
  }

  return false;
}

static bool tas2505_build_clock_config(tas2505_clock_config_t *config,
                                       unsigned int mclk_freq,
                                       unsigned int bclk_freq,
                                       unsigned int lrclk_freq,
                                       bool leader)
{
  bool ret;

  if (!config || !mclk_freq || !bclk_freq || !lrclk_freq) {
    printf("%s: Called with invalid parameters.\n", __func__);
    return false;
  }

  config->use_pll = false;
  ret = tas2505_find_direct_clock(config, mclk_freq, bclk_freq, lrclk_freq, leader);
  if (ret) {
    return true;
  }

  config->use_pll = true;
  ret = tas2505_find_pll_clock(config, mclk_freq, bclk_freq, lrclk_freq, leader);
  if (ret) {
    return true;
  }

  return false;
}

static void print_clock_config(const tas2505_clock_config_t *config, unsigned int mclk_freq)
{
  unsigned int codec_clkin = mclk_freq;

  if (config->use_pll) {
    unsigned int p = TAS2505_PLLPR_P_VAL(config->pllpr_reg);
    unsigned int r = TAS2505_PLLPR_R_VAL(config->pllpr_reg);
    unsigned int j = TAS2505_PLLJ_VAL(config->pllj_reg);
    unsigned int d = config->plld;

    if (d == 0U) {
      codec_clkin = (unsigned int)((uint64_t)mclk_freq * j * r / p);
    } else if (r == 1U) {
      codec_clkin = (unsigned int)(((uint64_t)mclk_freq * (uint32_t)((j * TAS2505_PLL_D_SCALE) + d)) / (uint32_t)(p * TAS2505_PLL_D_SCALE));
    } else {
      codec_clkin = 0U;
    }

    printf(" P: %u, R: %u, J: %u, D: %u, PLL_CLK: %u Hz\n", p, r, j, d, codec_clkin);
  }

  unsigned int n = TAS2505_NDAC_VAL(config->ndac_reg);
  unsigned int m = TAS2505_MDAC_VAL(config->mdac_reg);
  unsigned int dosr = config->dosr;
  unsigned int bclk_n = TAS2505_BCLK_N_VAL(config->bclk_reg);
  unsigned int iface3_reg = config->iface3_reg;

  unsigned int dac_clk = codec_clkin / n;
  unsigned int dac_mod_clk = dac_clk / m;
  unsigned int bclk;

  if (TAS2505_IFACE3_BDIV_CLKIN_VAL(iface3_reg) == TAS2505_IFACE3_BDIV_CLKIN_DAC_MOD) {
    bclk = dac_mod_clk / bclk_n;
  } else {
    bclk = dac_clk / bclk_n;
  }

  printf(" M: %u, N: %u, DOSR: %u, DAC_CLK: %u Hz, DAC_MOD_CLK: %u Hz, BCLK: %u Hz\n",
         m, n, dosr, dac_clk, dac_mod_clk, bclk);
}

void test_clock_configs(void)
{
  for (unsigned int mclk_idx = 0U; mclk_idx < MCLK_FREQ_COUNT; mclk_idx++) {
    for (unsigned int lrclk_idx = 0U; lrclk_idx < LRCLK_FREQ_COUNT; lrclk_idx++) {
      for (unsigned int bit_depth_idx = 0U; bit_depth_idx < BIT_DEPTH_COUNT; bit_depth_idx++) {
        bool success;
        tas2505_clock_config_t clock_config;
        unsigned int mclk_freq = mclk_freqs[mclk_idx];
        unsigned int lrclk_freq = lrclk_freqs[lrclk_idx];
        unsigned int bit_depth = bit_depths[bit_depth_idx];
        unsigned int bclk_freq = 2U * bit_depth * lrclk_freq;

        printf("Testing MCLK: %u Hz, LRCLK: %u Hz, Bit depth: %u\n", mclk_freq, lrclk_freq, bit_depth);
        success = tas2505_build_clock_config(&clock_config, mclk_freq, bclk_freq, lrclk_freq, true);
        if (success) {
          print_clock_config(&clock_config, mclk_freq);
        }
      }
    }
  }
}

bool i2scodec_init(unsigned int mclk_freq, unsigned int bclk_freq, unsigned int lrclk_freq, bool leader)
{
  bool inverted_bclk = false;
  tas2505_clock_config_t clock_config;
  uint8_t datalen_bits;

  if (!mclk_freq || !bclk_freq || !lrclk_freq) {
    printf("%s: Called with invalid parameters.\n", __func__);

    return false;
  }

  if (i2scodec_inited) {
    return true;
  }

  if (mclk_freq > TAS2505_MCLK_MAX) {
    printf("%s: MCLK frequency %u Hz is too high.\n", __func__, mclk_freq);

    return false;
  }

  if (bclk_freq > TAS2505_BCLK_MAX) {
    printf("%s: BCLK frequency %u Hz is too high.\n", __func__, bclk_freq);

    return false;
  }

  if (lrclk_freq > TAS2505_LRCLK_MAX) {
    printf("%s: LRCLK frequency %u Hz is too high.\n", __func__, lrclk_freq);

    return false;
  }

  if (bclk_freq % lrclk_freq) {
    printf("%s: Invalid BCLK/LRCLK ratio.\n", __func__);

    return false;
  }

  unsigned int frame_ratio = bclk_freq / lrclk_freq;

  // Strange that a mono I2S codec does not support a single-channel mode.

  // NOLINTBEGIN(cppcoreguidelines-avoid-magic-numbers,readability-magic-numbers)
  switch (frame_ratio) {
    case 32U:
      datalen_bits = TAS2505_IFACE1_DATALEN_16;
      break;

    case 48U:
      datalen_bits = TAS2505_IFACE1_DATALEN_24;
      break;

    case 40U:
      datalen_bits = TAS2505_IFACE1_DATALEN_20;
      break;

    case 64U:
      datalen_bits = TAS2505_IFACE1_DATALEN_32;
      break;

    default:
      printf("%s: Unsupported BCLK/LRCLK ratio %u.\n", __func__, frame_ratio);

      return false;
  }
  // NOLINTEND(cppcoreguidelines-avoid-magic-numbers,readability-magic-numbers)

  if (!tas2505_build_clock_config(&clock_config, mclk_freq, bclk_freq, lrclk_freq, leader)) {
    return false;
  }

  sl_hal_gpio_set_pin_mode(&tas2505_reset_gpio, SL_GPIO_MODE_PUSH_PULL, true);

  sl_hal_gpio_clear_pin(&tas2505_reset_gpio);
  sl_udelay_wait(TAS2505_RESET_TIME_US);
  sl_hal_gpio_set_pin(&tas2505_reset_gpio);
  sl_udelay_wait(TAS2505_STARTUP_TIME_US);

  current_page = TAS2505_DEFAULT_PAGE;
  mixer_left = CODEC_SOURCE_DISABLED;
  mixer_right = CODEC_SOURCE_DISABLED;
  inout_power_control = 0x00U;
  master_volume_combined_code = TAS2505_SPK_COMBINED_6dB_POS;
  secondary_volume_combined_code = TAS2505_HP_COMBINED_0dB_POS;
  line_left_code = TAS2505_AINLRHPSPK_ATTN_0dB;
  line_right_code = TAS2505_AINLRHPSPK_ATTN_0dB;
  dac_volume = 0U;
  master_muted = true;
  secondary_muted = true;
  line_left_muted = true;
  line_right_muted = true;
  line_left_power = false;
  line_right_power = false;
  dac_muted = true;

  if (!tas2505_write_paged_reg(TAS2505_REG_RESET, TAS2505_RESET_POR)) {
    goto error;
  }

  sl_udelay_wait(TAS2505_RESET_TIME_US);

#if TAS2505_DETECT_ENABLE
  uint8_t temp_reg[TAS2505_DETECT_COUNT];

  if (!tas2505_read_paged_regs(TAS2505_REG_DETECT, temp_reg, TAS2505_DETECT_COUNT)) {
    goto error;
  }

  for (unsigned int i = 0U; i < TAS2505_DETECT_COUNT; i++) {
    if (temp_reg[i] != tas2505_detect_values[i]) {
      printf("%s: Detect register 0x%02x has value 0x%02x, expected 0x%02x.\n", __func__, (TAS2505_REG_DETECT & 0xFFU) + i, temp_reg[i], tas2505_detect_values[i]);

      goto error;
    }
  }
#endif

  uint8_t ref_reg = TAS2505_REF_CTRL_LDO_BANDGAP_OFF;

  if (!tas2505_write_paged_reg(TAS2505_REG_REF_CTRL, ref_reg)) {
    goto error;
  }

  if (!tas2505_write_paged_reg(TAS2505_REG_LDO_CTRL, TAS2505_REG_LDO_CTRL_RESERVED_1 | TAS2505_REG_LDO_CTRL_VOLTAGE(TAS2505_REG_LDO_CTRL_VOLTAGE_1V8))) {
    goto error;
  }

  uint8_t clkmux = TAS2505_CLKMUX_PLL_CLKIN(TAS2505_CLKMUX_PLL_CLKIN_MCLK)
                   | TAS2505_CLKMUX_CODEC_CLKIN(TAS2505_CLKMUX_CODEC_CLKIN_MCLK);

#if TAS2505_PLL_HIGH_RANGE
  clkmux |= TAS2505_CLMKUX_PLL_HIGH_RANGE;
#endif

  if (!tas2505_write_paged_reg(TAS2505_REG_CLKMUX, clkmux)) {
    goto error;
  }

  if (clock_config.use_pll) {
    unsigned int reg_pllpr = clock_config.pllpr_reg;

    if (!tas2505_write_paged_reg(TAS2505_REG_PLLPR, (uint8_t)reg_pllpr)
        || !tas2505_write_paged_reg(TAS2505_REG_PLLJ, (uint8_t)clock_config.pllj_reg)
        || !tas2505_write_paged_reg(TAS2505_REG_PLLDMSB, (uint8_t)TAS2505_PLLDMSB(clock_config.plld >> 8U))
        || !tas2505_write_paged_reg(TAS2505_REG_PLLDLSB, (uint8_t)TAS2505_PLLDLSB(clock_config.plld))) {
      goto error;
    }

    reg_pllpr |= TAS2505_PLLPR_POWER;

    if (!tas2505_write_paged_reg(TAS2505_REG_PLLPR, (uint8_t)reg_pllpr)) {
      goto error;
    }

    sl_udelay_wait(TAS2505_PLL_STARTUP_TIME_US);

    clkmux = TAS2505_CLKMUX_PLL_CLKIN(TAS2505_CLKMUX_PLL_CLKIN_MCLK)
             | TAS2505_CLKMUX_CODEC_CLKIN(TAS2505_CLKMUX_CODEC_CLKIN_PLL);

#if TAS2505_PLL_HIGH_RANGE
    clkmux |= TAS2505_CLMKUX_PLL_HIGH_RANGE;
#endif

    if (!tas2505_write_paged_reg(TAS2505_REG_CLKMUX, clkmux)) {
      goto error;
    }
  }

  unsigned int ndac_reg = clock_config.ndac_reg;
  unsigned int mdac_reg = clock_config.mdac_reg;

  if (!tas2505_write_paged_reg(TAS2505_REG_NDAC, (uint8_t)ndac_reg)
      || !tas2505_write_paged_reg(TAS2505_REG_MDAC, (uint8_t)mdac_reg)) {
    goto error;
  }

  ndac_reg |= TAS2505_NDAC_POWER;
  mdac_reg |= TAS2505_MDAC_POWER;

  if (!tas2505_write_paged_reg(TAS2505_REG_NDAC, (uint8_t)ndac_reg)
      || !tas2505_write_paged_reg(TAS2505_REG_MDAC, (uint8_t)mdac_reg)) {
    goto error;
  }

  unsigned int iface1_reg = TAS2505_IFACE1_INTERFACE(TAS2505_IFACE1_INTERFACE_I2S) | TAS2505_IFACE1_DATALEN(datalen_bits);

  if (leader) {
    iface1_reg |= TAS2505_IFACE1_BCLK_OUTPUT | TAS2505_IFACE1_WCLK_OUTPUT;
  }

  unsigned int iface3_reg = clock_config.iface3_reg;

  if (inverted_bclk) {
    iface3_reg |= TAS2505_IFACE3_BCLK_INVERTED;
  }

  unsigned int bclk_reg = clock_config.bclk_reg;

  if (!tas2505_write_paged_reg(TAS2505_REG_DOSRMSB, (uint8_t)TAS2505_DOSRMSB(clock_config.dosr >> 8U))
      || !tas2505_write_paged_reg(TAS2505_REG_DOSRLSB, (uint8_t)TAS2505_DOSRLSB(clock_config.dosr))
      || !tas2505_write_paged_reg(TAS2505_REG_IFACE1, (uint8_t)iface1_reg)
      || !tas2505_write_paged_reg(TAS2505_REG_IFACE2, TAS2505_IFACE2_BCLK_OFFSET(0U))
      || !tas2505_write_paged_reg(TAS2505_REG_IFACE3, (uint8_t)iface3_reg)
      || !tas2505_write_paged_reg(TAS2505_REG_BCLK, (uint8_t)bclk_reg)) {
    goto error;
  }

  if (leader) {
    bclk_reg |= TAS2505_BCLK_POWER;

    if (!tas2505_write_paged_reg(TAS2505_REG_BCLK, (uint8_t)bclk_reg)) {
      goto error;
    }
  }

  uint8_t dac_mode = TAS2505_DAC_MODE_PTM(TAS2505_DAC_POWERTUNE);

#if (TAS2505_DAC_POWERTUNE == TAS2505_DAC_MODE_PTM_P3_P4) && TAS2505_DAC_ENABLE_HIGH_PERFORMANCE
  if (datalen_bits >= TAS2505_IFACE1_DATALEN_20) {
    dac_mode |= TAS2505_DAC_MODE_HIGH_PERFORMANCE;
  }
#endif

  if (!tas2505_write_paged_reg(TAS2505_REG_DAC_MODE, dac_mode)) {
    goto error;
  }

  if (!tas2505_write_paged_reg(TAS2505_REG_DACINSTRSET, TAS2505_DACINSTRSET(TAS2505_DAC_INSTRUCTION_SET))) {
    goto error;
  }

  ref_reg |= TAS2505_REF_CTRL_MASTER_REF_POWER;

  if (!tas2505_write_paged_reg(TAS2505_REG_REF_CTRL, ref_reg)) {
    goto error;
  }

  if (!tas2505_write_paged_reg(TAS2505_REG_COMMON_MODE, 0x00U)) {
    goto error;
  }

  uint8_t mixer_routing = TAS2505_MIXER_CONNECT_P_TO_HP;

#if (TAS2505_INPUT_ROUTING & ~TAS2505_INPUT_DOWNMIX_TO_SECONDARY) == TAS2505_INPUT_DISCONNECTED
  mixer_routing |= TAS2505_MIXER_ROUTING(TAS2505_MIXER_ROUTING_AINLR_NONE);
#elif (TAS2505_INPUT_ROUTING & ~TAS2505_INPUT_DOWNMIX_TO_SECONDARY) == TAS2505_INPUT_LEFT_TO_MASTER
  mixer_routing |= TAS2505_MIXER_ROUTING(TAS2505_MIXER_ROUTING_AINL_TO_P);
#elif (TAS2505_INPUT_ROUTING & ~TAS2505_INPUT_DOWNMIX_TO_SECONDARY) == TAS2505_INPUT_RIGHT_TO_MASTER
  mixer_routing |= TAS2505_MIXER_ROUTING(TAS2505_MIXER_ROUTING_AINR_TO_P);
#elif (TAS2505_INPUT_ROUTING & ~TAS2505_INPUT_DOWNMIX_TO_SECONDARY) == TAS2505_INPUT_DOWNMIX_TO_MASTER
  mixer_routing |= TAS2505_MIXER_ROUTING(TAS2505_MIXER_ROUTING_AINLRDIV2_TO_P);
#elif (TAS2505_INPUT_ROUTING & TAS2505_INPUT_DOWNMIX_TO_SECONDARY) == TAS2505_INPUT_DOWNMIX_TO_SECONDARY
  mixer_routing |= TAS2505_MIXER_CONNECT_AINL_TO_HP | TAS2505_MIXER_CONNECT_AINR_TO_HP;
#elif (TAS2505_INPUT_ROUTING & ~TAS2505_INPUT_DOWNMIX_TO_SECONDARY) == TAS2505_INPUT_DIFFERENTIAL_M_P
  mixer_routing |= TAS2505_MIXER_ROUTING(TAS2505_MIXER_ROUTING_AINLR_TO_M_P);
#elif (TAS2505_INPUT_ROUTING & ~TAS2505_INPUT_DOWNMIX_TO_SECONDARY) == TAS2505_INPUT_DIFFERENTIAL_P_M
  mixer_routing |= TAS2505_MIXER_ROUTING(TAS2505_MIXER_ROUTING_AINLR_TO_P_M);
#elif (TAS2505_INPUT_ROUTING & ~TAS2505_INPUT_DOWNMIX_TO_SECONDARY)
#error "Invalid TAS2505_INPUT_ROUTING"
#endif

#if TAS2505_INPUT_ROUTING & TAS2505_INPUT_LEFT_TO_SECONDARY
  mixer_routing |= TAS2505_MIXER_CONNECT_AINL_TO_HP;
#endif
#if TAS2505_INPUT_ROUTING & TAS2505_INPUT_RIGHT_TO_SECONDARY
  mixer_routing |= TAS2505_MIXER_CONNECT_AINR_TO_HP;
#endif

  if (!tas2505_write_paged_reg(TAS2505_REG_MIXER_ROUTING, mixer_routing)
      || !tas2505_write_paged_reg(TAS2505_REG_PGA_CTRL, TAS2505_PGA_CTRL_FADE_OFF)
      || !tas2505_load_filter_config(TAS2505_DAC_BUFFER_BASE_A, &filter_unity)
      || !tas2505_load_filter_config(TAS2505_DAC_BUFFER_BASE_B, &filter_unity)
      || !tas2505_write_paged_reg(TAS2505_REG_DAC_FILTER, TAS2505_DAC_FILTER_DOUBLE_BUFFER)) {
    goto error;
  }

  uint8_t dacsetup1 = TAS2505_DACSETUP1_FADE(TAS2505_DACSETUP1_FADE_OFF) | TAS2505_DACSETUP1_RESERVED_1;

#if TAS2505_DAC_OUTPUT == TAS2505_DAC_OUTPUT_DISCONNECTED
  dacsetup1 |= TAS2505_DACSETUP1_PATH_CTRL(TAS2505_DACSETUP1_PATH_CTRL_OFF);
#elif TAS2505_DAC_OUTPUT == TAS2505_DAC_OUTPUT_LEFT_TO_MASTER
  dacsetup1 |= TAS2505_DACSETUP1_PATH_CTRL(TAS2505_DACSETUP1_PATH_CTRL_LEFT);
#elif TAS2505_DAC_OUTPUT == TAS2505_DAC_OUTPUT_RIGHT_TO_MASTER
  dacsetup1 |= TAS2505_DACSETUP1_PATH_CTRL(TAS2505_DACSETUP1_PATH_CTRL_RIGHT);
#elif TAS2505_DAC_OUTPUT == TAS2505_DAC_OUTPUT_DOWNMIX_TO_MASTER
  dacsetup1 |= TAS2505_DACSETUP1_PATH_CTRL(TAS2505_DACSETUP1_PATH_CTRL_LRDIV2);
#else
#error "Invalid TAS2505_DAC_OUTPUT"
#endif

  if (!tas2505_write_paged_reg(TAS2505_REG_DACSETUP1, dacsetup1)) {
    goto error;
  }

  // It is assumed that the DAC is always powered on, so no need to preserve TAS2505_AINL_FORCE_MIXERS.

  dacsetup1 |= TAS2505_DACSETUP1_POWER;

  if (!tas2505_write_paged_reg(TAS2505_REG_DACSETUP1, dacsetup1)
      || !tas2505_write_paged_reg(TAS2505_REG_HP, TAS2505_AINLRHPSPK_ATTN(TAS2505_AINLRHP_ATTN_MUTE))
      || !tas2505_write_paged_reg(TAS2505_REG_SPK, TAS2505_AINLRHPSPK_ATTN(TAS2505_SPK_ATTN_MUTE))
      || !tas2505_write_paged_reg(TAS2505_REG_AINL, TAS2505_AINLRHPSPK_ATTN(TAS2505_AINLRHP_ATTN_MUTE))
      || !tas2505_write_paged_reg(TAS2505_REG_AINR, TAS2505_AINLRHPSPK_ATTN(TAS2505_AINLRHP_ATTN_MUTE))) {
    goto error;
  }

  i2scodec_inited = true;

  return true;

  error:
  sl_hal_gpio_set_pin_mode(&tas2505_reset_gpio, SL_GPIO_MODE_PUSH_PULL, true);

  sl_hal_gpio_clear_pin(&tas2505_reset_gpio);
  sl_udelay_wait(TAS2505_RESET_TIME_US);
  sl_hal_gpio_set_pin(&tas2505_reset_gpio);
  sl_udelay_wait(TAS2505_STARTUP_TIME_US);

  // Hardware reset restored page 0, so resync the cached page before issuing reset.
  current_page = TAS2505_DEFAULT_PAGE;
  (void)tas2505_write_paged_reg(TAS2505_REG_RESET, TAS2505_RESET_POR);
  sl_udelay_wait(TAS2505_RESET_TIME_US);

  // Leave the codec in reset state.
  sl_hal_gpio_clear_pin(&tas2505_reset_gpio);

  i2scodec_inited = false;

  return false;
}

bool i2scodec_deinit(void)
{
  bool ret = true;

  if (!i2scodec_inited) {
    return true;
  }

  sl_hal_gpio_set_pin_mode(&tas2505_reset_gpio, SL_GPIO_MODE_PUSH_PULL, true);

  sl_hal_gpio_clear_pin(&tas2505_reset_gpio);
  sl_udelay_wait(TAS2505_RESET_TIME_US);
  sl_hal_gpio_set_pin(&tas2505_reset_gpio);
  sl_udelay_wait(TAS2505_STARTUP_TIME_US);

  // Hardware reset restored page 0, so keep the cached page in sync.
  current_page = TAS2505_DEFAULT_PAGE;

  if (!tas2505_write_paged_reg(TAS2505_REG_RESET, TAS2505_RESET_POR)) {
    ret = false;
  }

  sl_udelay_wait(TAS2505_RESET_TIME_US);

  // Leave the codec in reset state.
  sl_hal_gpio_clear_pin(&tas2505_reset_gpio);

  i2scodec_inited = false;

  return ret;
}

bool i2scodec_get_codec_type(i2scodec_type_t *type)
{
  if (!type) {
    printf("%s: Called with invalid parameters.\n", __func__);

    return false;
  }

  *type = I2SCODEC_TYPE_TAS2505;

  return true;
}

bool i2scodec_get_capabilities(uint32_t *capabilities)
{
  if (!capabilities) {
    printf("%s: Called with invalid parameters.\n", __func__);

    return false;
  }

  *capabilities = I2SCODEC_CAP_HAS_SOURCE_LINE_IN
                  | I2SCODEC_CAP_HAS_SECONDARY_OUTPUT;

  return true;
}

static unsigned int tas2505_master_volume_code_from_request(int16_t volume_cB)
{
  unsigned int combined_code = 0U;

  while ((combined_code < (TAS2505_SPK_COMBINED_ENTRIES - 1U)) && (volume_cB > ((tas2505_spk_combined_volume_table[combined_code] + tas2505_spk_combined_volume_table[combined_code + 1U]) / 2))) {
    combined_code++;
  }

  return combined_code;
}

static bool tas2505_apply_master_volume_code(unsigned int combined_code)
{
  if (!master_muted) {
    unsigned int remainder_code = combined_code;
    const tas2505_spk_amplifier_config_t *config = &tas2505_spk_amplifier_config[0];

    while (config->next <= combined_code) {
      // Shall adjust for all the sections before the actual one.
      remainder_code -= config->entries;
      config++;
    }

    // Adjust for the actual section too.
    // After this the real remainder attenuation shall fall in the:
    //  -inf .. 0 dB for the 6 dB amplification section,
    //  -5.5 .. 0 dB for the 12, 18 and 24 dB amplification sections,
    //  -7.5 .. 0 dB for the 32 dB amplification section.
    remainder_code -= config->entries;

    remainder_code = TAS2505_AINLRHPSPK_ATTN_INDEX_TO_CODE(remainder_code);

    // Configure the real reaminder attenuation and the amplifier gain.
    if (!tas2505_write_paged_reg(TAS2505_REG_SPK, (uint8_t)TAS2505_AINLRHPSPK_ATTN(remainder_code))
        || !tas2505_write_paged_reg(TAS2505_REG_SPK_AMPLIFIER, (uint8_t)TAS2505_SPK_AMPLIFIER_GAIN(config->gain_code))) {
      return false;
    }
  }

  master_volume_combined_code = (uint8_t)combined_code;

  return true;
}

bool i2scodec_quantize_master_volume(int16_t *left_cB, int16_t *right_cB)
{
  if (!left_cB || !right_cB) {
    printf("%s: Called with invalid parameters.\n", __func__);

    return false;
  }

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  unsigned int combined_code = tas2505_master_volume_code_from_request(*left_cB);
  int16_t quantized_volume = tas2505_spk_combined_volume_table[combined_code];

  *left_cB = quantized_volume;
  *right_cB = quantized_volume;

  return true;
}

bool i2scodec_step_master_volume(int16_t amount_cB, int16_t *left_cB, int16_t *right_cB)
{
  if (!left_cB || !right_cB) {
    printf("%s: Called with invalid parameters.\n", __func__);

    return false;
  }

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  unsigned int combined_code = tas2505_master_volume_code_from_request(*left_cB);
  int32_t required_delta = (amount_cB >= 0) ? (int32_t)amount_cB : -(int32_t)amount_cB;
  int16_t start_volume = tas2505_spk_combined_volume_table[combined_code];

  if (amount_cB > 0) {
    while (combined_code < (TAS2505_SPK_COMBINED_ENTRIES - 1U)) {
      combined_code++;

      if (((int32_t)tas2505_spk_combined_volume_table[combined_code] - (int32_t)start_volume) >= required_delta) {
        break;
      }
    }
  } else if (amount_cB < 0) {
    while (combined_code > 0U) {
      combined_code--;

      if (((int32_t)start_volume - (int32_t)tas2505_spk_combined_volume_table[combined_code]) >= required_delta) {
        break;
      }
    }
  }

  *left_cB = tas2505_spk_combined_volume_table[combined_code];
  *right_cB = tas2505_spk_combined_volume_table[combined_code];

  return true;
}

bool i2scodec_apply_master_volume(int16_t left_cB, int16_t right_cB)
{
  (void)right_cB;

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  return tas2505_apply_master_volume_code(tas2505_master_volume_code_from_request(left_cB));
}

bool i2scodec_set_master_volume(int16_t left_cB, int16_t right_cB)
{
  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  if (!i2scodec_quantize_master_volume(&left_cB, &right_cB)) {
    return false;
  }

  return i2scodec_apply_master_volume(left_cB, right_cB);
}

bool i2scodec_get_master_volume(int16_t *left_cB, int16_t *right_cB)
{
  if (!left_cB || !right_cB) {
    printf("%s: Called with invalid parameters.\n", __func__);

    return false;
  }

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  *left_cB = tas2505_spk_combined_volume_table[master_volume_combined_code];
  *right_cB = tas2505_spk_combined_volume_table[master_volume_combined_code];

  return true;
}

bool i2scodec_get_master_volume_range(int16_t *min_cB, int16_t *max_cB)
{
  if (!min_cB || !max_cB) {
    printf("%s: Called with invalid parameters.\n", __func__);

    return false;
  }

  *min_cB = tas2505_spk_combined_volume_table[0];
  *max_cB = tas2505_spk_combined_volume_table[TAS2505_SPK_COMBINED_ENTRIES - 1U];

  return true;
}

bool i2scodec_set_master_mute(bool mute_left, bool mute_right)
{
  (void)mute_right;

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  if (!mute_left && master_muted) {
    unsigned int remainder_code = master_volume_combined_code;
    const tas2505_spk_amplifier_config_t *config = &tas2505_spk_amplifier_config[0];

    while (config->next <= master_volume_combined_code) {
      // Shall adjust for all the sections before the actual one.
      remainder_code -= config->entries;
      config++;
    }

    remainder_code -= config->entries;

    remainder_code = TAS2505_AINLRHPSPK_ATTN_INDEX_TO_CODE(remainder_code);

    // Configure the real reaminder attenuation and the amplifier gain.
    if (!tas2505_write_paged_reg(TAS2505_REG_SPK_POWER, TAS2505_SPK_POWER)
        || !tas2505_write_paged_reg(TAS2505_REG_SPK, (uint8_t)TAS2505_AINLRHPSPK_ATTN(remainder_code))
        || !tas2505_write_paged_reg(TAS2505_REG_SPK_AMPLIFIER, (uint8_t)TAS2505_SPK_AMPLIFIER_GAIN(config->gain_code))) {
      return false;
    }
  } else if (mute_left && !master_muted) {
    if (!tas2505_write_paged_reg(TAS2505_REG_SPK, TAS2505_AINLRHPSPK_ATTN(TAS2505_SPK_ATTN_MUTE))
        || !tas2505_write_paged_reg(TAS2505_REG_SPK_AMPLIFIER, TAS2505_SPK_AMPLIFIER_GAIN(TAS2505_SPK_AMPLIFIER_GAIN_MUTE))
        || !tas2505_write_paged_reg(TAS2505_REG_SPK_POWER, 0x00U)) {
      return false;
    }
  }

  master_muted = mute_left;

  return true;
}

bool i2scodec_get_master_mute(bool *mute_left, bool *mute_right)
{
  if (!mute_left || !mute_right) {
    printf("%s: Called with invalid parameters.\n", __func__);

    return false;
  }

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  *mute_left = master_muted;
  *mute_right = master_muted;

  return true;
}

bool i2scodec_set_secondary_volume(int16_t left_cB, int16_t right_cB)
{
  (void)right_cB;
  unsigned int combined_code = 0;

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  while ((combined_code < (TAS2505_HP_COMBINED_ENTRIES - 1U)) && (left_cB > ((tas2505_hp_combined_volume_table[combined_code] + tas2505_hp_combined_volume_table[combined_code + 1U]) / 2))) {
    combined_code++;
  }

  if (!secondary_muted) {
    unsigned int remainder_code = combined_code;
    uint8_t hp_amplifier_code = 0U;

    if (remainder_code > TAS2505_AINLRHPSPK_ATTN_LOWEST_CODE) {
      // Map 117 to 2, 118 to 3, etc.
      remainder_code = remainder_code - (TAS2505_AINLRHPSPK_ATTN_LOWEST_CODE - 1U);

      hp_amplifier_code = (uint8_t)(remainder_code / 2U);
      remainder_code = (~remainder_code) & 1U;
    } else {
      remainder_code = TAS2505_AINLRHPSPK_ATTN_INDEX_TO_CODE(remainder_code);
    }

    hp_amplifier_code += TAS2505_HP_GAIN_OFFSET_dB;
    if (hp_amplifier_code > TAS2505_HP_DRIVER_GAIN_MAX_dB) {
      hp_amplifier_code = TAS2505_HP_DRIVER_GAIN_MAX_dB;
    }

    if (!tas2505_write_paged_reg(TAS2505_REG_HP, (uint8_t)TAS2505_AINLRHPSPK_ATTN(remainder_code))
        || !tas2505_write_paged_reg(TAS2505_REG_HP_DRIVER, (uint8_t)TAS2505_HP_DRIVER_GAIN(hp_amplifier_code))) {
      return false;
    }
  }

  secondary_volume_combined_code = (uint8_t)combined_code;

  return true;
}

bool i2scodec_get_secondary_volume(int16_t *left_cB, int16_t *right_cB)
{
  if (!left_cB || !right_cB) {
    printf("%s: Called with invalid parameters.\n", __func__);

    return false;
  }

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  *left_cB = tas2505_hp_combined_volume_table[secondary_volume_combined_code];
  *right_cB = tas2505_hp_combined_volume_table[secondary_volume_combined_code];

  return true;
}

bool i2scodec_set_secondary_mute(bool mute_left, bool mute_right)
{
  (void)mute_right;

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  if (!mute_left && secondary_muted) {
    unsigned int remainder_code = secondary_volume_combined_code;
    uint8_t hp_amplifier_code = 0U;

    if (remainder_code > TAS2505_AINLRHPSPK_ATTN_LOWEST_CODE) {
      // Map 117 to 2, 118 to 3, etc.
      remainder_code = remainder_code - (TAS2505_AINLRHPSPK_ATTN_LOWEST_CODE - 1U);

      hp_amplifier_code = (uint8_t)(remainder_code / 2U);
      remainder_code = (~remainder_code) & 1U;
    } else {
      remainder_code = TAS2505_AINLRHPSPK_ATTN_INDEX_TO_CODE(remainder_code);
    }

    hp_amplifier_code += TAS2505_HP_GAIN_OFFSET_dB;
    if (hp_amplifier_code > TAS2505_HP_DRIVER_GAIN_MAX_dB) {
      hp_amplifier_code = TAS2505_HP_DRIVER_GAIN_MAX_dB;
    }

    if (!tas2505_write_paged_reg(TAS2505_REG_POWER_CTRL, inout_power_control | TAS2505_POWER_CTRL_HPL_POWER)) {
      return false;
    }

    inout_power_control |= TAS2505_POWER_CTRL_HPL_POWER;

    if (!tas2505_write_paged_reg(TAS2505_REG_HP, (uint8_t)TAS2505_AINLRHPSPK_ATTN(remainder_code))
        || !tas2505_write_paged_reg(TAS2505_REG_HP_DRIVER, (uint8_t)TAS2505_HP_DRIVER_GAIN(hp_amplifier_code))) {
      return false;
    }
  } else if (mute_left && !secondary_muted) {
    if (!tas2505_write_paged_reg(TAS2505_REG_HP, TAS2505_AINLRHPSPK_ATTN(TAS2505_AINLRHP_ATTN_MUTE))
        || !tas2505_write_paged_reg(TAS2505_REG_HP_DRIVER, TAS2505_HP_DRIVER_MUTE)
        || !tas2505_write_paged_reg(TAS2505_REG_POWER_CTRL, (uint8_t)(inout_power_control & ~TAS2505_POWER_CTRL_HPL_POWER))) {
      return false;
    }

    inout_power_control = (uint8_t)(inout_power_control & ~TAS2505_POWER_CTRL_HPL_POWER);
  }

  secondary_muted = mute_left;

  return true;
}

bool i2scodec_get_secondary_mute(bool *mute_left, bool *mute_right)
{
  if (!mute_left || !mute_right) {
    printf("%s: Called with invalid parameters.\n", __func__);

    return false;
  }

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  *mute_left = secondary_muted;
  *mute_right = secondary_muted;

  return true;
}

bool i2scodec_set_line_volume(int16_t left_cB, int16_t right_cB)
{
  unsigned int left_code = 0;
  unsigned int right_code = 0;

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  while ((left_code < TAS2505_AINLRHPSPK_ATTN_LOWEST_CODE) && (left_cB > ((tas2505_ainlr_volume_table[left_code] + tas2505_ainlr_volume_table[left_code + 1U]) / 2))) {
    left_code++;
  }

  while ((right_code < TAS2505_AINLRHPSPK_ATTN_LOWEST_CODE) && (right_cB > ((tas2505_ainlr_volume_table[right_code] + tas2505_ainlr_volume_table[right_code + 1U]) / 2))) {
    right_code++;
  }

  left_code = TAS2505_AINLRHPSPK_ATTN_INDEX_TO_CODE(left_code);
  right_code = TAS2505_AINLRHPSPK_ATTN_INDEX_TO_CODE(right_code);

  // It is assumed that the DAC is always powered on, so no need to preserve TAS2505_AINL_FORCE_MIXERS.
  if (!line_left_muted && !tas2505_write_paged_reg(TAS2505_REG_AINL, (uint8_t)TAS2505_AINLRHPSPK_ATTN(left_code))) {
    return false;
  }

  line_left_code = (uint8_t)left_code;

  if (!line_right_muted && !tas2505_write_paged_reg(TAS2505_REG_AINR, (uint8_t)TAS2505_AINLRHPSPK_ATTN(right_code))) {
    return false;
  }

  line_right_code = (uint8_t)right_code;

  return true;
}

bool i2scodec_get_line_volume(int16_t *left_cB, int16_t *right_cB)
{
  if (!left_cB || !right_cB) {
    printf("%s: Called with invalid parameters.\n", __func__);

    return false;
  }

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  *left_cB = tas2505_ainlr_volume_table[TAS2505_AINLRHPSPK_ATTN_CODE_TO_INDEX(line_left_code)];
  *right_cB = tas2505_ainlr_volume_table[TAS2505_AINLRHPSPK_ATTN_CODE_TO_INDEX(line_right_code)];

  return true;
}

bool i2scodec_set_line_mute(bool mute_left, bool mute_right)
{
  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  if (line_left_power) {
    if (!mute_left && line_left_muted) {
      if (!tas2505_write_paged_reg(TAS2505_REG_AINL, (uint8_t)TAS2505_AINLRHPSPK_ATTN(line_left_code))) {
        return false;
      }
    } else if (mute_left && !line_left_muted) {
      if (!tas2505_write_paged_reg(TAS2505_REG_AINL, TAS2505_AINLRHPSPK_ATTN(TAS2505_AINLRHP_ATTN_MUTE))) {
        return false;
      }
    }

    line_left_muted = mute_left;
  }

  if (line_right_power) {
    if (!mute_right && line_right_muted) {
      if (!tas2505_write_paged_reg(TAS2505_REG_AINR, (uint8_t)TAS2505_AINLRHPSPK_ATTN(line_right_code))) {
        return false;
      }
    } else if (mute_right && !line_right_muted) {
      if (!tas2505_write_paged_reg(TAS2505_REG_AINR, TAS2505_AINLRHPSPK_ATTN(TAS2505_AINLRHP_ATTN_MUTE))) {
        return false;
      }
    }

    line_right_muted = mute_right;
  }

  return true;
}

bool i2scodec_get_line_mute(bool *mute_left, bool *mute_right)
{
  if (!mute_left || !mute_right) {
    printf("%s: Called with invalid parameters.\n", __func__);

    return false;
  }

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  *mute_left = line_left_muted;
  *mute_right = line_right_muted;

  return true;
}

bool i2scodec_set_left_line_power(bool on)
{
  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  if (on && !line_left_power) {
    if (!tas2505_write_paged_reg(TAS2505_REG_POWER_CTRL, inout_power_control | TAS2505_POWER_CTRL_AINL_POWER)) {
      return false;
    }

    inout_power_control |= TAS2505_POWER_CTRL_AINL_POWER;
  } else if (!on && line_left_power) {
    // Mute the line before turning it off.
    if (!tas2505_write_paged_reg(TAS2505_REG_AINL, TAS2505_AINLRHPSPK_ATTN(TAS2505_AINLRHP_ATTN_MUTE))) {
      return false;
    }

    line_left_muted = true;

    if (!tas2505_write_paged_reg(TAS2505_REG_POWER_CTRL, (uint8_t)(inout_power_control & ~TAS2505_POWER_CTRL_AINL_POWER))) {
      return false;
    }

    inout_power_control = (uint8_t)(inout_power_control & ~TAS2505_POWER_CTRL_AINL_POWER);
  }

  line_left_power = on;

  return true;
}

bool i2scodec_set_right_line_power(bool on)
{
  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  if (on && !line_right_power) {
    if (!tas2505_write_paged_reg(TAS2505_REG_POWER_CTRL, inout_power_control | TAS2505_POWER_CTRL_AINR_POWER)) {
      return false;
    }

    inout_power_control |= TAS2505_POWER_CTRL_AINR_POWER;
  } else if (!on && line_right_power) {
    // Mute the line before turning it off.
    if (!tas2505_write_paged_reg(TAS2505_REG_AINR, TAS2505_AINLRHPSPK_ATTN(TAS2505_AINLRHP_ATTN_MUTE))) {
      return false;
    }

    line_right_muted = true;

    if (!tas2505_write_paged_reg(TAS2505_REG_POWER_CTRL, (uint8_t)(inout_power_control & ~TAS2505_POWER_CTRL_AINR_POWER))) {
      return false;
    }

    inout_power_control = (uint8_t)(inout_power_control & ~TAS2505_POWER_CTRL_AINR_POWER);
  }

  line_right_power = on;

  return true;
}

bool i2scodec_set_line_power(bool left_on, bool right_on)
{
  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  return i2scodec_set_left_line_power(left_on) && i2scodec_set_right_line_power(right_on);
}

bool i2scodec_get_left_line_power(bool *on)
{
  if (!on) {
    printf("%s: Called with invalid parameters.\n", __func__);

    return false;
  }

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  *on = line_left_power;

  return true;
}

bool i2scodec_get_right_line_power(bool *on)
{
  if (!on) {
    printf("%s: Called with invalid parameters.\n", __func__);

    return false;
  }

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  *on = line_right_power;

  return true;
}

bool i2scodec_get_line_power(bool *left_on, bool *right_on)
{
  if (!left_on || !right_on) {
    printf("%s: Called with invalid parameters.\n", __func__);

    return false;
  }

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  *left_on = line_left_power;
  *right_on = line_right_power;

  return true;
}

// Arithmetic right shift is implementation-defined, but verified to work correctly.
#define ROUND5_DIV5_FAST(x) (((205 * (x)) + 551) >> 10)

#define ROUND5_DIV5_FAST_PORTABLE(x) ((((205 * (x)) + 130599) >> 10) - 127)

bool i2scodec_set_dac_volume(int16_t volume_cB)
{
  int8_t volume;

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  if (volume_cB < TAS2505_DACVOL_DIGITAL_GAIN_LOW_cB) {
    volume_cB = TAS2505_DACVOL_DIGITAL_GAIN_LOW_cB;
  }

  if (volume_cB > TAS2505_DACVOL_DIGITAL_GAIN_HIGH_cB) {
    volume_cB = TAS2505_DACVOL_DIGITAL_GAIN_HIGH_cB;
  }

// cppcheck-suppress shiftNegativeLHS
// NOLINTNEXTLINE(hicpp-signed-bitwise)
  volume = (int8_t)ROUND5_DIV5_FAST(volume_cB);

  if (!tas2505_write_paged_reg(TAS2505_REG_DACVOL, (uint8_t)TAS2505_DACVOL_DIGITAL_GAIN((uint8_t)volume))) {
    return false;
  }

  dac_volume = volume;

  return true;
}

bool i2scodec_get_dac_volume(int16_t *volume_cB)
{
  if (!volume_cB) {
    printf("%s: Called with invalid parameters.\n", __func__);

    return false;
  }

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  *volume_cB = (int16_t)(dac_volume * TAS2505_DACVOL_DIGITAL_GAIN_STEP_cB);

  return true;
}

bool i2scodec_set_dac_mute(bool mute)
{
  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  if (!mute && dac_muted) {
    if (!tas2505_write_paged_reg(TAS2505_REG_DACSETUP2, TAS2505_DACSETUP2_RESERVED_1)) {
      return false;
    }
  } else if (mute && !dac_muted) {
    if (!tas2505_write_paged_reg(TAS2505_REG_DACSETUP2, TAS2505_DACSETUP2_RESERVED_1 | TAS2505_DACSETUP2_MUTE)) {
      return false;
    }
  }

  dac_muted = mute;

  return true;
}

bool i2scodec_get_dac_mute(bool *mute)
{
  if (!mute) {
    printf("%s: Called with invalid parameters.\n", __func__);

    return false;
  }

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  *mute = dac_muted;

  return true;
}

bool i2scodec_set_mixer_source(i2scodec_mixer_source_t left_source, i2scodec_mixer_source_t right_source)
{
  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  if ((left_source != CODEC_SOURCE_DISABLED && left_source != CODEC_SOURCE_DIGITAL_MIC)
      || (right_source != CODEC_SOURCE_DISABLED && right_source != CODEC_SOURCE_DIGITAL_MIC)) {
    return false;
  }

  mixer_left = left_source;
  mixer_right = right_source;

  return true;
}

bool i2scodec_get_mixer_source(i2scodec_mixer_source_t *left_source, i2scodec_mixer_source_t *right_source)
{
  if (!left_source || !right_source) {
    printf("%s: Called with invalid parameters.\n", __func__);

    return false;
  }

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  *left_source = mixer_left;
  *right_source = mixer_right;

  return true;
}

bool i2scodec_set_adc_volume(int16_t left_cB, int16_t right_cB)
{
  (void)left_cB;
  (void)right_cB;

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  return true;
}

bool i2scodec_set_left_adc_volume(int16_t left_cB)
{
  (void)left_cB;

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  return true;
}

bool i2scodec_set_right_adc_volume(int16_t right_cB)
{
  (void)right_cB;

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  return true;
}

bool i2scodec_get_adc_volume(int16_t *left_cB, int16_t *right_cB)
{
  if (!left_cB || !right_cB) {
    printf("%s: Called with invalid parameters.\n", __func__);

    return false;
  }

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  *left_cB = 0;
  *right_cB = 0;

  return true;
}

bool i2scodec_get_left_adc_volume(int16_t *left_cB)
{
  if (!left_cB) {
    printf("%s: Called with invalid parameters.\n", __func__);

    return false;
  }

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  *left_cB = 0;

  return true;
}

bool i2scodec_get_right_adc_volume(int16_t *right_cB)
{
  if (!right_cB) {
    printf("%s: Called with invalid parameters.\n", __func__);

    return false;
  }

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  *right_cB = 0;

  return true;
}

bool i2scodec_set_adc_power(bool left_on, bool right_on)
{
  (void)left_on;
  (void)right_on;

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  return true;
}

bool i2scodec_get_adc_power(bool *left_on, bool *right_on)
{
  if (!left_on || !right_on) {
    printf("%s: Called with invalid parameters.\n", __func__);

    return false;
  }

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  *left_on = false;
  *right_on = false;

  return true;
}

bool i2scodec_set_left_mic_volume(int16_t left_cB)
{
  (void)left_cB;

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  return true;
}

bool i2scodec_set_right_mic_volume(int16_t right_cB)
{
  (void)right_cB;

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  return true;
}

bool i2scodec_get_left_mic_volume(int16_t *left_cB)
{
  if (!left_cB) {
    printf("%s: Called with invalid parameters.\n", __func__);

    return false;
  }

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  *left_cB = 0;

  return true;
}

bool i2scodec_get_right_mic_volume(int16_t *right_cB)
{
  if (!right_cB) {
    printf("%s: Called with invalid parameters.\n", __func__);

    return false;
  }

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  *right_cB = 0;

  return true;
}

bool i2scodec_get_left_mic_power(bool *enabled)
{
  if (!enabled) {
    printf("%s: Called with invalid parameters.\n", __func__);

    return false;
  }

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  *enabled = false;

  return true;
}

bool i2scodec_get_right_mic_power(bool *enabled)
{
  if (!enabled) {
    printf("%s: Called with invalid parameters.\n", __func__);

    return false;
  }

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  *enabled = false;

  return true;
}

bool i2scodec_set_left_mic_power(bool enabled)
{
  (void)enabled;

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  return true;
}

bool i2scodec_set_right_mic_power(bool enabled)
{
  (void)enabled;

  if (!i2scodec_inited) {
    printf("%s: The codec has not been initialized yet.\n", __func__);

    return false;
  }

  return true;
}

#endif // BOARD_HAVE_TAS2505
