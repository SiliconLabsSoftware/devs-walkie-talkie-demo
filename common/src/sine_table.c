/***************************************************************************//**
 * @file sine_table.c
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

#include "sine_table.h"

const int16_t sine_table[SINE_TABLE_SIZE] = {
  +0, +4277, +8481, +12539, +16383, +19947, +23170, +25996, +28377, +30273,
  +31650, +32487, +32767, +32487, +31650, +30273, +28377, +25996, +23170, +19947,
  +16383, +12539, +8481, +4277, +0, -4277, -8481, -12539, -16383, -19947,
  -23170, -25996, -28377, -30273, -31650, -32487, -32767, -32487, -31650, -30273,
  -28377, -25996, -23170, -19947, -16384, -12539, -8481, -4277,
};
