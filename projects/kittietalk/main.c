/***************************************************************************//**
 * @file main.c
 * @brief Main application logic
 *******************************************************************************
 * # License
 * <b>Copyright 2018 Silicon Laboratories Inc. www.silabs.com</b>
 *******************************************************************************
 *
 * SPDX-License-Identifier: Zlib
 *
 * The licensor of this software is Silicon Laboratories Inc.
 *
 * This software is provided 'as-is', without any express or implied
 * warranty. In no event will the authors be held liable for any damages
 * arising from the use of this software.
 *
 * Permission is granted to anyone to use this software for any purpose,
 * including commercial applications, and to alter it and redistribute it
 * freely, subject to the following restrictions:
 *
 * 1. The origin of this software must not be misrepresented; you must not
 *    claim that you wrote the original software. If you use this software
 *    in a product, an acknowledgment in the product documentation would be
 *    appreciated but is not required.
 * 2. Altered source versions must be plainly marked as such, and must not be
 *    misrepresented as being the original software.
 * 3. This notice may not be removed or altered from any source distribution.
 *
 ******************************************************************************/

// -----------------------------------------------------------------------------
//                                   Includes
// -----------------------------------------------------------------------------

#include "board_config.h"

#include "audiobuf.h"
#include "i2s.h"
#include "i2scodec.h"
#include "radio.h"
#include "phy.h"

#include "pushtotalk.h"
#include "volume_control.h"
#include "volume_buttons.h"
#include "power_control.h"
#include "btn.h"
#include "channel_control.h"
#include "disp.h"
#include "bkl.h"

#include "i2scodec_cli.h"
#include "atest.h"
#include "rec.h"
#include "loopback.h"
#include "audio_tone.h"
#include "mod_player.h"
#include "bcast_transmitter.h"
#include "radio_cli.h"
#include "bcast_cli.h"
#include "disp_cli.h"
#include "UI/sequencer.h"
#include "level_test.h"

#include <em_chip.h>
#include <em_emu.h>

#if defined(SL_COMPONENT_CATALOG_PRESENT)
#include "sl_component_catalog.h"
#endif

#include <sl_interrupt_manager.h>
#include <sl_clock_manager.h>
#include <sl_memory_manager.h>

#include <sl_gpio.h>
#include <sl_hal_gpio.h>

#if defined(SL_CATALOG_DEVICE_INIT_DCDC_PRESENT)
#include <sl_device_init_dcdc.h>
#endif

#if defined(SL_CATALOG_DEVICE_INIT_LFXO_PRESENT)
#include <sl_device_init_lfxo.h>
#endif

#if defined(SL_CATALOG_DEVICE_INIT_LFRCO_PRESENT)
#include <sl_device_init_lfrco.h>
#endif

#if defined(SL_CATALOG_DEVICE_INIT_HFXO_PRESENT)
#include <sl_device_init_hfxo.h>
#endif

#if defined(SL_CATALOG_DEVICE_INIT_CLOCKS_PRESENT)
#include <sl_device_init_clocks.h>
#endif

#if defined(SL_CATALOG_DEVICE_INIT_RFFPLL_PRESENT)
#include <sl_device_init_rffpll.h>
#endif

#if defined(SL_CATALOG_DEVICE_INIT_DPLL_PRESENT)
#include <sl_device_init_dpll.h>
#endif

#if defined(SL_CATALOG_CLOCK_MANAGER_PRESENT)
#include <sl_clock_manager_init.h>
#endif

#if defined(SL_CATALOG_DEVICE_INIT_EMU_PRESENT)
#include <sl_device_init_emu.h>
#include <sl_device_init_emu_config.h>
#endif

#if defined(SL_CATALOG_SLEEPTIMER_PRESENT)
#include <sl_sleeptimer.h>
#endif

#if defined(SL_CATALOG_POWER_MANAGER_PRESENT)
#include <sl_power_manager.h>
#endif

#include <sl_mpu.h>

#include <sl_i2cspm_instances.h>

#include <sl_iostream_init_eusart_instances.h>
#include <sl_iostream_handles.h>
#include <sl_iostream_stdlib_config.h>

#include <sl_cli_instances.h>

#include <sl_rail_util_compatible_pa.h>

#include <psa/crypto.h>

#include "pin_config.h"

// -----------------------------------------------------------------------------
//                              Macros and Typedefs
// -----------------------------------------------------------------------------

#define ARRAY_SIZE(x) (sizeof(x) / sizeof((x)[0]))

#define _GPIO_EM4WUIEN_MASK         (_GPIO_IEN_EM4WUIEN0_MASK | _GPIO_IEN_EM4WUIEN1_MASK | _GPIO_IEN_EM4WUIEN2_MASK | _GPIO_IEN_EM4WUIEN3_MASK   \
                                     | _GPIO_IEN_EM4WUIEN4_MASK | _GPIO_IEN_EM4WUIEN5_MASK | _GPIO_IEN_EM4WUIEN6_MASK | _GPIO_IEN_EM4WUIEN7_MASK \
                                     | _GPIO_IEN_EM4WUIEN8_MASK | _GPIO_IEN_EM4WUIEN9_MASK | _GPIO_IEN_EM4WUIEN10_MASK | _GPIO_IEN_EM4WUIEN11_MASK)

// -----------------------------------------------------------------------------
//                          Static Function Declarations
// -----------------------------------------------------------------------------

// -----------------------------------------------------------------------------
//                                Global Variables
// -----------------------------------------------------------------------------

volatile unsigned int records = 0;
volatile unsigned int refills = 0;

// -----------------------------------------------------------------------------
//                                Static Variables
// -----------------------------------------------------------------------------

// -----------------------------------------------------------------------------
//                          Public Function Definitions
// -----------------------------------------------------------------------------
/******************************************************************************
 * Main function
 *****************************************************************************/
int main(void)
{
  CHIP_Init();
  sl_interrupt_manager_init();

  sl_clock_manager_enable_bus_clock(SL_BUS_CLOCK_GPIO);
  sl_clock_manager_enable_bus_clock(SL_BUS_CLOCK_PRS);

#if defined(SL_CATALOG_DEVICE_INIT_EMU_PRESENT) && (SL_DEVICE_INIT_EMU_EM4_PIN_RETENTION_MODE == emuPinRetentionLatch)
  // TODO: Identify and save the wakeup source before unlatching the pin retention
  EMU_UnlatchPinRetention();
#endif

#if defined(SL_CATALOG_DEVICE_INIT_DCDC_PRESENT)
  sl_device_init_dcdc();

  // DCDC_E302 – DCDC Interrupts Block EM2/3 Entry or Cause Unexpected Wake-up
  sl_interrupt_manager_disable_irq(DCDC_IRQn);

  // assume enough time has passed, clear DC-DC and EMU interrupt flags
  // for detecting changes
  DCDC->IF_CLR = _DCDC_IF_MASK;
  EMU->IF_CLR = _EMU_IF_MASK;
  sl_interrupt_manager_clear_irq_pending(DCDC_IRQn);
#endif

  // Seems like once any EM4WU is enabled, it remains enabled until a power cycle.
  // Clear all EM4-related registers and bits to start with a clean state.
  GPIO->EM4WUEN_CLR = _GPIO_EM4WUEN_MASK;
  GPIO->EM4WUPOL_CLR = _GPIO_EM4WUPOL_MASK;
  GPIO->IEN_CLR = _GPIO_EM4WUIEN_MASK;
  GPIO->IF_CLR = _GPIO_EM4WUIEN_MASK;

  sl_clock_manager_runtime_init();
#if defined(SL_CATALOG_DEVICE_INIT_LFXO_PRESENT)
  sl_device_init_lfxo();
#endif
#if defined(SL_CATALOG_DEVICE_INIT_LFRCO_PRESENT)
  sl_device_init_lfrco();
#endif
#if defined(SL_CATALOG_DEVICE_INIT_HFXO_PRESENT)
  sl_device_init_hfxo();
#endif
#if defined(SL_CATALOG_DEVICE_INIT_DPLL_PRESENT)
  sl_device_init_dpll();
#endif
#if defined(SL_CATALOG_DEVICE_INIT_CLOCKS_PRESENT)
  sl_device_init_clocks();
#endif
#if defined(SL_CATALOG_DEVICE_INIT_RFFPLL_PRESENT)
  sl_device_init_rffpll();
#endif
#if defined(SL_CATALOG_CLOCK_MANAGER_PRESENT)
  sl_clock_manager_init();
#endif
#if defined(SL_CATALOG_DEVICE_INIT_EMU_PRESENT)
  sl_device_init_emu();
#endif
#if defined(SL_CATALOG_SLEEPTIMER_PRESENT)
  sl_sleeptimer_init();
#endif
#if defined(SL_CATALOG_POWER_MANAGER_PRESENT)
  sl_power_manager_init();
#endif

  sl_gpio_init();

  sl_hal_gpio_disable_interrupts(_GPIO_IF_MASK);
  sl_hal_gpio_clear_interrupts(_GPIO_IF_MASK);
  GPIO->DBGROUTEPEN_CLR = GPIO_DBGROUTEPEN_TDIPEN | GPIO_DBGROUTEPEN_TDOPEN;
  GPIO->TRACEROUTEPEN_CLR = GPIO_TRACEROUTEPEN_SWVPEN;

  sl_clock_manager_enable_bus_clock(SL_BUS_CLOCK_ICACHE0);
  BUS_RegBitWrite(&ICACHE0->CTRL, _ICACHE_CTRL_CACHEDIS_SHIFT, 0);
  BUS_RegMaskedWrite(&ICACHE0->LPMODE, _ICACHE_LPMODE_LPLEVEL_MASK, ICACHE_LPMODE_LPLEVEL_ADVANCED);
  sl_clock_manager_disable_bus_clock(SL_BUS_CLOCK_ICACHE0);

  sl_mpu_disable_execute_from_ram();

  sl_iostream_eusart_init_instances();
  sl_iostream_set_console_instance();
  sl_iostream_stdlib_disable_buffering();

  sl_iostream_set_console_instance();
  sl_iostream_stdlib_disable_buffering();
  sl_cli_instances_init();

  if (!btn_init() || !power_control_init()) {
    for (;; ) {
      // It is not safe to continue, so just deadlock
    }
  }

  // Initial power state check to wait for powering on.
  // WARNING: Do not put critical code above this call,
  // as the power might be lost any time when the button
  // was not held long enough, leading to potential data
  // corruption.
  #if !BOARD_MODE_TONE_TRANSMITTER
  power_state_wait_power_on();
#endif

  sl_memory_init();
  psa_crypto_init();

  disp_init();
  bkl_init();

#if !BOARD_MODE_CLI
  sequencer_init();
  channel_control_set_update_hook(sequencer_set_channel);
#endif
  disp_set_brightness(DISP_DEFAULT_BRIGHTNESS);

  sl_i2cspm_init_instances();
  sl_rail_util_pa_init();
  slsr_radio_init();
  slsr_set_tx_power(200);
  phy_init();

  audiobuf_init();
  i2s_init();

  i2scodec_set_dac_volume(0);
  i2scodec_set_dac_mute(false);
  i2scodec_set_master_volume(0, 0);
  i2scodec_set_master_mute(false, false);
  volume_buttons_init();

  radio_cli_init();
  i2scodec_cli_init();
  atest_cli_init();
  rec_cli_init();
  loopback_cli_init();
  tone_cli_init();
  // mod_player_cli_init();
  bcast_cli_init();
  ltest_cli_init();

  disp_cli_init();

#if BOARD_MODE_TONE_TRANSMITTER
  tone_transmitter_start();
#else
  pushtotalk_init();
#endif

  for (;; ) {
#if !BOARD_MODE_TONE_TRANSMITTER
    power_state_check();
#endif

#if BOARD_MODE_CLI
    sl_cli_instances_tick();
#elif BOARD_MODE_TONE_TRANSMITTER
    tone_transmitter_process();
#else
    pushtotalk_process();
    sequencer_step();
#endif
    channel_control_service();
    volume_control_check_adjustment();
  }
}

// -----------------------------------------------------------------------------
//                          Static Function Definitions
// -----------------------------------------------------------------------------
