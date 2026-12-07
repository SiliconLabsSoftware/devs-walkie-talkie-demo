/***************************************************************************//**
 * @file sine_table.h
 * @brief Sine lookup table shared by audio tone generators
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

#ifndef SINE_TABLE_H_
#define SINE_TABLE_H_

#include <stdint.h>

/***************************************************************************//**
 * @brief Number of samples in the shared sine lookup table.
 *
 * The table stores one full waveform period and is reused by the tone
 * generation helpers in the common audio test code.
 ******************************************************************************/
#define SINE_TABLE_SIZE                     48U

/***************************************************************************//**
 * @brief One full-period sine lookup table in signed 16-bit PCM units.
 ******************************************************************************/
extern const int16_t sine_table[SINE_TABLE_SIZE];

#endif
