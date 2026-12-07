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
#include "channel_control.h"

#include "i2scodec_cli.h"
#include "atest.h"
#include "rec.h"
#include "loopback.h"
#include "opustest.h"
#include "codec_loopback.h"
#include "audio_tone.h"
#include "mod_player.h"
#include "bcast_transmitter.h"
#include "radio_cli.h"
#include "bcast_cli.h"
#include "bench.h"
#include "level_test.h"

#include <em_chip.h>
#include <em_emu.h>

#if defined(SL_COMPONENT_CATALOG_PRESENT)
#include "sl_component_catalog.h"
#endif

#include <sl_interrupt_manager.h>
#include <sl_clock_manager.h>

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

#include "pin_config.h"

// -----------------------------------------------------------------------------
//                              Macros and Typedefs
// -----------------------------------------------------------------------------

#define HFXO_DIVIDER              30U

#define ARRAY_SIZE(x) (sizeof(x) / sizeof((x)[0]))

#define _GPIO_EM4WUIEN_MASK         (_GPIO_IEN_EM4WUIEN0_MASK | _GPIO_IEN_EM4WUIEN1_MASK | _GPIO_IEN_EM4WUIEN2_MASK | _GPIO_IEN_EM4WUIEN3_MASK   \
                                     | _GPIO_IEN_EM4WUIEN4_MASK | _GPIO_IEN_EM4WUIEN5_MASK | _GPIO_IEN_EM4WUIEN6_MASK | _GPIO_IEN_EM4WUIEN7_MASK \
                                     | _GPIO_IEN_EM4WUIEN8_MASK | _GPIO_IEN_EM4WUIEN9_MASK | _GPIO_IEN_EM4WUIEN10_MASK | _GPIO_IEN_EM4WUIEN11_MASK)

// #define HFXO_OUTPUT               SL_CLOCK_MANAGER_EXPORT_CLOCK_OUTPUT_SELECT_2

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

static const sl_gpio_t gpio_enable_display = {
  .port = ENABLE_DISPLAY_PORT,
  .pin = ENABLE_DISPLAY_PIN,
};

static const sl_gpio_t gpio_enable_vcom = {
  .port = ENABLE_VCOM_PORT,
  .pin = ENABLE_VCOM_PIN,
};

#if defined(CMU_CLKOUT2_PORT) && defined(CMU_CLKOUT2_PIN)
static const sl_gpio_t gpio_clkout = {
  .port = CMU_CLKOUT2_PORT,
  .pin = CMU_CLKOUT2_PIN,
};
#endif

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

#if defined(ENABLE_DISPLAY_PORT) && defined(ENABLE_DISPLAY_PIN)
  sl_hal_gpio_set_pin_mode(&gpio_enable_display, SL_GPIO_MODE_PUSH_PULL, false);
#endif

#if defined(ENABLE_VCOM_PORT) && defined(ENABLE_VCOM_PIN)
  sl_hal_gpio_set_pin_mode(&gpio_enable_vcom, SL_GPIO_MODE_PUSH_PULL, true);
#endif

  sl_iostream_eusart_init_instances();
  sl_iostream_set_console_instance();
  sl_iostream_stdlib_disable_buffering();

  sl_iostream_set_console_instance();
  sl_iostream_stdlib_disable_buffering();
  sl_cli_instances_init();

#if defined(CMU_CLKOUT2_PORT) && defined(CMU_CLKOUT2_PIN) && defined(HFXO_OUTPUT)
  sl_clock_manager_set_gpio_clock_output(SL_CLOCK_MANAGER_EXPORT_CLOCK_SOURCE_HFEXPCLK,
                                         HFXO_OUTPUT, HFXO_DIVIDER,
                                         gpio_clkout.port, gpio_clkout.pin);
  for (;; ) {
    ;
  }
#endif

  sl_i2cspm_init_instances();
  sl_rail_util_pa_init();
  slsr_radio_init();
  slsr_set_tx_power(100);
  phy_init();

  audiobuf_init();
  i2s_init();

  i2scodec_set_dac_volume(0);
  i2scodec_set_dac_mute(false);
  i2scodec_set_master_volume(0, 0);
  i2scodec_set_master_mute(false, false);
  i2scodec_set_mixer_source(CODEC_SOURCE_DIGITAL_MIC, CODEC_SOURCE_DISABLED);

  volume_control_init();

  radio_cli_init();
  i2scodec_cli_init();
  atest_cli_init();
  rec_cli_init();
  loopback_cli_init();
  opustest_cli_init();
  codec_loopback_cli_init();
  tone_cli_init();
  mod_player_cli_init();
  bcast_cli_init();
  bench_cli_init();
  ltest_cli_init();

  pushtotalk_init();

  for (;; ) {
    sl_cli_instances_tick();
    channel_control_service();
    volume_control_check_adjustment();
  }
}

// -----------------------------------------------------------------------------
//                          Static Function Definitions
// -----------------------------------------------------------------------------
