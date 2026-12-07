/***************************************************************************//**
 * @file common.c
 * @brief Common functions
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

#include "common_tools.h"
#include "radio.h"

#include <sl_compiler.h>
#include <sl_status.h>
#include <sl_clock_manager.h>
#include <sl_device_peripheral.h>
#include <sl_hal_eusart.h>
#include <sl_iostream.h>
#include <sl_iostream_handles.h>
#include <sl_iostream_eusart_vcom_config.h>
#include <sl_iostream_uart.h>

#include <dmadrv.h>

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

bool common_stop = false;

void dummy_radio_packet_sent(slsr_radio_result_t result, slsr_pkbuff_t *buf)
{
  (void)result;

  if (buf) {
    slsr_pkbuff_release(buf);
  }
}

void dummy_radio_packet_received(slsr_radio_result_t result, slsr_pkbuff_t *buf)
{
  (void)result;

  if (buf) {
    slsr_pkbuff_release(buf);
  }
}

void (*real_radio_packet_sent)(slsr_radio_result_t result, slsr_pkbuff_t *buf) = dummy_radio_packet_sent;
void (*real_radio_packet_received)(slsr_radio_result_t result, slsr_pkbuff_t *buf) = dummy_radio_packet_received;

void slsr_packet_sent(slsr_radio_result_t result, slsr_pkbuff_t *buf)
{
  real_radio_packet_sent(result, buf);
}

void slsr_packet_received(slsr_radio_result_t result, slsr_pkbuff_t *buf)
{
  real_radio_packet_received(result, buf);
}

void common_pause_console(void)
{
  const sl_iostream_uart_context_t *context;

  context = sl_iostream_recommended_console_stream->context;

  if (DMADRV_PauseTransfer(context->rx_dma.channel) != ECODE_EMDRV_DMADRV_OK) {
    printf("Failed to pause the console\n");
  }

  while ((SL_IOSTREAM_EUSART_VCOM_PERIPHERAL->STATUS & EUSART_STATUS_RXFL) != 0) {
    uint32_t ch;

    ch = SL_IOSTREAM_EUSART_VCOM_PERIPHERAL->RXDATA;
    (void)ch;
  }
}

void common_resume_console(void)
{
  const sl_iostream_uart_context_t *context;

  context = sl_iostream_recommended_console_stream->context;

  while ((SL_IOSTREAM_EUSART_VCOM_PERIPHERAL->STATUS & EUSART_STATUS_RXFL) != 0) {
    uint32_t ch;

    ch = SL_IOSTREAM_EUSART_VCOM_PERIPHERAL->RXDATA;
    (void)ch;
  }

  if (DMADRV_ResumeTransfer(context->rx_dma.channel) != ECODE_EMDRV_DMADRV_OK) {
    printf("Failed to resume the console\n");
  }
}

bool common_console_inactive(void)
{
  return (!common_stop && ((SL_IOSTREAM_EUSART_VCOM_PERIPHERAL->STATUS & EUSART_STATUS_RXFL) == 0));
}
