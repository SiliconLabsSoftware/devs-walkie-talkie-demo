/***************************************************************************//**
 * @file phy.h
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

#ifndef PHY__H
#define PHY__H

#include "radio.h"

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/***************************************************************************//**
 * @addtogroup phy_definitions PHY Definitions
 * @{
 ******************************************************************************/

/**
 * @brief PHY family classification used by the application.
 */
typedef enum phy_type {
  PHY_TYPE_LEGACY, ///< Legacy style proprietary PHYs.
  PHY_TYPE_OFDM,   ///< SUN-OFDM style PHYs.
} phy_type_t;

/***************************************************************************//**
 * @brief Description of one selectable PHY profile.
 ******************************************************************************/
typedef struct phy_info {
  const char *name;           /**< Human-readable PHY name shown to users. */
  unsigned int channels;      /**< Number of relative channels exposed by this PHY. */
  unsigned int channel_spacing; /**< Channel spacing in Hz. */
  unsigned int data_rate;     /**< Nominal air data rate in bit/s. */
  unsigned int base_channel;  /**< Absolute channel number used as the relative channel zero point. */
  unsigned int base_freq;     /**< Center frequency of `base_channel`, in Hz. */
  unsigned int phy_id;        /**< Radio-stack PHY identifier used by the low-level radio driver. */
  phy_type_t phy_type;        /**< High-level PHY family classification. */
  bool fec;                   /**< `true` when the PHY profile includes forward error correction. */
  unsigned int mcs;           /**< OFDM modulation and coding scheme index, when applicable. */
  unsigned int scrambler;     /**< OFDM scrambler selection, when applicable. */
} phy_info_t;

/***************************************************************************//**
 * @brief Initialize PHY handling.
 *
 * Selects the default PHY profile.
 ******************************************************************************/
void phy_init(void);

/***************************************************************************//**
 * @brief Deinitialize PHY handling.
 ******************************************************************************/
void phy_deinit(void);

/***************************************************************************//**
 * @brief Return the number of supported PHY profiles.
 *
 * @return Number of valid PHY indices.
 ******************************************************************************/
unsigned int phy_get_count(void);

/***************************************************************************//**
 * @brief Return a PHY descriptor by index.
 *
 * @param[in] idx Index of the PHY profile to query.
 *
 * @return Pointer to the descriptor for `idx`, or `NULL` if the index is
 *         invalid.
 ******************************************************************************/
const phy_info_t *phy_get_info(unsigned int idx);

/***************************************************************************//**
 * @brief Return the currently selected PHY profile.
 *
 * @return Pointer to the active PHY descriptor, or `NULL` when no PHY has been
 *         selected yet.
 ******************************************************************************/
const phy_info_t *phy_get_current(void);

/***************************************************************************//**
 * @brief Return the relative channel currently applied to the radio.
 *
 * @return Zero-based channel index within the active PHY.
 ******************************************************************************/
unsigned int phy_get_channel(void);

/***************************************************************************//**
 * @brief Apply a relative channel within the active PHY.
 *
 * @param[in] channel Zero-based channel index within the active PHY.
 *
 * @return `true` when the radio accepted the channel, otherwise `false`.
 ******************************************************************************/
bool phy_set_channel(unsigned int channel);

/***************************************************************************//**
 * @brief Select a PHY profile by index.
 *
 * @param[in] idx Index of the PHY profile to select.
 *
 * @return `true` on success, `false` if index is invalid or radio channel
 *         selection failed.
 ******************************************************************************/
bool phy_set_current(unsigned int idx);

/** @} (end addtogroup phy_definitions) */

#ifdef __cplusplus
}
#endif

#endif
