/***************************************************************************//**
 * @file phy.c
 * @brief PHY handling
 *******************************************************************************
 * # License
 * <b>Copyright 2024 Silicon Laboratories Inc. www.silabs.com</b>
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

#include "phy.h"

#include "phy_table.h"
#include "system.h"
#include "common_tools.h"
#include "channel_control.h"
#include "radio.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

static phy_id_t current_phy = PHY_ID_COUNT;
static atomic_uint current_channel = ATOMIC_VAR_INIT(0U);

static bool phy_apply_channel(const phy_info_t *phy, unsigned int channel)
{
  unsigned int radio_channel;

  if (!phy || channel >= phy->channels || phy->base_channel > (UINT16_MAX - channel)) {
    return false;
  }

  radio_channel = phy->base_channel + channel;

  return slsr_set_channel((uint8_t)phy->phy_id, (uint16_t)radio_channel)
         == SLSR_RADIO_SUCCESS;
}

unsigned int phy_get_count(void)
{
  return PHY_ID_COUNT;
}

const phy_info_t *phy_get_info(unsigned int idx)
{
  return (idx < PHY_ID_COUNT) ? &phy_table[idx] : NULL;
}

const phy_info_t *phy_get_current(void)
{
  return (current_phy < PHY_ID_COUNT) ? &phy_table[current_phy] : NULL;
}

unsigned int phy_get_channel(void)
{
  return __atomic_load(&current_channel, memory_order_acquire);
}

bool phy_set_channel(unsigned int channel)
{
  const phy_info_t *phy = phy_get_current();

  if (!phy_apply_channel(phy, channel)) {
    return false;
  }

  __atomic_store(&current_channel, channel, memory_order_release);

  channel_control_channel_applied(channel);

  return true;
}

bool phy_set_current(unsigned int idx)
{
  if (idx < PHY_ID_COUNT) {
    const phy_info_t *phy = &phy_table[idx];

    if (phy_apply_channel(phy, 0U)) {
      __atomic_store(&current_channel, 0U, memory_order_release);
      current_phy = (phy_id_t)idx;

      channel_control_reset(phy->channels);

      return true;
    }
  }

  return false;
}

void phy_init(void)
{
  if (!phy_set_current(PHY_ID_DEFAULT)) {
    printf("Failed to select the default PHY\n");
  }
}

void phy_deinit(void)
{
}
