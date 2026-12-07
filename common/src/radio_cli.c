/***************************************************************************//**
 * @file radio_cli.c
 * @brief Command-line interface for radio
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

#include "radio_cli.h"

#if defined(SL_CATALOG_CLI_PRESENT) && BOARD_MODE_CLI

#include "channel_control.h"
#include "common_tools.h"
#include "phy.h"
#include "radio.h"
#include "system.h"

#include <sl_cli_handles.h>
#include <sl_cli_config.h>

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

static bool radio_cli_inited = false;

static void cmd_idle(sl_cli_command_arg_t *arguments)
{
  (void)arguments;

  slsr_radio_reset();
}

static void cmd_txpw_get(sl_cli_command_arg_t *arguments)
{
  (void)arguments;
  unsigned int pa_count = 4;
  slsr_pa_info_t pa_info[pa_count];
  slsr_radio_result_t result;
  int power_cBm = TX_POWER_cBm_INVALID;
  char power_sign;
  int abs_power;

  result = slsr_tx_power_limits(&pa_count, pa_info);
  if (result != SLSR_RADIO_SUCCESS) {
    printf("Failed to get the PA info\n");

    return;
  }

  for (unsigned int i = 0; i < pa_count; i++) {
    printf("The %s PA supports %+d .. %+d cBm\n",
           slsr_pa_names[pa_info[i].pa_type],
           pa_info[i].min_power,
           pa_info[i].max_power);
  }

  result = slsr_get_tx_power(&power_cBm);
  if (result != SLSR_RADIO_SUCCESS) {
    printf("Failed to get the current power\n");

    return;
  }

  abs_power = (power_cBm < 0) ? (-power_cBm) : power_cBm;
  power_sign = (power_cBm < 0) ? '-' : '+';

  printf("The current TX power is %c%d.%d dBm\n",
         power_sign,
         abs_power / TENTH_CONVERSION,
         abs_power % TENTH_CONVERSION);
}

static void cmd_txpw_set_help(void)
{
  printf("Syntax: txpw set <pwr>\n");
  printf("Where the pwr parameter is the TX power to set in cBm (0.1 dBm)\n");

  printf("\n");
}

static void cmd_txpw_set(sl_cli_command_arg_t *arguments)
{
  int count;
  long power_cBm = TX_POWER_cBm_INVALID;
  slsr_radio_result_t result;
  char power_sign;
  long abs_power;
  const char *arg;
  char *endp;

  count = sl_cli_get_argument_count(arguments);
  if (count != 1) {
    printf("Invalid number of arguments!\n");
    cmd_txpw_set_help();

    return;
  }

  arg = sl_cli_get_argument_string(arguments, 0);
  power_cBm = strtol(arg, &endp, 0);

  if (*endp || power_cBm < MIN_TX_POWER_cBm || power_cBm > MAX_TX_POWER_cBm) {
    printf("The TX power is invalid (shall be between -1279 cBm and +200 cBm inclusive)\n");
    cmd_txpw_set_help();

    return;
  }

  abs_power = (power_cBm < 0) ? (-power_cBm) : power_cBm;
  power_sign = (power_cBm < 0) ? '-' : '+';

  printf("Setting TX power to %c%ld.%ld dBm\n",
         power_sign,
         abs_power / TENTH_CONVERSION,
         abs_power % TENTH_CONVERSION);

  slsr_radio_idle(true);

  result = slsr_set_tx_power(power_cBm);
  if (result != SLSR_RADIO_SUCCESS) {
    printf("Failed to set the TX power\n");
  }
}

static void cmd_channel_get(sl_cli_command_arg_t *arguments)
{
  unsigned int channel;

  (void)arguments;
  channel = channel_control_get_channel();

  if (channel_control_has_pending()) {
    printf("The selected channel is %u (pending)\n", channel);
  } else {
    printf("The current channel is %u\n", channel);
  }
}

static void cmd_channel_set_help(void)
{
  const phy_info_t *phy = phy_get_current();

  printf("Syntax: ch set <channel>\n");
  if (phy && phy->channels > 0U) {
    printf("Where channel is a relative channel from 0 to %u inclusive.\n", phy->channels - 1U);
  }

  printf("\n");
}

static void cmd_channel_set(sl_cli_command_arg_t *arguments)
{
  const phy_info_t *phy = phy_get_current();
  const char *arg;
  char *endp;
  long channel;

  if (sl_cli_get_argument_count(arguments) != 1) {
    printf("Invalid number of arguments!\n");
    cmd_channel_set_help();

    return;
  }

  arg = sl_cli_get_argument_string(arguments, 0);
  channel = strtol(arg, &endp, 0);

  if (*endp || channel < 0 || !phy || (unsigned long)channel >= phy->channels) {
    printf("The channel is invalid.\n");
    cmd_channel_set_help();

    return;
  }

  if (!channel_control_set_channel((unsigned int)channel)) {
    printf("Failed to queue the requested channel\n");

    return;
  }

  printf("The selected channel is %u%s\n",
         channel_control_get_channel(),
         channel_control_has_pending() ? " (pending)" : "");
}

static void list_phys(void)
{
  const phy_info_t *current_phy = phy_get_current();
  unsigned int phy_count = phy_get_count();

  printf("The supported PHYs are the following:\n");

  for (unsigned int i = 0; i < phy_count; i++) {
    const phy_info_t *phy = phy_get_info(i);

    if (!phy) {
      continue;
    }

    printf("%c\t%-3u\t%-30s\t%u channels from %u.%03u MHz with a spacing of %u.%03u MHz at a rate of %u kbps\n",
           (phy == current_phy) ? '*' : ' ',
           i,
           phy->name,
           phy->channels,
           phy->base_freq / SI_MEGA,
           (phy->base_freq % SI_MEGA) / SI_KILO,
           phy->channel_spacing / SI_MEGA,
           (phy->channel_spacing % SI_MEGA) / SI_KILO,
           phy->data_rate / SI_KILO);
  }
}

static void cmd_phy_list(sl_cli_command_arg_t *arguments)
{
  (void)arguments;

  list_phys();
  printf("\n");
}

static void cmd_phy_select_help(void)
{
  printf("Syntax: phy sel <PHY>\n");
  printf("Where the PHY parameter is the index of the PHY to use.\n");

  list_phys();
  printf("\n");
}

static void cmd_phy_select(sl_cli_command_arg_t *arguments)
{
  const char *arg;
  const phy_info_t *phy;
  char *endp;
  long phy_idx;

  if (sl_cli_get_argument_count(arguments) != 1) {
    printf("Invalid number of arguments!\n");
    cmd_phy_select_help();

    return;
  }

  arg = sl_cli_get_argument_string(arguments, 0);
  phy_idx = strtol(arg, &endp, 0);
  if (*endp || phy_idx < 0 || (unsigned long)phy_idx >= phy_get_count()) {
    printf("The PHY index is invalid.\n");

    return;
  }

  if (!phy_set_current((unsigned int)phy_idx)) {
    printf("Failed to select the given PHY\n");

    return;
  }

  phy = phy_get_current();
  if (!phy) {
    printf("Failed to query the selected PHY\n");

    return;
  }

  printf("The new PHY is %s (#%ld)\n", phy->name, phy_idx);
}

static const sl_cli_command_info_t sli_cmd_idle =
  SL_CLI_COMMAND(cmd_idle,
                 "Reset the radio",
                 "",
                 { SL_CLI_ARG_END, });

static const sl_cli_command_info_t sli_cmd_txpw_get =
  SL_CLI_COMMAND(cmd_txpw_get,
                 "Get the TX power",
                 "",
                 { SL_CLI_ARG_END, });

static const sl_cli_command_info_t sli_cmd_txpw_set =
  SL_CLI_COMMAND(cmd_txpw_set,
                 "Set the TX power",
                 "<pwr> - the power in cBm (1/10 dBm)",
                 { SL_CLI_ARG_STRING, SL_CLI_ARG_END, });

static const sl_cli_command_entry_t cmdtable_txpw[] = {
  { "get", &sli_cmd_txpw_get, false, },
  { "set", &sli_cmd_txpw_set, false, },
  { NULL, NULL, false, },
};

static const sl_cli_command_info_t sli_cmd_channel_get =
  SL_CLI_COMMAND(cmd_channel_get,
                 "Get the relative channel",
                 "",
                 { SL_CLI_ARG_END, });

static const sl_cli_command_info_t sli_cmd_channel_set =
  SL_CLI_COMMAND(cmd_channel_set,
                 "Set the relative channel",
                 "<channel> - zero-based channel within the current PHY",
                 { SL_CLI_ARG_STRING, SL_CLI_ARG_END, });

static const sl_cli_command_entry_t cmdtable_channel[] = {
  { "get", &sli_cmd_channel_get, false, },
  { "set", &sli_cmd_channel_set, false, },
  { NULL, NULL, false, },
};

static const sl_cli_command_info_t sli_cmd_phy_list =
  SL_CLI_COMMAND(cmd_phy_list,
                 "List the supported PHYs",
                 "",
                 { SL_CLI_ARG_END, });

static const sl_cli_command_info_t sli_cmd_phy_select =
  SL_CLI_COMMAND(cmd_phy_select,
                 "Select the given PHY",
                 "<phy> - index of the PHY to use",
                 { SL_CLI_ARG_STRING, SL_CLI_ARG_END, });

static const sl_cli_command_entry_t cmdtable_phy[] = {
  { "lst", &sli_cmd_phy_list, false, },
  { "sel", &sli_cmd_phy_select, false, },
  { NULL, NULL, false, },
};

static const sl_cli_command_info_t sli_cmd_txpw =
  SL_CLI_COMMAND_GROUP(&cmdtable_txpw,
                       "TX power-related commands");

static const sl_cli_command_info_t sli_cmd_channel =
  SL_CLI_COMMAND_GROUP(&cmdtable_channel,
                       "Channel-related commands");

static const sl_cli_command_info_t sli_cmd_phy =
  SL_CLI_COMMAND_GROUP(&cmdtable_phy,
                       "PHY-related commands");

static const sl_cli_command_entry_t cmdtable[] = {
  { "idle", &sli_cmd_idle, false, },
  { "txpw", &sli_cmd_txpw, false, },
  { "ch", &sli_cmd_channel, false, },
  { "phy", &sli_cmd_phy, false, },
  { NULL, NULL, false, },
};

// NOLINTNEXTLINE(cppcoreguidelines-avoid-non-const-global-variables)
static sl_cli_command_group_t cmdgroup = {
  { NULL },
  false,
  cmdtable,
};

void radio_cli_init(void)
{
  if (radio_cli_inited) {
    return;
  }

  sl_cli_command_add_command_group(sl_cli_inst_handle, &cmdgroup);

  radio_cli_inited = true;
}

void radio_cli_deinit(void)
{
  if (!radio_cli_inited) {
    return;
  }

  sl_cli_command_remove_command_group(sl_cli_inst_handle, &cmdgroup);

  radio_cli_inited = false;
}

#endif
