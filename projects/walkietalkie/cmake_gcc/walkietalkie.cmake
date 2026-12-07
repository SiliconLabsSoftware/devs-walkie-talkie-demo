####################################################################
# Automatically-generated file. Do not edit!                       #
####################################################################

set(SDK_PATH "/Users/pakluba/.silabs/slt/installs/conan/p/simpl1a11563c2e399/p")
set(COPIED_SDK_PATH "simplicity_sdk_2025.12.1")
set(PKG_PATH "/Users/pakluba/.silabs/slt/installs")

add_library(slc OBJECT
    "../${COPIED_SDK_PATH}/devices/platform/Device/SiliconLabs/EFR32FG25/Source/startup_efr32fg25.c"
    "../${COPIED_SDK_PATH}/devices/platform/Device/SiliconLabs/EFR32FG25/Source/system_efr32fg25.c"
    "../${COPIED_SDK_PATH}/platform_common/platform/common/src/sl_assert.c"
    "../${COPIED_SDK_PATH}/platform_common/platform/common/src/sl_slist.c"
    "../${COPIED_SDK_PATH}/platform_common/platform/common/src/sl_string.c"
    "../${COPIED_SDK_PATH}/platform_common/platform/common/src/sl_syscalls.c"
    "../${COPIED_SDK_PATH}/platform_core/hardware/driver/configuration_over_swo/src/sl_cos.c"
    "../${COPIED_SDK_PATH}/platform_core/platform/common/src/sl_core_cortexm.c"
    "../${COPIED_SDK_PATH}/platform_core/platform/driver/button/src/sl_button.c"
    "../${COPIED_SDK_PATH}/platform_core/platform/driver/button/src/sl_simple_button.c"
    "../${COPIED_SDK_PATH}/platform_core/platform/driver/debug/src/sl_debug_swo.c"
    "../${COPIED_SDK_PATH}/platform_core/platform/driver/gpio/src/sl_gpio.c"
    "../${COPIED_SDK_PATH}/platform_core/platform/driver/i2c/src/sl_i2c.c"
    "../${COPIED_SDK_PATH}/platform_core/platform/driver/i2cspm/src/sl_i2cspm.c"
    "../${COPIED_SDK_PATH}/platform_core/platform/emdrv/dmadrv/src/dmadrv.c"
    "../${COPIED_SDK_PATH}/platform_core/platform/emlib/src/em_acmp.c"
    "../${COPIED_SDK_PATH}/platform_core/platform/emlib/src/em_burtc.c"
    "../${COPIED_SDK_PATH}/platform_core/platform/emlib/src/em_cmu.c"
    "../${COPIED_SDK_PATH}/platform_core/platform/emlib/src/em_emu.c"
    "../${COPIED_SDK_PATH}/platform_core/platform/emlib/src/em_eusart.c"
    "../${COPIED_SDK_PATH}/platform_core/platform/emlib/src/em_gpio.c"
    "../${COPIED_SDK_PATH}/platform_core/platform/emlib/src/em_i2c.c"
    "../${COPIED_SDK_PATH}/platform_core/platform/emlib/src/em_ldma.c"
    "../${COPIED_SDK_PATH}/platform_core/platform/emlib/src/em_msc.c"
    "../${COPIED_SDK_PATH}/platform_core/platform/emlib/src/em_prs.c"
    "../${COPIED_SDK_PATH}/platform_core/platform/emlib/src/em_system.c"
    "../${COPIED_SDK_PATH}/platform_core/platform/emlib/src/em_timer.c"
    "../${COPIED_SDK_PATH}/platform_core/platform/emlib/src/em_vdac.c"
    "../${COPIED_SDK_PATH}/platform_core/platform/peripheral/src/sl_hal_eusart.c"
    "../${COPIED_SDK_PATH}/platform_core/platform/peripheral/src/sl_hal_gpio.c"
    "../${COPIED_SDK_PATH}/platform_core/platform/peripheral/src/sl_hal_i2c.c"
    "../${COPIED_SDK_PATH}/platform_core/platform/peripheral/src/sl_hal_ldma.c"
    "../${COPIED_SDK_PATH}/platform_core/platform/peripheral/src/sl_hal_prs.c"
    "../${COPIED_SDK_PATH}/platform_core/platform/peripheral/src/sl_hal_sysrtc.c"
    "../${COPIED_SDK_PATH}/platform_core/platform/peripheral/src/sl_hal_sysrtc_subsystem.c"
    "../${COPIED_SDK_PATH}/platform_core/platform/peripheral/src/sl_hal_timer.c"
    "../${COPIED_SDK_PATH}/platform_core/platform/service/cli/src/sl_cli.c"
    "../${COPIED_SDK_PATH}/platform_core/platform/service/cli/src/sl_cli_arguments.c"
    "../${COPIED_SDK_PATH}/platform_core/platform/service/cli/src/sl_cli_command.c"
    "../${COPIED_SDK_PATH}/platform_core/platform/service/cli/src/sl_cli_input.c"
    "../${COPIED_SDK_PATH}/platform_core/platform/service/cli/src/sl_cli_io.c"
    "../${COPIED_SDK_PATH}/platform_core/platform/service/cli/src/sl_cli_tokenize.c"
    "../${COPIED_SDK_PATH}/platform_core/platform/service/clock_manager/src/sl_clock_manager.c"
    "../${COPIED_SDK_PATH}/platform_core/platform/service/clock_manager/src/sl_clock_manager_hal_s2.c"
    "../${COPIED_SDK_PATH}/platform_core/platform/service/clock_manager/src/sl_clock_manager_init.c"
    "../${COPIED_SDK_PATH}/platform_core/platform/service/clock_manager/src/sl_clock_manager_init_hal_s2.c"
    "../${COPIED_SDK_PATH}/platform_core/platform/service/device_init/src/sl_device_init_dcdc_s2.c"
    "../${COPIED_SDK_PATH}/platform_core/platform/service/device_init/src/sl_device_init_emu_s2.c"
    "../${COPIED_SDK_PATH}/platform_core/platform/service/device_manager/clocks/sl_device_clock_efr32xg25.c"
    "../${COPIED_SDK_PATH}/platform_core/platform/service/device_manager/devices/sl_device_peripheral_hal_efr32xg25.c"
    "../${COPIED_SDK_PATH}/platform_core/platform/service/device_manager/dma/sl_device_dma_s2.c"
    "../${COPIED_SDK_PATH}/platform_core/platform/service/device_manager/src/sl_device_clock.c"
    "../${COPIED_SDK_PATH}/platform_core/platform/service/device_manager/src/sl_device_dma.c"
    "../${COPIED_SDK_PATH}/platform_core/platform/service/device_manager/src/sl_device_gpio.c"
    "../${COPIED_SDK_PATH}/platform_core/platform/service/device_manager/src/sl_device_peripheral.c"
    "../${COPIED_SDK_PATH}/platform_core/platform/service/interrupt_manager/src/sl_interrupt_manager_cortexm.c"
    "../${COPIED_SDK_PATH}/platform_core/platform/service/iostream/src/sl_iostream.c"
    "../${COPIED_SDK_PATH}/platform_core/platform/service/iostream/src/sl_iostream_eusart.c"
    "../${COPIED_SDK_PATH}/platform_core/platform/service/iostream/src/sl_iostream_retarget_stdio.c"
    "../${COPIED_SDK_PATH}/platform_core/platform/service/iostream/src/sl_iostream_stdlib_config.c"
    "../${COPIED_SDK_PATH}/platform_core/platform/service/iostream/src/sl_iostream_uart.c"
    "../${COPIED_SDK_PATH}/platform_core/platform/service/memory_manager/src/sl_memory_manager_region.c"
    "../${COPIED_SDK_PATH}/platform_core/platform/service/mpu/src/sl_mpu_s2.c"
    "../${COPIED_SDK_PATH}/platform_core/platform/service/sleeptimer/src/sl_sleeptimer.c"
    "../${COPIED_SDK_PATH}/platform_core/platform/service/sleeptimer/src/sl_sleeptimer_hal_burtc.c"
    "../${COPIED_SDK_PATH}/platform_core/platform/service/sleeptimer/src/sl_sleeptimer_hal_sysrtc.c"
    "../${COPIED_SDK_PATH}/platform_core/platform/service/sleeptimer/src/sl_sleeptimer_hal_timer.c"
    "../${COPIED_SDK_PATH}/platform_core/platform/service/udelay/src/sl_udelay.c"
    "../${COPIED_SDK_PATH}/platform_core/platform/service/udelay/src/sl_udelay_armv6m_gcc.S"
    "../${COPIED_SDK_PATH}/printf/printf.c"
    "../${COPIED_SDK_PATH}/printf/src/iostream_printf.c"
    "../${COPIED_SDK_PATH}/rail_library/plugin/sl_rail_util_pa_conversions/sl_rail_util_pa_conversions.c"
    "../${COPIED_SDK_PATH}/rail_library/plugin/sl_rail_util_pa_conversions/sl_rail_util_pa_tables.c"
    "../${COPIED_SDK_PATH}/rail_library/plugin/sl_rail_util_sfm_sequencer/sl_rail_util_sfm_sequencer.c"
    "../autogen/rail_config.c"
    "../autogen/sl_cli_command_table.c"
    "../autogen/sl_cli_instances.c"
    "../autogen/sl_i2cspm_init.c"
    "../autogen/sl_iostream_handles.c"
    "../autogen/sl_iostream_init_eusart_instances.c"
    "../autogen/sl_simple_button_instances.c"
    "../autogen/sli_cli_hooks.c"
)

target_include_directories(slc PUBLIC
   "../config"
   "../config/rail"
   "../autogen"
    "../${COPIED_SDK_PATH}/devices/platform/Device/SiliconLabs/EFR32FG25/Include"
    "../${COPIED_SDK_PATH}/platform_common/platform/common/inc"
    "../${COPIED_SDK_PATH}/platform_core/platform/driver/button/inc"
    "../${COPIED_SDK_PATH}/platform_core/platform/service/cli/inc"
    "../${COPIED_SDK_PATH}/platform_core/platform/service/cli/src"
    "../${COPIED_SDK_PATH}/platform_core/platform/service/clock_manager/inc"
    "../${COPIED_SDK_PATH}/platform_core/platform/service/clock_manager/src"
    "../${COPIED_SDK_PATH}/cmsis/Core/Include"
    "../${COPIED_SDK_PATH}/platform_core/hardware/driver/configuration_over_swo/inc"
    "../${COPIED_SDK_PATH}/platform_core/platform/driver/debug/inc"
    "../${COPIED_SDK_PATH}/platform_core/platform/service/device_manager/inc"
    "../${COPIED_SDK_PATH}/platform_core/platform/service/device_init/inc"
    "../${COPIED_SDK_PATH}/platform_core/platform/emdrv/dmadrv/inc"
    "../${COPIED_SDK_PATH}/platform_core/platform/emdrv/dmadrv/inc/s2_signals"
    "../${COPIED_SDK_PATH}/platform_core/platform/emdrv/common/inc"
    "../${COPIED_SDK_PATH}/platform_core/platform/emlib/inc"
    "../${COPIED_SDK_PATH}/platform_core/platform/driver/gpio/inc"
    "../${COPIED_SDK_PATH}/platform_core/platform/peripheral/inc"
    "../${COPIED_SDK_PATH}/platform_core/platform/driver/i2c/inc"
    "../${COPIED_SDK_PATH}/platform_core/platform/driver/i2c/src"
    "../${COPIED_SDK_PATH}/platform_core/platform/driver/i2cspm/inc"
    "../${COPIED_SDK_PATH}/platform_core/platform/service/interrupt_manager/inc"
    "../${COPIED_SDK_PATH}/platform_core/platform/service/interrupt_manager/src"
    "../${COPIED_SDK_PATH}/platform_core/platform/service/interrupt_manager/inc/arm"
    "../${COPIED_SDK_PATH}/platform_core/platform/service/iostream/inc"
    "../${COPIED_SDK_PATH}/platform_core/platform/service/memory_manager/inc"
    "../${COPIED_SDK_PATH}/platform_core/platform/service/mpu/inc"
    "../${COPIED_SDK_PATH}/printf"
    "../${COPIED_SDK_PATH}/printf/inc"
    "../${COPIED_SDK_PATH}/rail_library/common"
    "../${COPIED_SDK_PATH}/rail_library/protocol/ble"
    "../${COPIED_SDK_PATH}/rail_library/protocol/ieee802154"
    "../${COPIED_SDK_PATH}/rail_library/protocol/wmbus"
    "../${COPIED_SDK_PATH}/rail_library/protocol/zwave"
    "../${COPIED_SDK_PATH}/rail_library/chip/efr32/efr32xg2x"
    "../${COPIED_SDK_PATH}/rail_library/protocol/sidewalk"
    "../${COPIED_SDK_PATH}/platform_core/platform/common/inc"
    "../${COPIED_SDK_PATH}/rail_library/plugin/sl_rail_util_compatible_pa"
    "../${COPIED_SDK_PATH}/rail_library/plugin/sl_rail_util_pa_conversions"
    "../${COPIED_SDK_PATH}/rail_library/plugin/sl_rail_util_pa_tables"
    "../${COPIED_SDK_PATH}/rail_library/plugin/sl_rail_util_pa_tables/efr32xg25"
    "../${COPIED_SDK_PATH}/platform_core/platform/service/sleeptimer/inc"
    "../${COPIED_SDK_PATH}/platform_core/platform/service/sleeptimer/src"
    "../${COPIED_SDK_PATH}/platform_core/platform/service/udelay/inc"
)

target_compile_definitions(slc PUBLIC
    "HAVE_CONFIG_H=1"
    "EFR32FG25B222F1920IM56=1"
    "SL_CODE_COMPONENT_SYSTEM=system"
    "SL_BOARD_NAME=\"BRD4270B\""
    "SL_BOARD_REV=\"A06\""
    "HARDWARE_BOARD_DEFAULT_RF_BAND_915=1"
    "HARDWARE_BOARD_SUPPORTS_1_RF_BAND=1"
    "HARDWARE_BOARD_SUPPORTS_RF_BAND_915=1"
    "HFXO_FREQ=39000000"
    "SL_CLOCK_MANAGER_AUTO_BAND_VALID=1"
    "SL_CODE_COMPONENT_CLOCK_MANAGER=clock_manager"
    "SL_COMPONENT_CATALOG_PRESENT=1"
    "SL_CODE_COMPONENT_DEVICE_PERIPHERAL=device_peripheral"
    "SL_CODE_COMPONENT_DMADRV=dmadrv"
    "SL_CODE_COMPONENT_GPIO=gpio"
    "SL_CODE_COMPONENT_HAL_COMMON=hal_common"
    "SL_CODE_COMPONENT_HAL_GPIO=hal_gpio"
    "SL_CODE_COMPONENT_HAL_LDMA=hal_ldma"
    "SL_CODE_COMPONENT_HAL_SYSRTC=hal_sysrtc"
    "SL_CODE_COMPONENT_INTERRUPT_MANAGER=interrupt_manager"
    "CMSIS_NVIC_VIRTUAL=1"
    "CMSIS_NVIC_VIRTUAL_HEADER_FILE=\"cmsis_nvic_virtual.h\""
    "SL_RAIL_LIB_MULTIPROTOCOL_SUPPORT=0"
    "SL_CODE_COMPONENT_CORE=core"
    "SL_RAIL_UTIL_PA_CONFIG_HEADER=<sl_rail_util_pa_config.h>"
    "SL_RAIL_UTIL_PA_PLUGIN_HEADER=<sl_rail_util_pa_conversions.h>"
    "SL_RAIL_UTIL_PA_TABLES_CONFIG_HEADER=<sl_rail_util_pa_tables_config.h>"
    "SL_CODE_COMPONENT_SLEEPTIMER=sleeptimer"
)

target_link_libraries(slc PUBLIC
    "-Wl,--start-group"
    "gcc"
    "c"
    "m"
    "nosys"
    "${CMAKE_CURRENT_LIST_DIR}/../${COPIED_SDK_PATH}/rail_library/autogen/librail_release/librail_efr32xg25_gcc_release.a"
    "-Wl,--end-group"
)
target_compile_options(slc PUBLIC
    $<$<COMPILE_LANGUAGE:C>:-mcpu=cortex-m33>
    $<$<COMPILE_LANGUAGE:C>:-mthumb>
    $<$<COMPILE_LANGUAGE:C>:-mfpu=fpv5-sp-d16>
    $<$<COMPILE_LANGUAGE:C>:-mfloat-abi=hard>
    $<$<COMPILE_LANGUAGE:C>:-mcmse>
    $<$<COMPILE_LANGUAGE:C>:-Wall>
    $<$<COMPILE_LANGUAGE:C>:-Wextra>
    $<$<COMPILE_LANGUAGE:C>:-Og>
    $<$<COMPILE_LANGUAGE:C>:-fdata-sections>
    $<$<COMPILE_LANGUAGE:C>:-ffunction-sections>
    $<$<COMPILE_LANGUAGE:C>:-fomit-frame-pointer>
    $<$<COMPILE_LANGUAGE:C>:-g>
    $<$<COMPILE_LANGUAGE:C>:--specs=nano.specs>
    $<$<COMPILE_LANGUAGE:C>:-fno-builtin-printf>
    $<$<COMPILE_LANGUAGE:C>:-fno-builtin-sprintf>
    $<$<COMPILE_LANGUAGE:C>:-fno-lto>
    $<$<COMPILE_LANGUAGE:CXX>:-mcpu=cortex-m33>
    $<$<COMPILE_LANGUAGE:CXX>:-mthumb>
    $<$<COMPILE_LANGUAGE:CXX>:-mfpu=fpv5-sp-d16>
    $<$<COMPILE_LANGUAGE:CXX>:-mfloat-abi=hard>
    $<$<COMPILE_LANGUAGE:CXX>:-fno-rtti>
    $<$<COMPILE_LANGUAGE:CXX>:-fno-exceptions>
    $<$<COMPILE_LANGUAGE:CXX>:-mcmse>
    $<$<COMPILE_LANGUAGE:CXX>:-Wall>
    $<$<COMPILE_LANGUAGE:CXX>:-Wextra>
    $<$<COMPILE_LANGUAGE:CXX>:-Og>
    $<$<COMPILE_LANGUAGE:CXX>:-fdata-sections>
    $<$<COMPILE_LANGUAGE:CXX>:-ffunction-sections>
    $<$<COMPILE_LANGUAGE:CXX>:-fomit-frame-pointer>
    $<$<COMPILE_LANGUAGE:CXX>:-g>
    $<$<COMPILE_LANGUAGE:CXX>:--specs=nano.specs>
    $<$<COMPILE_LANGUAGE:CXX>:-fno-builtin-printf>
    $<$<COMPILE_LANGUAGE:CXX>:-fno-builtin-sprintf>
    $<$<COMPILE_LANGUAGE:CXX>:-fno-lto>
    $<$<COMPILE_LANGUAGE:ASM>:-mcpu=cortex-m33>
    $<$<COMPILE_LANGUAGE:ASM>:-mthumb>
    $<$<COMPILE_LANGUAGE:ASM>:-mfpu=fpv5-sp-d16>
    $<$<COMPILE_LANGUAGE:ASM>:-mfloat-abi=hard>
    "$<$<COMPILE_LANGUAGE:ASM>:SHELL:-x assembler-with-cpp>"
)

set(post_build_command )
set_property(TARGET slc PROPERTY C_STANDARD 17)
set_property(TARGET slc PROPERTY CXX_STANDARD 17)
set_property(TARGET slc PROPERTY CXX_EXTENSIONS OFF)

target_link_options(slc INTERFACE
    -mcpu=cortex-m33
    -mthumb
    -mfpu=fpv5-sp-d16
    -mfloat-abi=hard
    "-T${CMAKE_CURRENT_LIST_DIR}/../autogen/linkerfile.ld"
    --specs=nano.specs
    -Wl,-Map=$<TARGET_FILE_DIR:walkietalkie>/walkietalkie.map
    -fno-lto
    -Wl,--gc-sections
)

# BEGIN_SIMPLICITY_STUDIO_METADATA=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END_SIMPLICITY_STUDIO_METADATA