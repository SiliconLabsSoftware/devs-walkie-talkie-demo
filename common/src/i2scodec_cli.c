/***************************************************************************//**
 * @file i2scodec_cli.c
 * @brief Command-line interface for controlling the I2S codec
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

#include "i2scodec_cli.h"
#include "board_config.h"

#if defined(SL_CATALOG_CLI_PRESENT) && BOARD_MODE_CLI

#if BOARD_HAVE_TAS2505 || BOARD_HAVE_MAX9867

#include "common_tools.h"
#include "i2scodec.h"
#include "volume_control.h"

#include <sl_cli_handles.h>
#include <sl_cli_config.h>

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <inttypes.h>

static bool i2scodec_cli_inited = false;

static void cmd_codec_info(sl_cli_command_arg_t *arguments)
{
  (void)arguments;

  i2scodec_type_t type;
  uint32_t capabilities;

  if (!i2scodec_get_codec_type(&type)) {
    printf("Failed to query codec type.\n");

    return;
  }

  if (!i2scodec_get_capabilities(&capabilities)) {
    printf("Failed to query codec capabilities.\n");

    return;
  }

  printf("Codec type: %u, capabilities: 0x%" PRIx32 "\n", (unsigned int)type, capabilities);
}

static bool cmd_on_off_parse(const char *arg, bool *on)
{
  if (!arg || !on) {
    return false;
  }

  if (strcasecmp(arg, "on") == 0) {
    *on = true;

    return true;
  }

  if (strcasecmp(arg, "off") == 0) {
    *on = false;

    return true;
  }

  return false;
}

static void cmd_master_vol_get(sl_cli_command_arg_t *arguments)
{
  int16_t left_cB;
  int16_t right_cB;
  bool mute_left;
  bool mute_right;

  (void)arguments;

  if (!volume_control_get_volume(&left_cB, &right_cB)) {
    printf("Failed to query master volume.\n");

    return;
  }

  if (!i2scodec_get_master_mute(&mute_left, &mute_right)) {
    printf("Failed to query mute state.\n");

    return;
  }

  if (mute_left || mute_right) {
    printf("Master channels: muted\n");

    return;
  }

  if (left_cB == right_cB) {
    printf("Master volume: %d cB\n", left_cB);
  } else {
    printf("Master volumes: Left=%d cB, Right=%d cB\n", left_cB, right_cB);
  }
}

static void cmd_master_vol_set_help(void)
{
  printf("Syntax: master vol set <left/same cB> [<right cB>]\n");
  printf("Where cB parameters are master volume values in 0.1 dB units.\n");
  printf("\n");
}

static void cmd_master_vol_set(sl_cli_command_arg_t *arguments)
{
  int count;
  long left_volume_cB;
  long right_volume_cB;
  const char *arg;
  char *endp;

  count = sl_cli_get_argument_count(arguments);
  if (count < 1 || count > 2) {
    printf("Invalid number of arguments.\n");
    cmd_master_vol_set_help();

    return;
  }

  arg = sl_cli_get_argument_string(arguments, 0);
  left_volume_cB = strtol(arg, &endp, 0);

  if (*endp || left_volume_cB < INT16_MIN || left_volume_cB > INT16_MAX) {
    printf("Invalid volume value, expected a signed 16-bit integer in cB.\n");
    cmd_master_vol_set_help();

    return;
  }

  if (count == 2) {
    arg = sl_cli_get_argument_string(arguments, 1);
    right_volume_cB = strtol(arg, &endp, 0);

    if (*endp || right_volume_cB < INT16_MIN || right_volume_cB > INT16_MAX) {
      printf("Invalid volume value, expected a signed 16-bit integer in cB.\n");
      cmd_master_vol_set_help();

      return;
    }
  } else {
    right_volume_cB = left_volume_cB;
  }

  if (!volume_control_set_volume((int16_t)left_volume_cB, (int16_t)right_volume_cB)) {
    printf("Failed to set master volume.\n");

    return;
  }

  if (left_volume_cB == right_volume_cB) {
    printf("Master volume set to %ld cB\n", left_volume_cB);
  } else {
    printf("Master volumes set to Left=%ld cB, Right=%ld cB\n",
           left_volume_cB,
           right_volume_cB);
  }
}

static void cmd_master_mute_help(void)
{
  printf("Syntax: master mute <left/same state> [<right state>]\n");
  printf("Where state is on or off.\n");
  printf("\n");
}

static void cmd_master_mute(sl_cli_command_arg_t *arguments)
{
  int count;
  bool mute_left;
  bool mute_right;
  const char *arg;

  count = sl_cli_get_argument_count(arguments);
  if (count < 1 || count > 2) {
    printf("Invalid number of arguments.\n");
    cmd_master_mute_help();

    return;
  }

  arg = sl_cli_get_argument_string(arguments, 0);
  if (!cmd_on_off_parse(arg, &mute_left)) {
    printf("Invalid state value, expected on or off.\n");
    cmd_master_mute_help();

    return;
  }

  if (count == 2) {
    arg = sl_cli_get_argument_string(arguments, 1);
    if (!cmd_on_off_parse(arg, &mute_right)) {
      printf("Invalid state value, expected on or off.\n");
      cmd_master_mute_help();

      return;
    }
  } else {
    mute_right = mute_left;
  }

  if (!i2scodec_set_master_mute(mute_left, mute_right)) {
    printf("Failed to set master mute state.\n");

    return;
  }

  if (mute_left == mute_right) {
    printf("Master mute state set to %s\n", mute_left ? "on" : "off");
  } else {
    printf("Master mute states set to Left=%s, Right=%s\n",
           mute_left ? "on" : "off",
           mute_right ? "on" : "off");
  }
}

static void cmd_line_vol_get(sl_cli_command_arg_t *arguments)
{
  int16_t left_cB;
  int16_t right_cB;
  bool mute_left;
  bool mute_right;

  (void)arguments;

  if (!i2scodec_get_line_volume(&left_cB, &right_cB)) {
    printf("Failed to query line input volume.\n");

    return;
  }

  if (!i2scodec_get_line_mute(&mute_left, &mute_right)) {
    printf("Failed to query line input mute state.\n");

    return;
  }

  if (mute_left || mute_right) {
    printf("Line channels: muted\n");

    return;
  }

  if (left_cB == right_cB) {
    printf("Line input volume: %d cB\n", left_cB);
  } else {
    printf("Line input volumes: Left=%d cB, Right=%d cB\n", left_cB, right_cB);
  }
}

static void cmd_line_vol_set_help(void)
{
  printf("Syntax: line vol set <left/same cB> [<right cB>]\n");
  printf("Where cB parameters are line input gain values in 0.1 dB units.\n");
  printf("\n");
}

static void cmd_line_vol_set(sl_cli_command_arg_t *arguments)
{
  int count;
  long left_volume_cB;
  long right_volume_cB;
  const char *arg;
  char *endp;

  count = sl_cli_get_argument_count(arguments);
  if (count < 1 || count > 2) {
    printf("Invalid number of arguments.\n");
    cmd_line_vol_set_help();

    return;
  }

  arg = sl_cli_get_argument_string(arguments, 0);
  left_volume_cB = strtol(arg, &endp, 0);

  if (*endp || left_volume_cB < INT16_MIN || left_volume_cB > INT16_MAX) {
    printf("Invalid volume value, expected a signed 16-bit integer in cB.\n");
    cmd_line_vol_set_help();

    return;
  }

  if (count == 2) {
    arg = sl_cli_get_argument_string(arguments, 1);
    right_volume_cB = strtol(arg, &endp, 0);

    if (*endp || right_volume_cB < INT16_MIN || right_volume_cB > INT16_MAX) {
      printf("Invalid volume value, expected a signed 16-bit integer in cB.\n");
      cmd_line_vol_set_help();

      return;
    }
  } else {
    right_volume_cB = left_volume_cB;
  }

  if (!i2scodec_set_line_volume((int16_t)left_volume_cB, (int16_t)right_volume_cB)) {
    printf("Failed to set line input volume.\n");

    return;
  }

  if (left_volume_cB == right_volume_cB) {
    printf("Line input volume set to %ld cB\n", left_volume_cB);
  } else {
    printf("Line input volumes set to Left=%ld cB, Right=%ld cB\n",
           left_volume_cB,
           right_volume_cB);
  }
}

static void cmd_line_mute_help(void)
{
  printf("Syntax: line mute <left/same state> [<right state>]\n");
  printf("Where state is on or off.\n");
  printf("\n");
}

static void cmd_line_mute(sl_cli_command_arg_t *arguments)
{
  int count;
  bool mute_left;
  bool mute_right;
  const char *arg;

  count = sl_cli_get_argument_count(arguments);
  if (count < 1 || count > 2) {
    printf("Invalid number of arguments.\n");
    cmd_line_mute_help();

    return;
  }

  arg = sl_cli_get_argument_string(arguments, 0);
  if (!cmd_on_off_parse(arg, &mute_left)) {
    printf("Invalid state value, expected on or off.\n");
    cmd_line_mute_help();

    return;
  }

  if (count == 2) {
    arg = sl_cli_get_argument_string(arguments, 1);
    if (!cmd_on_off_parse(arg, &mute_right)) {
      printf("Invalid state value, expected on or off.\n");
      cmd_line_mute_help();

      return;
    }
  } else {
    mute_right = mute_left;
  }

  if (!i2scodec_set_line_mute(mute_left, mute_right)) {
    printf("Failed to set line input mute state.\n");

    return;
  }

  if (mute_left == mute_right) {
    printf("Line input mute state set to %s\n", mute_left ? "on" : "off");
  } else {
    printf("Line input mute states set to Left=%s, Right=%s\n",
           mute_left ? "on" : "off",
           mute_right ? "on" : "off");
  }
}

static void cmd_line_power_help(void)
{
  printf("Syntax: line power <left/same state> [<right state>]\n");
  printf("Where state is on or off.\n");
  printf("\n");
}

static void cmd_line_power(sl_cli_command_arg_t *arguments)
{
  int count;
  bool left_on;
  bool right_on;
  const char *arg;

  count = sl_cli_get_argument_count(arguments);
  if (count < 1 || count > 2) {
    printf("Invalid number of arguments.\n");
    cmd_line_power_help();

    return;
  }

  arg = sl_cli_get_argument_string(arguments, 0);
  if (!cmd_on_off_parse(arg, &left_on)) {
    printf("Invalid state value, expected on or off.\n");
    cmd_line_power_help();

    return;
  }

  if (count == 2) {
    arg = sl_cli_get_argument_string(arguments, 1);
    if (!cmd_on_off_parse(arg, &right_on)) {
      printf("Invalid state value, expected on or off.\n");
      cmd_line_power_help();

      return;
    }
  } else {
    right_on = left_on;
  }

  if (!i2scodec_set_line_power(left_on, right_on)) {
    printf("Failed to set line input power state.\n");

    return;
  }

  if (left_on == right_on) {
    printf("Line input power state set to %s\n", left_on ? "on" : "off");
  } else {
    printf("Line input power states set to Left=%s, Right=%s\n",
           left_on ? "on" : "off",
           right_on ? "on" : "off");
  }
}

static void cmd_dac_vol_get(sl_cli_command_arg_t *arguments)
{
  int16_t volume_cB;

  (void)arguments;

  if (!i2scodec_get_dac_volume(&volume_cB)) {
    printf("Failed to query DAC volume.\n");

    return;
  }

  printf("DAC volume: %d cB\n", volume_cB);
}

static void cmd_dac_vol_set_help(void)
{
  printf("Syntax: dac vol set <cB>\n");
  printf("Where the cB parameter is the DAC volume in 0.1 dB units.\n");
  printf("\n");
}

static void cmd_dac_vol_set(sl_cli_command_arg_t *arguments)
{
  int count;
  long volume_cB;
  const char *arg;
  char *endp;

  count = sl_cli_get_argument_count(arguments);
  if (count != 1) {
    printf("Invalid number of arguments.\n");
    cmd_dac_vol_set_help();

    return;
  }

  arg = sl_cli_get_argument_string(arguments, 0);
  volume_cB = strtol(arg, &endp, 0);

  if (*endp || volume_cB < INT16_MIN || volume_cB > INT16_MAX) {
    printf("Invalid volume value, expected a signed 16-bit integer in cB.\n");
    cmd_dac_vol_set_help();

    return;
  }

  if (!i2scodec_set_dac_volume((int16_t)volume_cB)) {
    printf("Failed to set DAC volume.\n");

    return;
  }

  printf("DAC volume set to %ld cB\n", volume_cB);
}

static void cmd_dac_vol_mute(sl_cli_command_arg_t *arguments)
{
  (void)arguments;

  if (!i2scodec_set_dac_mute(true)) {
    printf("Failed to mute DAC.\n");

    return;
  }

  printf("DAC muted.\n");
}

static void cmd_dac_vol_unmute(sl_cli_command_arg_t *arguments)
{
  (void)arguments;

  if (!i2scodec_set_dac_mute(false)) {
    printf("Failed to unmute DAC.\n");

    return;
  }

  printf("DAC unmuted.\n");
}

static void cmd_dac_vol_muted(sl_cli_command_arg_t *arguments)
{
  bool mute;

  (void)arguments;

  if (!i2scodec_get_dac_mute(&mute)) {
    printf("Failed to query DAC mute state.\n");

    return;
  }

  printf("Muted: %s\n", mute ? "true" : "false");
}

static void cmd_avol_get(sl_cli_command_arg_t *arguments)
{
  int16_t left_cB;
  int16_t right_cB;

  (void)arguments;

  if (!i2scodec_get_adc_volume(&left_cB, &right_cB)) {
    printf("Failed to query ADC volume.\n");

    return;
  }

  if (left_cB == right_cB) {
    printf("ADC volume: %d cB\n", left_cB);
  } else {
    printf("ADC volumes: Left=%d cB, Right=%d cB\n", left_cB, right_cB);
  }
}

static void cmd_avol_set_help(void)
{
  printf("Syntax: adc vol set <left/same cB> [<right cB>]\n");
  printf("Where cB parameters are ADC volume values in 0.1 dB units.\n");
  printf("\n");
}

static void cmd_avol_set(sl_cli_command_arg_t *arguments)
{
  int count;
  long left_volume_cB;
  long right_volume_cB;
  const char *arg;
  char *endp;

  count = sl_cli_get_argument_count(arguments);
  if (count < 1 || count > 2) {
    printf("Invalid number of arguments.\n");
    cmd_avol_set_help();

    return;
  }

  arg = sl_cli_get_argument_string(arguments, 0);
  left_volume_cB = strtol(arg, &endp, 0);

  if (*endp || left_volume_cB < INT16_MIN || left_volume_cB > INT16_MAX) {
    printf("Invalid volume value, expected a signed 16-bit integer in cB.\n");
    cmd_avol_set_help();

    return;
  }

  if (count == 2) {
    arg = sl_cli_get_argument_string(arguments, 1);
    right_volume_cB = strtol(arg, &endp, 0);

    if (*endp || right_volume_cB < INT16_MIN || right_volume_cB > INT16_MAX) {
      printf("Invalid volume value, expected a signed 16-bit integer in cB.\n");
      cmd_avol_set_help();

      return;
    }
  } else {
    right_volume_cB = left_volume_cB;
  }

  if (!i2scodec_set_adc_volume((int16_t)left_volume_cB, (int16_t)right_volume_cB)) {
    printf("Failed to set ADC volume.\n");

    return;
  }

  if (left_volume_cB == right_volume_cB) {
    printf("ADC volume set to %ld cB\n", left_volume_cB);
  } else {
    printf("ADC volumes set to Left=%ld cB, Right=%ld cB\n",
           left_volume_cB,
           right_volume_cB);
  }
}

static const char * const cli_mixer_source_short_names[CODEC_SOURCE__COUNT] = {
  [CODEC_SOURCE_DISABLED] = "off",
  [CODEC_SOURCE_LINE_IN] = "line",
  [CODEC_SOURCE_ANALOG_MIC] = "mic",
  [CODEC_SOURCE_LINE_IN_ANALOG_MIC] = "combined",
  [CODEC_SOURCE_DIGITAL_MIC] = "digmic",
};

static void cmd_print_mixer_source_parameter_list(void)
{
  unsigned int source_index;

  printf("Where source is one of: ");
  for (source_index = 0U; source_index < CODEC_SOURCE__COUNT; source_index++) {
    printf("%s = %s\n",
           cli_mixer_source_short_names[source_index],
           i2scodec_mixer_source_names[source_index]);
  }
}

static bool cmd_parse_mixer_source(const char *arg, i2scodec_mixer_source_t *source)
{
  unsigned int source_index;

  if (!arg || !source) {
    return false;
  }

  for (source_index = 0U; source_index < CODEC_SOURCE__COUNT; source_index++) {
    if (strcasecmp(arg, cli_mixer_source_short_names[source_index]) == 0) {
      *source = (i2scodec_mixer_source_t)source_index;

      return true;
    }
  }

  return false;
}

static void cmd_src_set_help(const char *command_name)
{
  printf("Syntax: %s src set <left/same source> [<right source>]\n", command_name);
  cmd_print_mixer_source_parameter_list();
  printf("\n");
}

static bool cmd_src_set_parse(const char *command_name,
                              sl_cli_command_arg_t *arguments,
                              int idx,
                              i2scodec_mixer_source_t *source)
{
  int count;
  const char *arg;

  count = sl_cli_get_argument_count(arguments);
  if (count <= idx) {
    printf("Invalid number of arguments.\n");
    cmd_src_set_help(command_name);

    return false;
  }

  arg = sl_cli_get_argument_string(arguments, idx);
  if (!cmd_parse_mixer_source(arg, source)) {
    printf("Invalid source value.\n");
    cmd_src_set_help(command_name);

    return false;
  }

  return true;
}

static void cmd_adc_src_get(sl_cli_command_arg_t *arguments)
{
  i2scodec_mixer_source_t left_source;
  i2scodec_mixer_source_t right_source;

  (void)arguments;

  if (!i2scodec_get_mixer_source(&left_source, &right_source)) {
    printf("Failed to query ADC mixer source.\n");

    return;
  }

  if (left_source == right_source) {
    printf("ADC mixer source: %s\n", i2scodec_mixer_source_names[(unsigned int)left_source]);
  } else {
    printf("ADC mixer sources: Left=%s, Right=%s\n",
           i2scodec_mixer_source_names[(unsigned int)left_source],
           i2scodec_mixer_source_names[(unsigned int)right_source]);
  }
}

static void cmd_adc_src_set(sl_cli_command_arg_t *arguments)
{
  int count;
  i2scodec_mixer_source_t left_source, right_source;

  count = sl_cli_get_argument_count(arguments);
  if (count < 1 || count > 2) {
    printf("Invalid number of arguments.\n");
    cmd_src_set_help("adc");

    return;
  }

  if (!cmd_src_set_parse("adc", arguments, 0, &left_source)) {
    return;
  }

  if (count == 2) {
    if (!cmd_src_set_parse("adc", arguments, 1, &right_source)) {
      return;
    }
  } else {
    right_source = left_source;
  }

  if (!i2scodec_set_mixer_source(left_source, right_source)) {
    printf("Failed to set ADC mixer source.\n");

    return;
  }

  if (left_source == right_source) {
    printf("ADC mixer sources set to %s\n", i2scodec_mixer_source_names[(unsigned int)left_source]);
  } else {
    printf("ADC mixer sources set to Left=%s, Right=%s\n",
           i2scodec_mixer_source_names[(unsigned int)left_source],
           i2scodec_mixer_source_names[(unsigned int)right_source]);
  }
}

static void cmd_adc_power_help(void)
{
  printf("Syntax: adc power <left/same state> [<right state>]\n");
  printf("Where state is on or off.\n");
  printf("\n");
}

static void cmd_adc_power(sl_cli_command_arg_t *arguments)
{
  int count;
  bool left_on;
  bool right_on;
  const char *arg;

  count = sl_cli_get_argument_count(arguments);
  if (count < 1 || count > 2) {
    printf("Invalid number of arguments.\n");
    cmd_adc_power_help();

    return;
  }

  arg = sl_cli_get_argument_string(arguments, 0);
  if (!cmd_on_off_parse(arg, &left_on)) {
    printf("Invalid state value, expected on or off.\n");
    cmd_adc_power_help();

    return;
  }

  if (count == 2) {
    arg = sl_cli_get_argument_string(arguments, 1);
    if (!cmd_on_off_parse(arg, &right_on)) {
      printf("Invalid state value, expected on or off.\n");
      cmd_adc_power_help();

      return;
    }
  } else {
    right_on = left_on;
  }

  if (!i2scodec_set_adc_power(left_on, right_on)) {
    printf("Failed to set ADC power state.\n");

    return;
  }

  if (left_on == right_on) {
    printf("ADC power state set to %s\n", left_on ? "on" : "off");
  } else {
    printf("ADC power states set to Left=%s, Right=%s\n",
           left_on ? "on" : "off",
           right_on ? "on" : "off");
  }
}

static void cmd_ladc_src_get(sl_cli_command_arg_t *arguments)
{
  i2scodec_mixer_source_t left_source, right_source;

  (void)arguments;

  if (!i2scodec_get_mixer_source(&left_source, &right_source)) {
    printf("Failed to query left ADC mixer source.\n");

    return;
  }

  printf("Left ADC mixer source: %s\n", i2scodec_mixer_source_names[(unsigned int)left_source]);
}

static void cmd_ladc_src_set(sl_cli_command_arg_t *arguments)
{
  i2scodec_mixer_source_t left_source, right_source;

  if (!i2scodec_get_mixer_source(&left_source, &right_source)) {
    printf("Failed to query ADC mixer sources.\n");

    return;
  }

  if (!cmd_src_set_parse("ladc", arguments, 0, &left_source)) {
    return;
  }

  if (!i2scodec_set_mixer_source(left_source, right_source)) {
    printf("Failed to set left ADC mixer source.\n");

    return;
  }

  printf("Left ADC mixer source set to %s\n", i2scodec_mixer_source_names[(unsigned int)left_source]);
}

static void cmd_ladc_power_on(sl_cli_command_arg_t *arguments)
{
  bool left_on;
  bool right_on;

  (void)arguments;

  if (!i2scodec_get_adc_power(&left_on, &right_on)) {
    printf("Failed to query ADC power state.\n");

    return;
  }

  (void)left_on;

  if (!i2scodec_set_adc_power(true, right_on)) {
    printf("Failed to turn left ADC power on.\n");

    return;
  }

  printf("Left ADC power turned on.\n");
}

static void cmd_ladc_power_off(sl_cli_command_arg_t *arguments)
{
  bool left_on;
  bool right_on;

  (void)arguments;

  if (!i2scodec_get_adc_power(&left_on, &right_on)) {
    printf("Failed to query ADC power state.\n");

    return;
  }

  (void)left_on;

  if (!i2scodec_set_adc_power(false, right_on)) {
    printf("Failed to turn left ADC power off.\n");

    return;
  }

  printf("Left ADC power turned off.\n");
}

static void cmd_radc_src_get(sl_cli_command_arg_t *arguments)
{
  i2scodec_mixer_source_t left_source, right_source;

  (void)arguments;

  if (!i2scodec_get_mixer_source(&left_source, &right_source)) {
    printf("Failed to query right ADC mixer source.\n");

    return;
  }

  printf("Right ADC mixer source: %s\n", i2scodec_mixer_source_names[(unsigned int)right_source]);
}

static void cmd_radc_src_set(sl_cli_command_arg_t *arguments)
{
  i2scodec_mixer_source_t left_source, right_source;

  if (!i2scodec_get_mixer_source(&left_source, &right_source)) {
    printf("Failed to query ADC mixer sources.\n");

    return;
  }

  if (!cmd_src_set_parse("radc", arguments, 0, &right_source)) {
    return;
  }

  if (!i2scodec_set_mixer_source(left_source, right_source)) {
    printf("Failed to set right ADC mixer source.\n");

    return;
  }

  printf("Right ADC mixer source set to %s\n", i2scodec_mixer_source_names[(unsigned int)right_source]);
}

static void cmd_radc_power_on(sl_cli_command_arg_t *arguments)
{
  bool left_on;
  bool right_on;

  (void)arguments;

  if (!i2scodec_get_adc_power(&left_on, &right_on)) {
    printf("Failed to query ADC power state.\n");

    return;
  }

  (void)right_on;

  if (!i2scodec_set_adc_power(left_on, true)) {
    printf("Failed to turn right ADC power on.\n");

    return;
  }

  printf("Right ADC power turned on.\n");
}

static void cmd_radc_power_off(sl_cli_command_arg_t *arguments)
{
  bool left_on;
  bool right_on;

  (void)arguments;

  if (!i2scodec_get_adc_power(&left_on, &right_on)) {
    printf("Failed to query ADC power state.\n");

    return;
  }

  (void)right_on;

  if (!i2scodec_set_adc_power(left_on, false)) {
    printf("Failed to turn right ADC power off.\n");

    return;
  }

  printf("Right ADC power turned off.\n");
}

static void cmd_ladc_vol_get(sl_cli_command_arg_t *arguments)
{
  int16_t left_cB;

  (void)arguments;

  if (!i2scodec_get_left_adc_volume(&left_cB)) {
    printf("Failed to query left ADC volume.\n");

    return;
  }

  printf("Left ADC volume: %d cB\n", left_cB);
}

static void cmd_ladc_vol_set_help(void)
{
  printf("Syntax: ladc vol set <cB>\n");
  printf("Where the cB parameter is the left ADC volume in 0.1 dB units.\n");
  printf("\n");
}

static void cmd_ladc_vol_set(sl_cli_command_arg_t *arguments)
{
  int count;
  long volume_cB;
  const char *arg;
  char *endp;

  count = sl_cli_get_argument_count(arguments);
  if (count != 1) {
    printf("Invalid number of arguments.\n");
    cmd_ladc_vol_set_help();

    return;
  }

  arg = sl_cli_get_argument_string(arguments, 0);
  volume_cB = strtol(arg, &endp, 0);

  if (*endp || volume_cB < INT16_MIN || volume_cB > INT16_MAX) {
    printf("Invalid volume value, expected a signed 16-bit integer in cB.\n");
    cmd_ladc_vol_set_help();

    return;
  }

  if (!i2scodec_set_left_adc_volume((int16_t)volume_cB)) {
    printf("Failed to set left ADC volume.\n");

    return;
  }

  printf("Left ADC volume set to %ld cB\n", volume_cB);
}

static void cmd_radc_vol_get(sl_cli_command_arg_t *arguments)
{
  int16_t right_cB;

  (void)arguments;

  if (!i2scodec_get_right_adc_volume(&right_cB)) {
    printf("Failed to query right ADC volume.\n");

    return;
  }

  printf("Right ADC volume: %d cB\n", right_cB);
}

static void cmd_radc_vol_set_help(void)
{
  printf("Syntax: radc vol set <cB>\n");
  printf("Where the cB parameter is the right ADC volume in 0.1 dB units.\n");
  printf("\n");
}

static void cmd_radc_vol_set(sl_cli_command_arg_t *arguments)
{
  int count;
  long volume_cB;
  const char *arg;
  char *endp;

  count = sl_cli_get_argument_count(arguments);
  if (count != 1) {
    printf("Invalid number of arguments.\n");
    cmd_radc_vol_set_help();

    return;
  }

  arg = sl_cli_get_argument_string(arguments, 0);
  volume_cB = strtol(arg, &endp, 0);

  if (*endp || volume_cB < INT16_MIN || volume_cB > INT16_MAX) {
    printf("Invalid volume value, expected a signed 16-bit integer in cB.\n");
    cmd_radc_vol_set_help();

    return;
  }

  if (!i2scodec_set_right_adc_volume((int16_t)volume_cB)) {
    printf("Failed to set right ADC volume.\n");

    return;
  }

  printf("Right ADC volume set to %ld cB\n", volume_cB);
}

static void cmd_lmic_vol_get(sl_cli_command_arg_t *arguments)
{
  bool enabled;
  int16_t volume_cB;

  (void)arguments;

  if (!i2scodec_get_left_mic_power(&enabled)) {
    printf("Failed to query left analog microphone state.\n");

    return;
  }

  if (!enabled) {
    printf("Left analog microphone: off\n");

    return;
  }

  if (!i2scodec_get_left_mic_volume(&volume_cB)) {
    printf("Failed to query left analog microphone volume.\n");

    return;
  }

  printf("Left analog microphone volume: %d cB\n", volume_cB);
}

static void cmd_lmic_vol_set_help(void)
{
  printf("Syntax: lmic vol set <cB>\n");
  printf("Where the cB parameter is the left analog microphone volume in 0.1 dB units.\n");
  printf("Supported range: 0..500 cB.\n");
  printf("\n");
}

static void cmd_lmic_vol_set(sl_cli_command_arg_t *arguments)
{
  int count;
  long volume_cB;
  const char *arg;
  char *endp;

  count = sl_cli_get_argument_count(arguments);
  if (count != 1) {
    printf("Invalid number of arguments.\n");
    cmd_lmic_vol_set_help();

    return;
  }

  arg = sl_cli_get_argument_string(arguments, 0);
  volume_cB = strtol(arg, &endp, 0);

  if (*endp || volume_cB < 0 || volume_cB > 500) {
    printf("Invalid volume value, expected a value between 0 and 500 cB.\n");
    cmd_lmic_vol_set_help();

    return;
  }

  if (!i2scodec_set_left_mic_volume((int16_t)volume_cB)) {
    printf("Failed to set left analog microphone volume.\n");

    return;
  }

  printf("Left analog microphone volume set to %ld cB\n", volume_cB);
}

static void cmd_lmic_power_on(sl_cli_command_arg_t *arguments)
{
  (void)arguments;

  if (!i2scodec_set_left_mic_power(true)) {
    printf("Failed to turn left analog microphone power on.\n");

    return;
  }

  printf("Left analog microphone power turned on.\n");
}

static void cmd_lmic_power_off(sl_cli_command_arg_t *arguments)
{
  (void)arguments;

  if (!i2scodec_set_left_mic_power(false)) {
    printf("Failed to turn left analog microphone power off.\n");

    return;
  }

  printf("Left analog microphone power turned off.\n");
}

static void cmd_rmic_vol_get(sl_cli_command_arg_t *arguments)
{
  bool enabled;
  int16_t volume_cB;

  (void)arguments;

  if (!i2scodec_get_right_mic_power(&enabled)) {
    printf("Failed to query right analog microphone state.\n");

    return;
  }

  if (!enabled) {
    printf("Right analog microphone: off\n");

    return;
  }

  if (!i2scodec_get_right_mic_volume(&volume_cB)) {
    printf("Failed to query right analog microphone volume.\n");

    return;
  }

  printf("Right analog microphone volume: %d cB\n", volume_cB);
}

static void cmd_rmic_vol_set_help(void)
{
  printf("Syntax: rmic vol set <cB>\n");
  printf("Where the cB parameter is the right analog microphone volume in 0.1 dB units.\n");
  printf("Supported range: 0..500 cB.\n");
  printf("\n");
}

static void cmd_rmic_vol_set(sl_cli_command_arg_t *arguments)
{
  int count;
  long volume_cB;
  const char *arg;
  char *endp;

  count = sl_cli_get_argument_count(arguments);
  if (count != 1) {
    printf("Invalid number of arguments.\n");
    cmd_rmic_vol_set_help();

    return;
  }

  arg = sl_cli_get_argument_string(arguments, 0);
  volume_cB = strtol(arg, &endp, 0);

  if (*endp || volume_cB < 0 || volume_cB > 500) {
    printf("Invalid volume value, expected a value between 0 and 500 cB.\n");
    cmd_rmic_vol_set_help();

    return;
  }

  if (!i2scodec_set_right_mic_volume((int16_t)volume_cB)) {
    printf("Failed to set right analog microphone volume.\n");

    return;
  }

  printf("Right analog microphone volume set to %ld cB\n", volume_cB);
}

static void cmd_rmic_power_on(sl_cli_command_arg_t *arguments)
{
  (void)arguments;

  if (!i2scodec_set_right_mic_power(true)) {
    printf("Failed to turn right analog microphone power on.\n");

    return;
  }

  printf("Right analog microphone power turned on.\n");
}

static void cmd_rmic_power_off(sl_cli_command_arg_t *arguments)
{
  (void)arguments;

  if (!i2scodec_set_right_mic_power(false)) {
    printf("Failed to turn right analog microphone power off.\n");

    return;
  }

  printf("Right analog microphone power turned off.\n");
}

static void cmd_lline_vol_get(sl_cli_command_arg_t *arguments)
{
  bool enabled;
  int16_t left_cB;
  int16_t right_cB;
  bool mute_left;
  bool mute_right;

  (void)arguments;

  if (!i2scodec_get_left_line_power(&enabled)) {
    printf("Failed to query left line input state.\n");

    return;
  }

  if (!enabled) {
    printf("Left line input: off\n");

    return;
  }

  if (!i2scodec_get_line_mute(&mute_left, &mute_right)) {
    printf("Failed to query left line input mute state.\n");

    return;
  }

  (void)mute_right;

  if (mute_left) {
    printf("Left line input: muted\n");

    return;
  }

  if (!i2scodec_get_line_volume(&left_cB, &right_cB)) {
    printf("Failed to query left line input volume.\n");

    return;
  }

  (void)right_cB;

  printf("Left line input volume: %d cB\n", left_cB);
}

static void cmd_lline_vol_set_help(void)
{
  printf("Syntax: lline vol set <cB>\n");
  printf("Where the cB parameter is the left line input gain in 0.1 dB units.\n");
  printf("\n");
}

static void cmd_lline_vol_set(sl_cli_command_arg_t *arguments)
{
  int count;
  long volume_cB;
  const char *arg;
  char *endp;
  int16_t left_cB;
  int16_t right_cB;

  count = sl_cli_get_argument_count(arguments);
  if (count != 1) {
    printf("Invalid number of arguments.\n");
    cmd_lline_vol_set_help();

    return;
  }

  arg = sl_cli_get_argument_string(arguments, 0);
  volume_cB = strtol(arg, &endp, 0);

  if (*endp || volume_cB < INT16_MIN || volume_cB > INT16_MAX) {
    printf("Invalid volume value, expected a signed 16-bit integer in cB.\n");
    cmd_lline_vol_set_help();

    return;
  }

  if (!i2scodec_get_line_volume(&left_cB, &right_cB)) {
    printf("Failed to query line input volume.\n");

    return;
  }

  (void)left_cB;

  if (!i2scodec_set_line_volume((int16_t)volume_cB, right_cB)) {
    printf("Failed to set left line input volume.\n");

    return;
  }

  printf("Left line input volume set to %ld cB\n", volume_cB);
}

static void cmd_lline_mute(sl_cli_command_arg_t *arguments)
{
  bool mute_left;
  bool mute_right;

  (void)arguments;

  if (!i2scodec_get_line_mute(&mute_left, &mute_right)) {
    printf("Failed to query line input mute state.\n");

    return;
  }

  (void)mute_left;

  if (!i2scodec_set_line_mute(true, mute_right)) {
    printf("Failed to mute left line input channel.\n");

    return;
  }

  printf("Left line input muted.\n");
}

static void cmd_lline_unmute(sl_cli_command_arg_t *arguments)
{
  bool mute_left;
  bool mute_right;

  (void)arguments;

  if (!i2scodec_get_line_mute(&mute_left, &mute_right)) {
    printf("Failed to query line input mute state.\n");

    return;
  }

  (void)mute_left;

  if (!i2scodec_set_line_mute(false, mute_right)) {
    printf("Failed to unmute left line input channel.\n");

    return;
  }

  printf("Left line input unmuted.\n");
}

static void cmd_lline_power_on(sl_cli_command_arg_t *arguments)
{
  (void)arguments;

  if (!i2scodec_set_left_line_power(true)) {
    printf("Failed to turn left line input power on.\n");

    return;
  }

  printf("Left line input power turned on.\n");
}

static void cmd_lline_power_off(sl_cli_command_arg_t *arguments)
{
  (void)arguments;

  if (!i2scodec_set_left_line_power(false)) {
    printf("Failed to turn left line input power off.\n");

    return;
  }

  printf("Left line input power turned off.\n");
}

static void cmd_rline_vol_get(sl_cli_command_arg_t *arguments)
{
  bool enabled;
  int16_t left_cB;
  int16_t right_cB;
  bool mute_left;
  bool mute_right;

  (void)arguments;

  if (!i2scodec_get_right_line_power(&enabled)) {
    printf("Failed to query right line input state.\n");

    return;
  }

  if (!enabled) {
    printf("Right line input: off\n");

    return;
  }

  if (!i2scodec_get_line_mute(&mute_left, &mute_right)) {
    printf("Failed to query right line input mute state.\n");

    return;
  }

  (void)mute_left;

  if (mute_right) {
    printf("Right line input: muted\n");

    return;
  }

  if (!i2scodec_get_line_volume(&left_cB, &right_cB)) {
    printf("Failed to query right line input volume.\n");

    return;
  }

  (void)left_cB;

  printf("Right line input volume: %d cB\n", right_cB);
}

static void cmd_rline_vol_set_help(void)
{
  printf("Syntax: rline vol set <cB>\n");
  printf("Where the cB parameter is the right line input gain in 0.1 dB units.\n");
  printf("\n");
}

static void cmd_rline_vol_set(sl_cli_command_arg_t *arguments)
{
  int count;
  long volume_cB;
  const char *arg;
  char *endp;
  int16_t left_cB;
  int16_t right_cB;

  count = sl_cli_get_argument_count(arguments);
  if (count != 1) {
    printf("Invalid number of arguments.\n");
    cmd_rline_vol_set_help();

    return;
  }

  arg = sl_cli_get_argument_string(arguments, 0);
  volume_cB = strtol(arg, &endp, 0);

  if (*endp || volume_cB < INT16_MIN || volume_cB > INT16_MAX) {
    printf("Invalid volume value, expected a signed 16-bit integer in cB.\n");
    cmd_rline_vol_set_help();

    return;
  }

  if (!i2scodec_get_line_volume(&left_cB, &right_cB)) {
    printf("Failed to query line input volume.\n");

    return;
  }

  (void)right_cB;

  if (!i2scodec_set_line_volume(left_cB, (int16_t)volume_cB)) {
    printf("Failed to set right line input volume.\n");

    return;
  }

  printf("Right line input volume set to %ld cB\n", volume_cB);
}

static void cmd_rline_mute(sl_cli_command_arg_t *arguments)
{
  bool mute_left;
  bool mute_right;

  (void)arguments;

  if (!i2scodec_get_line_mute(&mute_left, &mute_right)) {
    printf("Failed to query line input mute state.\n");

    return;
  }

  (void)mute_right;

  if (!i2scodec_set_line_mute(mute_left, true)) {
    printf("Failed to mute right line input channel.\n");

    return;
  }

  printf("Right line input muted.\n");
}

static void cmd_rline_unmute(sl_cli_command_arg_t *arguments)
{
  bool mute_left;
  bool mute_right;

  (void)arguments;

  if (!i2scodec_get_line_mute(&mute_left, &mute_right)) {
    printf("Failed to query line input mute state.\n");

    return;
  }

  (void)mute_right;

  if (!i2scodec_set_line_mute(mute_left, false)) {
    printf("Failed to unmute right line input channel.\n");

    return;
  }

  printf("Right line input unmuted.\n");
}

static void cmd_rline_power_on(sl_cli_command_arg_t *arguments)
{
  (void)arguments;

  if (!i2scodec_set_right_line_power(true)) {
    printf("Failed to turn right line input power on.\n");

    return;
  }

  printf("Right line input power turned on.\n");
}

static void cmd_rline_power_off(sl_cli_command_arg_t *arguments)
{
  (void)arguments;

  if (!i2scodec_set_right_line_power(false)) {
    printf("Failed to turn right line input power off.\n");

    return;
  }

  printf("Right line input power turned off.\n");
}

static void cmd_secondary_vol_get(sl_cli_command_arg_t *arguments)
{
  int16_t left_cB;
  int16_t right_cB;
  bool mute_left;
  bool mute_right;

  (void)arguments;

  if (!i2scodec_get_secondary_volume(&left_cB, &right_cB)) {
    printf("Failed to query secondary volume.\n");

    return;
  }

  if (!i2scodec_get_secondary_mute(&mute_left, &mute_right)) {
    printf("Failed to query secondary mute state.\n");

    return;
  }

  if (mute_left || mute_right) {
    printf("Secondary channels: muted\n");

    return;
  }

  if (left_cB == right_cB) {
    printf("Secondary volume: %d cB\n", left_cB);
  } else {
    printf("Secondary volumes: Left=%d cB, Right=%d cB\n", left_cB, right_cB);
  }
}

static void cmd_secondary_vol_set_help(void)
{
  printf("Syntax: secondary vol set <left/same cB> [<right cB>]\n");
  printf("Where cB parameters are secondary volume values in 0.1 dB units.\n");
  printf("\n");
}

static void cmd_secondary_vol_set(sl_cli_command_arg_t *arguments)
{
  int count;
  long left_volume_cB;
  long right_volume_cB;
  const char *arg;
  char *endp;

  count = sl_cli_get_argument_count(arguments);
  if (count < 1 || count > 2) {
    printf("Invalid number of arguments.\n");
    cmd_secondary_vol_set_help();

    return;
  }

  arg = sl_cli_get_argument_string(arguments, 0);
  left_volume_cB = strtol(arg, &endp, 0);

  if (*endp || left_volume_cB < INT16_MIN || left_volume_cB > INT16_MAX) {
    printf("Invalid volume value, expected a signed 16-bit integer in cB.\n");
    cmd_secondary_vol_set_help();

    return;
  }

  if (count == 2) {
    arg = sl_cli_get_argument_string(arguments, 1);
    right_volume_cB = strtol(arg, &endp, 0);

    if (*endp || right_volume_cB < INT16_MIN || right_volume_cB > INT16_MAX) {
      printf("Invalid volume value, expected a signed 16-bit integer in cB.\n");
      cmd_secondary_vol_set_help();

      return;
    }
  } else {
    right_volume_cB = left_volume_cB;
  }

  if (!i2scodec_set_secondary_volume((int16_t)left_volume_cB, (int16_t)right_volume_cB)) {
    printf("Failed to set secondary volume.\n");

    return;
  }

  if (left_volume_cB == right_volume_cB) {
    printf("Secondary volume set to %ld cB\n", left_volume_cB);
  } else {
    printf("Secondary volumes set to Left=%ld cB, Right=%ld cB\n",
           left_volume_cB,
           right_volume_cB);
  }
}

static void cmd_secondary_mute_help(void)
{
  printf("Syntax: secondary mute <left/same state> [<right state>]\n");
  printf("Where state is on or off.\n");
  printf("\n");
}

static void cmd_secondary_mute(sl_cli_command_arg_t *arguments)
{
  int count;
  bool mute_left;
  bool mute_right;
  const char *arg;

  count = sl_cli_get_argument_count(arguments);
  if (count < 1 || count > 2) {
    printf("Invalid number of arguments.\n");
    cmd_secondary_mute_help();

    return;
  }

  arg = sl_cli_get_argument_string(arguments, 0);
  if (!cmd_on_off_parse(arg, &mute_left)) {
    printf("Invalid state value, expected on or off.\n");
    cmd_secondary_mute_help();

    return;
  }

  if (count == 2) {
    arg = sl_cli_get_argument_string(arguments, 1);
    if (!cmd_on_off_parse(arg, &mute_right)) {
      printf("Invalid state value, expected on or off.\n");
      cmd_secondary_mute_help();

      return;
    }
  } else {
    mute_right = mute_left;
  }

  if (!i2scodec_set_secondary_mute(mute_left, mute_right)) {
    printf("Failed to set secondary mute state.\n");

    return;
  }

  if (mute_left == mute_right) {
    printf("Secondary mute state set to %s\n", mute_left ? "on" : "off");
  } else {
    printf("Secondary mute states set to Left=%s, Right=%s\n",
           mute_left ? "on" : "off",
           mute_right ? "on" : "off");
  }
}

static const sl_cli_command_info_t sli_cmd_master_vol_get =
  SL_CLI_COMMAND(cmd_master_vol_get,
                 "Query master volume",
                 "",
                 { SL_CLI_ARG_END, });

static const sl_cli_command_info_t sli_cmd_master_vol_set =
  SL_CLI_COMMAND(cmd_master_vol_set,
                 "Set master volume for both channels",
                 "<left/same cB> - volume in cB (1/10 dB)" SL_CLI_UNIT_SEPARATOR
                 "[<right cB>] - volume in cB (1/10 dB)",
                 { SL_CLI_ARG_STRINGOPT, SL_CLI_ARG_END, });

static const sl_cli_command_info_t sli_cmd_master_mute =
  SL_CLI_COMMAND(cmd_master_mute,
                 "Control the mute state of the master channels",
                 "<left/same state> - on|off" SL_CLI_UNIT_SEPARATOR
                 "[<right state>] - on|off",
                 { SL_CLI_ARG_STRINGOPT, SL_CLI_ARG_END, });

static const sl_cli_command_entry_t cmdtable_master_vol[] = {
  { "get", &sli_cmd_master_vol_get, false, },
  { "set", &sli_cmd_master_vol_set, false, },
  { NULL, NULL, false, },
};

static const sl_cli_command_info_t sli_cmd_master_vol =
  SL_CLI_COMMAND_GROUP(&cmdtable_master_vol,
                       "Master volume-related commands");

static const sl_cli_command_entry_t cmdtable_master[] = {
  { "vol", &sli_cmd_master_vol, false, },
  { "mute", &sli_cmd_master_mute, false, },
  { NULL, NULL, false, },
};

static const sl_cli_command_info_t sli_cmd_master =
  SL_CLI_COMMAND_GROUP(&cmdtable_master,
                       "Master-related commands");

static const sl_cli_command_info_t sli_cmd_line_vol_get =
  SL_CLI_COMMAND(cmd_line_vol_get,
                 "Query line input volume",
                 "",
                 { SL_CLI_ARG_END, });

static const sl_cli_command_info_t sli_cmd_line_vol_set =
  SL_CLI_COMMAND(cmd_line_vol_set,
                 "Set line input volume for both channels",
                 "<left/same cB> - volume in cB (1/10 dB)" SL_CLI_UNIT_SEPARATOR
                 "[<right cB>] - volume in cB (1/10 dB)",
                 { SL_CLI_ARG_STRINGOPT, SL_CLI_ARG_END, });

static const sl_cli_command_info_t sli_cmd_line_mute =
  SL_CLI_COMMAND(cmd_line_mute,
                 "Control the mute state of the line input channels",
                 "<left/same state> - on|off" SL_CLI_UNIT_SEPARATOR
                 "[<right state>] - on|off",
                 { SL_CLI_ARG_STRINGOPT, SL_CLI_ARG_END, });

static const sl_cli_command_entry_t cmdtable_line_vol[] = {
  { "get", &sli_cmd_line_vol_get, false, },
  { "set", &sli_cmd_line_vol_set, false, },
  { NULL, NULL, false, },
};

static const sl_cli_command_info_t sli_cmd_line_vol =
  SL_CLI_COMMAND_GROUP(&cmdtable_line_vol,
                       "Line input volume-related commands");

static const sl_cli_command_info_t sli_cmd_line_power =
  SL_CLI_COMMAND(cmd_line_power,
                 "Control the power of the line input channels",
                 "<left/same state> - on|off" SL_CLI_UNIT_SEPARATOR
                 "[<right state>] - on|off",
                 { SL_CLI_ARG_STRINGOPT, SL_CLI_ARG_END, });

static const sl_cli_command_entry_t cmdtable_line[] = {
  { "vol", &sli_cmd_line_vol, false, },
  { "mute", &sli_cmd_line_mute, false, },
  { "power", &sli_cmd_line_power, false, },
  { NULL, NULL, false, },
};

static const sl_cli_command_info_t sli_cmd_line =
  SL_CLI_COMMAND_GROUP(&cmdtable_line,
                       "Line input-related commands");

static const sl_cli_command_info_t sli_cmd_dac_vol_get =
  SL_CLI_COMMAND(cmd_dac_vol_get,
                 "Query DAC volume",
                 "",
                 { SL_CLI_ARG_END, });

static const sl_cli_command_info_t sli_cmd_dac_vol_set =
  SL_CLI_COMMAND(cmd_dac_vol_set,
                 "Set DAC volume",
                 "<cB> - the volume in cB (1/10 dB)",
                 { SL_CLI_ARG_STRING, SL_CLI_ARG_END, });

static const sl_cli_command_info_t sli_cmd_dac_vol_mute =
  SL_CLI_COMMAND(cmd_dac_vol_mute,
                 "Mute DAC",
                 "",
                 { SL_CLI_ARG_END, });

static const sl_cli_command_info_t sli_cmd_dac_vol_unmute =
  SL_CLI_COMMAND(cmd_dac_vol_unmute,
                 "Unmute DAC",
                 "",
                 { SL_CLI_ARG_END, });

static const sl_cli_command_info_t sli_cmd_dac_vol_muted =
  SL_CLI_COMMAND(cmd_dac_vol_muted,
                 "Query DAC mute state",
                 "",
                 { SL_CLI_ARG_END, });

static const sl_cli_command_entry_t cmdtable_dac_vol[] = {
  { "get", &sli_cmd_dac_vol_get, false, },
  { "set", &sli_cmd_dac_vol_set, false, },
  { "mute", &sli_cmd_dac_vol_mute, false, },
  { "unmute", &sli_cmd_dac_vol_unmute, false, },
  { "muted", &sli_cmd_dac_vol_muted, false, },
  { NULL, NULL, false, },
};

static const sl_cli_command_info_t sli_cmd_dac_vol =
  SL_CLI_COMMAND_GROUP(&cmdtable_dac_vol,
                       "DAC volume-related commands");

static const sl_cli_command_entry_t cmdtable_dac[] = {
  { "vol", &sli_cmd_dac_vol, false, },
  { NULL, NULL, false, },
};

static const sl_cli_command_info_t sli_cmd_dac =
  SL_CLI_COMMAND_GROUP(&cmdtable_dac,
                       "DAC-related commands");

static const sl_cli_command_info_t sli_cmd_avol_get =
  SL_CLI_COMMAND(cmd_avol_get,
                 "Query ADC volume",
                 "",
                 { SL_CLI_ARG_END, });

static const sl_cli_command_info_t sli_cmd_avol_set =
  SL_CLI_COMMAND(cmd_avol_set,
                 "Set ADC volume for both channels",
                 "<left/same cB> - volume in cB (1/10 dB)" SL_CLI_UNIT_SEPARATOR
                 "[<right cB>] - volume in cB (1/10 dB)",
                 { SL_CLI_ARG_STRINGOPT, SL_CLI_ARG_END, });

static const sl_cli_command_entry_t cmdtable_avol[] = {
  { "get", &sli_cmd_avol_get, false, },
  { "set", &sli_cmd_avol_set, false, },
  { NULL, NULL, false, },
};

static const sl_cli_command_info_t sli_cmd_avol =
  SL_CLI_COMMAND_GROUP(&cmdtable_avol,
                       "ADC volume-related commands");

static const sl_cli_command_info_t sli_cmd_adc_src_get =
  SL_CLI_COMMAND(cmd_adc_src_get,
                 "Query ADC mixer source",
                 "",
                 { SL_CLI_ARG_END, });

static const sl_cli_command_info_t sli_cmd_adc_src_set =
  SL_CLI_COMMAND(cmd_adc_src_set,
                 "Set ADC mixer source for both channels",
                 "<left/same source> - off|mic|line|digmic|combined" SL_CLI_UNIT_SEPARATOR
                 "[<right source>] - off|mic|line|digmic|combined",
                 { SL_CLI_ARG_STRINGOPT, SL_CLI_ARG_END, });

static const sl_cli_command_entry_t cmdtable_adc_src[] = {
  { "get", &sli_cmd_adc_src_get, false, },
  { "set", &sli_cmd_adc_src_set, false, },
  { NULL, NULL, false, },
};

static const sl_cli_command_info_t sli_cmd_adc_src =
  SL_CLI_COMMAND_GROUP(&cmdtable_adc_src,
                       "ADC mixer source commands");

static const sl_cli_command_info_t sli_cmd_adc_power =
  SL_CLI_COMMAND(cmd_adc_power,
                 "Control the power of the ADC channels",
                 "<left/same state> - on|off" SL_CLI_UNIT_SEPARATOR
                 "[<right state>] - on|off",
                 { SL_CLI_ARG_STRINGOPT, SL_CLI_ARG_END, });

static const sl_cli_command_entry_t cmdtable_adc[] = {
  { "vol", &sli_cmd_avol, false, },
  { "power", &sli_cmd_adc_power, false, },
  { NULL, NULL, false, },
};

static const sl_cli_command_info_t sli_cmd_adc =
  SL_CLI_COMMAND_GROUP(&cmdtable_adc,
                       "ADC-related commands");

static const sl_cli_command_entry_t cmdtable_adc_with_src[] = {
  { "vol", &sli_cmd_avol, false, },
  { "src", &sli_cmd_adc_src, false, },
  { "power", &sli_cmd_adc_power, false, },
  { NULL, NULL, false, },
};

static const sl_cli_command_info_t sli_cmd_adc_with_src =
  SL_CLI_COMMAND_GROUP(&cmdtable_adc_with_src,
                       "ADC-related commands");

static const sl_cli_command_info_t sli_cmd_ladc_vol_get =
  SL_CLI_COMMAND(cmd_ladc_vol_get,
                 "Query left ADC volume",
                 "",
                 { SL_CLI_ARG_END, });

static const sl_cli_command_info_t sli_cmd_ladc_vol_set =
  SL_CLI_COMMAND(cmd_ladc_vol_set,
                 "Set left ADC volume",
                 "<cB> - the volume in cB (1/10 dB)",
                 { SL_CLI_ARG_STRING, SL_CLI_ARG_END, });

static const sl_cli_command_entry_t cmdtable_ladc_vol[] = {
  { "get", &sli_cmd_ladc_vol_get, false, },
  { "set", &sli_cmd_ladc_vol_set, false, },
  { NULL, NULL, false, },
};

static const sl_cli_command_info_t sli_cmd_ladc_vol =
  SL_CLI_COMMAND_GROUP(&cmdtable_ladc_vol,
                       "Left ADC volume commands");

static const sl_cli_command_info_t sli_cmd_ladc_src_get =
  SL_CLI_COMMAND(cmd_ladc_src_get,
                 "Query left ADC mixer source",
                 "",
                 { SL_CLI_ARG_END, });

static const sl_cli_command_info_t sli_cmd_ladc_src_set =
  SL_CLI_COMMAND(cmd_ladc_src_set,
                 "Set left ADC mixer source",
                 "<source> - off|mic|line|digmic|combined",
                 { SL_CLI_ARG_STRING, SL_CLI_ARG_END, });

static const sl_cli_command_info_t sli_cmd_ladc_power_on =
  SL_CLI_COMMAND(cmd_ladc_power_on,
                 "Turn left ADC channel on",
                 "",
                 { SL_CLI_ARG_END, });

static const sl_cli_command_info_t sli_cmd_ladc_power_off =
  SL_CLI_COMMAND(cmd_ladc_power_off,
                 "Turn left ADC channel off",
                 "",
                 { SL_CLI_ARG_END, });

static const sl_cli_command_entry_t cmdtable_ladc_src[] = {
  { "get", &sli_cmd_ladc_src_get, false, },
  { "set", &sli_cmd_ladc_src_set, false, },
  { NULL, NULL, false, },
};

static const sl_cli_command_info_t sli_cmd_ladc_src =
  SL_CLI_COMMAND_GROUP(&cmdtable_ladc_src,
                       "Left ADC mixer source commands");

static const sl_cli_command_entry_t cmdtable_ladc_power[] = {
  { "on", &sli_cmd_ladc_power_on, false, },
  { "off", &sli_cmd_ladc_power_off, false, },
  { NULL, NULL, false, },
};

static const sl_cli_command_info_t sli_cmd_ladc_power =
  SL_CLI_COMMAND_GROUP(&cmdtable_ladc_power,
                       "Left ADC power-related commands");

static const sl_cli_command_entry_t cmdtable_ladc[] = {
  { "vol", &sli_cmd_ladc_vol, false, },
  { "power", &sli_cmd_ladc_power, false, },
  { NULL, NULL, false, },
};

static const sl_cli_command_info_t sli_cmd_ladc =
  SL_CLI_COMMAND_GROUP(&cmdtable_ladc,
                       "Left ADC-related commands");

static const sl_cli_command_entry_t cmdtable_ladc_with_src[] = {
  { "vol", &sli_cmd_ladc_vol, false, },
  { "src", &sli_cmd_ladc_src, false, },
  { "power", &sli_cmd_ladc_power, false, },
  { NULL, NULL, false, },
};

static const sl_cli_command_info_t sli_cmd_ladc_with_src =
  SL_CLI_COMMAND_GROUP(&cmdtable_ladc_with_src,
                       "Left ADC-related commands");

static const sl_cli_command_info_t sli_cmd_radc_vol_get =
  SL_CLI_COMMAND(cmd_radc_vol_get,
                 "Query right ADC volume",
                 "",
                 { SL_CLI_ARG_END, });

static const sl_cli_command_info_t sli_cmd_radc_vol_set =
  SL_CLI_COMMAND(cmd_radc_vol_set,
                 "Set right ADC volume",
                 "<cB> - the volume in cB (1/10 dB)",
                 { SL_CLI_ARG_STRING, SL_CLI_ARG_END, });

static const sl_cli_command_entry_t cmdtable_radc_vol[] = {
  { "get", &sli_cmd_radc_vol_get, false, },
  { "set", &sli_cmd_radc_vol_set, false, },
  { NULL, NULL, false, },
};

static const sl_cli_command_info_t sli_cmd_radc_vol =
  SL_CLI_COMMAND_GROUP(&cmdtable_radc_vol,
                       "Right ADC volume commands");

static const sl_cli_command_info_t sli_cmd_radc_src_get =
  SL_CLI_COMMAND(cmd_radc_src_get,
                 "Query right ADC mixer source",
                 "",
                 { SL_CLI_ARG_END, });

static const sl_cli_command_info_t sli_cmd_radc_src_set =
  SL_CLI_COMMAND(cmd_radc_src_set,
                 "Set right ADC mixer source",
                 "<source> - off|mic|line|digmic|combined",
                 { SL_CLI_ARG_STRING, SL_CLI_ARG_END, });

static const sl_cli_command_info_t sli_cmd_radc_power_on =
  SL_CLI_COMMAND(cmd_radc_power_on,
                 "Turn right ADC channel on",
                 "",
                 { SL_CLI_ARG_END, });

static const sl_cli_command_info_t sli_cmd_radc_power_off =
  SL_CLI_COMMAND(cmd_radc_power_off,
                 "Turn right ADC channel off",
                 "",
                 { SL_CLI_ARG_END, });

static const sl_cli_command_entry_t cmdtable_radc_src[] = {
  { "get", &sli_cmd_radc_src_get, false, },
  { "set", &sli_cmd_radc_src_set, false, },
  { NULL, NULL, false, },
};

static const sl_cli_command_info_t sli_cmd_radc_src =
  SL_CLI_COMMAND_GROUP(&cmdtable_radc_src,
                       "Right ADC mixer source commands");

static const sl_cli_command_entry_t cmdtable_radc_power[] = {
  { "on", &sli_cmd_radc_power_on, false, },
  { "off", &sli_cmd_radc_power_off, false, },
  { NULL, NULL, false, },
};

static const sl_cli_command_info_t sli_cmd_radc_power =
  SL_CLI_COMMAND_GROUP(&cmdtable_radc_power,
                       "Right ADC power-related commands");

static const sl_cli_command_entry_t cmdtable_radc[] = {
  { "vol", &sli_cmd_radc_vol, false, },
  { "power", &sli_cmd_radc_power, false, },
  { NULL, NULL, false, },
};

static const sl_cli_command_info_t sli_cmd_radc =
  SL_CLI_COMMAND_GROUP(&cmdtable_radc,
                       "Right ADC-related commands");

static const sl_cli_command_entry_t cmdtable_radc_with_src[] = {
  { "vol", &sli_cmd_radc_vol, false, },
  { "src", &sli_cmd_radc_src, false, },
  { "power", &sli_cmd_radc_power, false, },
  { NULL, NULL, false, },
};

static const sl_cli_command_info_t sli_cmd_radc_with_src =
  SL_CLI_COMMAND_GROUP(&cmdtable_radc_with_src,
                       "Right ADC-related commands");

static const sl_cli_command_info_t sli_cmd_lmic_power_on =
  SL_CLI_COMMAND(cmd_lmic_power_on,
                 "Turn left analog microphone power on",
                 "",
                 { SL_CLI_ARG_END, });

static const sl_cli_command_info_t sli_cmd_lmic_power_off =
  SL_CLI_COMMAND(cmd_lmic_power_off,
                 "Turn left analog microphone power off",
                 "",
                 { SL_CLI_ARG_END, });

static const sl_cli_command_entry_t cmdtable_lmic_power[] = {
  { "on", &sli_cmd_lmic_power_on, false, },
  { "off", &sli_cmd_lmic_power_off, false, },
  { NULL, NULL, false, },
};

static const sl_cli_command_info_t sli_cmd_lmic_power =
  SL_CLI_COMMAND_GROUP(&cmdtable_lmic_power,
                       "Right analog microphone power-related commands");

static const sl_cli_command_info_t sli_cmd_lmic_vol_get =
  SL_CLI_COMMAND(cmd_lmic_vol_get,
                 "Query left analog microphone volume",
                 "",
                 { SL_CLI_ARG_END, });

static const sl_cli_command_info_t sli_cmd_lmic_vol_set =
  SL_CLI_COMMAND(cmd_lmic_vol_set,
                 "Set left analog microphone volume",
                 "<cB> - the volume in cB (1/10 dB), range 0..500",
                 { SL_CLI_ARG_STRING, SL_CLI_ARG_END, });

static const sl_cli_command_entry_t cmdtable_lmic_vol[] = {
  { "get", &sli_cmd_lmic_vol_get, false, },
  { "set", &sli_cmd_lmic_vol_set, false, },
  { NULL, NULL, false, },
};

static const sl_cli_command_info_t sli_cmd_lmic_vol =
  SL_CLI_COMMAND_GROUP(&cmdtable_lmic_vol,
                       "Left analog microphone volume-related commands");

static const sl_cli_command_info_t sli_cmd_rmic_power_on =
  SL_CLI_COMMAND(cmd_rmic_power_on,
                 "Turn right analog microphone power on",
                 "",
                 { SL_CLI_ARG_END, });

static const sl_cli_command_info_t sli_cmd_rmic_power_off =
  SL_CLI_COMMAND(cmd_rmic_power_off,
                 "Turn right analog microphone power off",
                 "",
                 { SL_CLI_ARG_END, });

static const sl_cli_command_entry_t cmdtable_rmic_power[] = {
  { "on", &sli_cmd_rmic_power_on, false, },
  { "off", &sli_cmd_rmic_power_off, false, },
  { NULL, NULL, false, },
};

static const sl_cli_command_info_t sli_cmd_rmic_power =
  SL_CLI_COMMAND_GROUP(&cmdtable_rmic_power,
                       "Right analog microphone power-related commands");

static const sl_cli_command_info_t sli_cmd_rmic_vol_get =
  SL_CLI_COMMAND(cmd_rmic_vol_get,
                 "Query right analog microphone volume",
                 "",
                 { SL_CLI_ARG_END, });

static const sl_cli_command_info_t sli_cmd_rmic_vol_set =
  SL_CLI_COMMAND(cmd_rmic_vol_set,
                 "Set right analog microphone volume",
                 "<cB> - the volume in cB (1/10 dB), range 0..500",
                 { SL_CLI_ARG_STRING, SL_CLI_ARG_END, });

static const sl_cli_command_entry_t cmdtable_rmic_vol[] = {
  { "get", &sli_cmd_rmic_vol_get, false, },
  { "set", &sli_cmd_rmic_vol_set, false, },
  { NULL, NULL, false, },
};

static const sl_cli_command_info_t sli_cmd_rmic_vol =
  SL_CLI_COMMAND_GROUP(&cmdtable_rmic_vol,
                       "Right analog microphone volume-related commands");

static const sl_cli_command_entry_t cmdtable_lmic[] = {
  { "vol", &sli_cmd_lmic_vol, false, },
  { "power", &sli_cmd_lmic_power, false, },
  { NULL, NULL, false, },
};

static const sl_cli_command_info_t sli_cmd_lmic =
  SL_CLI_COMMAND_GROUP(&cmdtable_lmic,
                       "Left analog microphone-related commands");

static const sl_cli_command_entry_t cmdtable_rmic[] = {
  { "vol", &sli_cmd_rmic_vol, false, },
  { "power", &sli_cmd_rmic_power, false, },
  { NULL, NULL, false, },
};

static const sl_cli_command_info_t sli_cmd_rmic =
  SL_CLI_COMMAND_GROUP(&cmdtable_rmic,
                       "Right analog microphone-related commands");

static const sl_cli_command_info_t sli_cmd_lline_power_on =
  SL_CLI_COMMAND(cmd_lline_power_on,
                 "Turn left line input channel on",
                 "",
                 { SL_CLI_ARG_END, });

static const sl_cli_command_info_t sli_cmd_lline_power_off =
  SL_CLI_COMMAND(cmd_lline_power_off,
                 "Turn left line input channel off",
                 "",
                 { SL_CLI_ARG_END, });

static const sl_cli_command_entry_t cmdtable_lline_power[] = {
  { "on", &sli_cmd_lline_power_on, false, },
  { "off", &sli_cmd_lline_power_off, false, },
  { NULL, NULL, false, },
};

static const sl_cli_command_info_t sli_cmd_lline_power =
  SL_CLI_COMMAND_GROUP(&cmdtable_lline_power,
                       "Left line input power-related commands");

static const sl_cli_command_info_t sli_cmd_lline_vol_get =
  SL_CLI_COMMAND(cmd_lline_vol_get,
                 "Query left line input volume",
                 "",
                 { SL_CLI_ARG_END, });

static const sl_cli_command_info_t sli_cmd_lline_vol_set =
  SL_CLI_COMMAND(cmd_lline_vol_set,
                 "Set left line input volume",
                 "<cB> - the volume in cB (1/10 dB)",
                 { SL_CLI_ARG_STRING, SL_CLI_ARG_END, });

static const sl_cli_command_entry_t cmdtable_lline_vol[] = {
  { "get", &sli_cmd_lline_vol_get, false, },
  { "set", &sli_cmd_lline_vol_set, false, },
  { NULL, NULL, false, },
};

static const sl_cli_command_info_t sli_cmd_lline_vol =
  SL_CLI_COMMAND_GROUP(&cmdtable_lline_vol,
                       "Left line input volume-related commands");

static const sl_cli_command_info_t sli_cmd_lline_mute =
  SL_CLI_COMMAND(cmd_lline_mute,
                 "Mute left line input channel",
                 "",
                 { SL_CLI_ARG_END, });

static const sl_cli_command_info_t sli_cmd_lline_unmute =
  SL_CLI_COMMAND(cmd_lline_unmute,
                 "Unmute left line input channel",
                 "",
                 { SL_CLI_ARG_END, });

static const sl_cli_command_entry_t cmdtable_lline[] = {
  { "vol", &sli_cmd_lline_vol, false, },
  { "mute", &sli_cmd_lline_mute, false, },
  { "unmute", &sli_cmd_lline_unmute, false, },
  { "power", &sli_cmd_lline_power, false, },
  { NULL, NULL, false, },
};

static const sl_cli_command_info_t sli_cmd_lline =
  SL_CLI_COMMAND_GROUP(&cmdtable_lline,
                       "Left line input-related commands");

static const sl_cli_command_info_t sli_cmd_rline_power_on =
  SL_CLI_COMMAND(cmd_rline_power_on,
                 "Turn right line input channel on",
                 "",
                 { SL_CLI_ARG_END, });

static const sl_cli_command_info_t sli_cmd_rline_power_off =
  SL_CLI_COMMAND(cmd_rline_power_off,
                 "Turn right line input channel off",
                 "",
                 { SL_CLI_ARG_END, });

static const sl_cli_command_entry_t cmdtable_rline_power[] = {
  { "on", &sli_cmd_rline_power_on, false, },
  { "off", &sli_cmd_rline_power_off, false, },
  { NULL, NULL, false, },
};

static const sl_cli_command_info_t sli_cmd_rline_power =
  SL_CLI_COMMAND_GROUP(&cmdtable_rline_power,
                       "Right line input power-related commands");

static const sl_cli_command_info_t sli_cmd_rline_vol_get =
  SL_CLI_COMMAND(cmd_rline_vol_get,
                 "Query right line input volume",
                 "",
                 { SL_CLI_ARG_END, });

static const sl_cli_command_info_t sli_cmd_rline_vol_set =
  SL_CLI_COMMAND(cmd_rline_vol_set,
                 "Set right line input volume",
                 "<cB> - the volume in cB (1/10 dB)",
                 { SL_CLI_ARG_STRING, SL_CLI_ARG_END, });

static const sl_cli_command_entry_t cmdtable_rline_vol[] = {
  { "get", &sli_cmd_rline_vol_get, false, },
  { "set", &sli_cmd_rline_vol_set, false, },
  { NULL, NULL, false, },
};

static const sl_cli_command_info_t sli_cmd_rline_vol =
  SL_CLI_COMMAND_GROUP(&cmdtable_rline_vol,
                       "Right line input volume-related commands");

static const sl_cli_command_info_t sli_cmd_rline_mute =
  SL_CLI_COMMAND(cmd_rline_mute,
                 "Mute right line input channel",
                 "",
                 { SL_CLI_ARG_END, });

static const sl_cli_command_info_t sli_cmd_rline_unmute =
  SL_CLI_COMMAND(cmd_rline_unmute,
                 "Unmute right line input channel",
                 "",
                 { SL_CLI_ARG_END, });

static const sl_cli_command_entry_t cmdtable_rline[] = {
  { "vol", &sli_cmd_rline_vol, false, },
  { "mute", &sli_cmd_rline_mute, false, },
  { "unmute", &sli_cmd_rline_unmute, false, },
  { "power", &sli_cmd_rline_power, false, },
  { NULL, NULL, false, },
};

static const sl_cli_command_info_t sli_cmd_rline =
  SL_CLI_COMMAND_GROUP(&cmdtable_rline,
                       "Right line input-related commands");

static const sl_cli_command_info_t sli_cmd_codec_info =
  SL_CLI_COMMAND(cmd_codec_info,
                 "Query codec information",
                 "",
                 { SL_CLI_ARG_END, });

static const sl_cli_command_entry_t cmdtable_codec[] = {
  { "info", &sli_cmd_codec_info, false, },
  { NULL, NULL, false, },
};

static const sl_cli_command_info_t sli_cmd_codec =
  SL_CLI_COMMAND_GROUP(&cmdtable_codec,
                       "Right line input-related commands");

static const sl_cli_command_entry_t cmdtable[] = {
  { "master", &sli_cmd_master, false, },
  { "dac", &sli_cmd_dac, false, },
  { "codec", &sli_cmd_codec, false, },
  { NULL, NULL, false, },
};

static sl_cli_command_group_t cmdgroup = {
  { NULL },
  false,
  cmdtable,
};

static const sl_cli_command_entry_t adc_cmdtable[] = {
  { "adc", &sli_cmd_adc, false, },
  { "ladc", &sli_cmd_ladc, false, },
  { "radc", &sli_cmd_radc, false, },
  { NULL, NULL, false, },
};

static sl_cli_command_group_t adc_cmdgroup = {
  { NULL },
  false,
  adc_cmdtable,
};

static const sl_cli_command_entry_t adc_src_cmdtable[] = {
  { "adc", &sli_cmd_adc_with_src, false, },
  { "ladc", &sli_cmd_ladc_with_src, false, },
  { "radc", &sli_cmd_radc_with_src, false, },
  { NULL, NULL, false, },
};

static sl_cli_command_group_t adc_src_cmdgroup = {
  { NULL },
  false,
  adc_src_cmdtable,
};

static const sl_cli_command_entry_t mic_cmdtable[] = {
  { "lmic", &sli_cmd_lmic, false, },
  { "rmic", &sli_cmd_rmic, false, },
  { NULL, NULL, false, },
};

static sl_cli_command_group_t mic_cmdgroup = {
  { NULL },
  false,
  mic_cmdtable,
};

static const sl_cli_command_entry_t line_cmdtable[] = {
  { "line", &sli_cmd_line, false, },
  { "lline", &sli_cmd_lline, false, },
  { "rline", &sli_cmd_rline, false, },
  { NULL, NULL, false, },
};

static sl_cli_command_group_t line_cmdgroup = {
  { NULL },
  false,
  line_cmdtable,
};

static const sl_cli_command_info_t sli_cmd_secondary_vol_get =
  SL_CLI_COMMAND(cmd_secondary_vol_get,
                 "Query secondary volume",
                 "",
                 { SL_CLI_ARG_END, });

static const sl_cli_command_info_t sli_cmd_secondary_vol_set =
  SL_CLI_COMMAND(cmd_secondary_vol_set,
                 "Set secondary volume for both channels",
                 "<left/same cB> - volume in cB (1/10 dB)" SL_CLI_UNIT_SEPARATOR
                 "[<right cB>] - volume in cB (1/10 dB)",
                 { SL_CLI_ARG_STRINGOPT, SL_CLI_ARG_END, });

static const sl_cli_command_info_t sli_cmd_secondary_mute =
  SL_CLI_COMMAND(cmd_secondary_mute,
                 "Control the mute state of the secondary channels",
                 "<left/same state> - on|off" SL_CLI_UNIT_SEPARATOR
                 "[<right state>] - on|off",
                 { SL_CLI_ARG_STRINGOPT, SL_CLI_ARG_END, });

static const sl_cli_command_entry_t cmdtable_secondary_vol[] = {
  { "get", &sli_cmd_secondary_vol_get, false, },
  { "set", &sli_cmd_secondary_vol_set, false, },
  { NULL, NULL, false, },
};

static const sl_cli_command_info_t sli_cmd_secondary_vol =
  SL_CLI_COMMAND_GROUP(&cmdtable_secondary_vol,
                       "Secondary volume-related commands");

static const sl_cli_command_entry_t cmdtable_secondary[] = {
  { "vol", &sli_cmd_secondary_vol, false, },
  { "mute", &sli_cmd_secondary_mute, false, },
  { NULL, NULL, false, },
};

static const sl_cli_command_info_t sli_cmd_secondary =
  SL_CLI_COMMAND_GROUP(&cmdtable_secondary,
                       "Secondary-related commands");

static const sl_cli_command_entry_t secondary_cmdtable[] = {
  { "secondary", &sli_cmd_secondary, false, },
  { NULL, NULL, false, },
};

static sl_cli_command_group_t secondary_cmdgroup = {
  { NULL },
  false,
  secondary_cmdtable,
};

void i2scodec_cli_init(void)
{
  uint32_t capabilities;

  if (i2scodec_cli_inited) {
    return;
  }

  sl_cli_command_add_command_group(sl_cli_inst_handle, &cmdgroup);

  i2scodec_get_capabilities(&capabilities);

  if (capabilities & I2SCODEC_CAP_HAS_ADC_INPUT) {
    if (capabilities & I2SCODEC_CAP_HAS_SOURCE_MIXER) {
      sl_cli_command_add_command_group(sl_cli_inst_handle, &adc_src_cmdgroup);
    } else {
      sl_cli_command_add_command_group(sl_cli_inst_handle, &adc_cmdgroup);
    }
  }

  if (capabilities & (I2SCODEC_CAP_HAS_SOURCE_ANALOG_MIC | I2SCODEC_CAP_HAS_SOURCE_DIGITAL_MIC)) {
    sl_cli_command_add_command_group(sl_cli_inst_handle, &mic_cmdgroup);
  }

  if (capabilities & I2SCODEC_CAP_HAS_SOURCE_LINE_IN) {
    sl_cli_command_add_command_group(sl_cli_inst_handle, &line_cmdgroup);
  }

  if (capabilities & I2SCODEC_CAP_HAS_SECONDARY_OUTPUT) {
    sl_cli_command_add_command_group(sl_cli_inst_handle, &secondary_cmdgroup);
  }

  i2scodec_cli_inited = true;
}

void i2scodec_cli_deinit(void)
{
  uint32_t capabilities;

  if (!i2scodec_cli_inited) {
    return;
  }

  i2scodec_get_capabilities(&capabilities);

  if (capabilities & I2SCODEC_CAP_HAS_SECONDARY_OUTPUT) {
    sl_cli_command_remove_command_group(sl_cli_inst_handle, &secondary_cmdgroup);
  }

  if (capabilities & I2SCODEC_CAP_HAS_SOURCE_LINE_IN) {
    sl_cli_command_remove_command_group(sl_cli_inst_handle, &line_cmdgroup);
  }

  if (capabilities & (I2SCODEC_CAP_HAS_SOURCE_ANALOG_MIC | I2SCODEC_CAP_HAS_SOURCE_DIGITAL_MIC)) {
    sl_cli_command_remove_command_group(sl_cli_inst_handle, &mic_cmdgroup);
  }

  if (capabilities & I2SCODEC_CAP_HAS_ADC_INPUT) {
    if (capabilities & I2SCODEC_CAP_HAS_SOURCE_MIXER) {
      sl_cli_command_remove_command_group(sl_cli_inst_handle, &adc_src_cmdgroup);
    } else {
      sl_cli_command_remove_command_group(sl_cli_inst_handle, &adc_cmdgroup);
    }
  }

  sl_cli_command_remove_command_group(sl_cli_inst_handle, &cmdgroup);

  i2scodec_cli_inited = false;
}

#else

void i2scodec_cli_init(void)
{
  // no-op
}

void i2scodec_cli_deinit(void)
{
  // no-op
}

#endif

#endif
