####################################################################
# Automatically-generated file. Do not edit!                       #
# Makefile Version 21                                              #
####################################################################

BASE_SDK_PATH = /Users/pakluba/.silabs/slt/installs/conan/p/simpl1a11563c2e399/p
BASE_PKG_PATH = /Users/pakluba/.silabs/slt/installs
UNAME:=$(shell $(POSIX_TOOL_PATH)uname -s | $(POSIX_TOOL_PATH)sed -e 's/^\(CYGWIN\).*/\1/' | $(POSIX_TOOL_PATH)sed -e 's/^\(MINGW\).*/\1/')
ifeq ($(UNAME),MINGW)
# Translate "C:/super" into "/C/super" for MinGW make.
SDK_PATH := /$(shell $(POSIX_TOOL_PATH)echo $(BASE_SDK_PATH) | sed s/://)
PKG_PATH := /$(shell $(POSIX_TOOL_PATH)echo $(BASE_PKG_PATH) | sed s/://)
endif
SDK_PATH ?= $(BASE_SDK_PATH)
PKG_PATH ?= $(BASE_PKG_PATH)
COPIED_SDK_PATH ?= simplicity_sdk_2025.12.1

# This uses the explicit build rules below
PROJECT_SOURCE_FILES =

C_SOURCE_FILES   += $(filter %.c, $(PROJECT_SOURCE_FILES))
CXX_SOURCE_FILES += $(filter %.cpp, $(PROJECT_SOURCE_FILES))
CXX_SOURCE_FILES += $(filter %.cc, $(PROJECT_SOURCE_FILES))
ASM_SOURCE_FILES += $(filter %.s, $(PROJECT_SOURCE_FILES))
ASM_SOURCE_FILES += $(filter %.S, $(PROJECT_SOURCE_FILES))
LIB_FILES        += $(filter %.a, $(PROJECT_SOURCE_FILES))

C_DEFS += \
 '-DHAVE_CONFIG_H=1' \
 '-DEFR32FG25B222F1920IM56=1' \
 '-DSL_CODE_COMPONENT_SYSTEM=system' \
 '-DSL_BOARD_NAME="BRD4270B"' \
 '-DSL_BOARD_REV="A06"' \
 '-DHARDWARE_BOARD_DEFAULT_RF_BAND_915=1' \
 '-DHARDWARE_BOARD_SUPPORTS_1_RF_BAND=1' \
 '-DHARDWARE_BOARD_SUPPORTS_RF_BAND_915=1' \
 '-DHFXO_FREQ=39000000' \
 '-DSL_CLOCK_MANAGER_AUTO_BAND_VALID=1' \
 '-DSL_CODE_COMPONENT_CLOCK_MANAGER=clock_manager' \
 '-DSL_COMPONENT_CATALOG_PRESENT=1' \
 '-DSL_CODE_COMPONENT_DEVICE_PERIPHERAL=device_peripheral' \
 '-DSL_CODE_COMPONENT_DMADRV=dmadrv' \
 '-DSL_CODE_COMPONENT_GPIO=gpio' \
 '-DSL_CODE_COMPONENT_HAL_COMMON=hal_common' \
 '-DSL_CODE_COMPONENT_HAL_GPIO=hal_gpio' \
 '-DSL_CODE_COMPONENT_HAL_LDMA=hal_ldma' \
 '-DSL_CODE_COMPONENT_HAL_SYSRTC=hal_sysrtc' \
 '-DSL_CODE_COMPONENT_INTERRUPT_MANAGER=interrupt_manager' \
 '-DCMSIS_NVIC_VIRTUAL=1' \
 '-DCMSIS_NVIC_VIRTUAL_HEADER_FILE="cmsis_nvic_virtual.h"' \
 '-DSL_RAIL_LIB_MULTIPROTOCOL_SUPPORT=0' \
 '-DSL_CODE_COMPONENT_CORE=core' \
 '-DSL_RAIL_UTIL_PA_CONFIG_HEADER=<sl_rail_util_pa_config.h>' \
 '-DSL_RAIL_UTIL_PA_PLUGIN_HEADER=<sl_rail_util_pa_conversions.h>' \
 '-DSL_RAIL_UTIL_PA_TABLES_CONFIG_HEADER=<sl_rail_util_pa_tables_config.h>' \
 '-DSL_CODE_COMPONENT_SLEEPTIMER=sleeptimer'

ASM_DEFS += \
 '-DHAVE_CONFIG_H=1' \
 '-DEFR32FG25B222F1920IM56=1' \
 '-DSL_CODE_COMPONENT_SYSTEM=system' \
 '-DSL_BOARD_NAME="BRD4270B"' \
 '-DSL_BOARD_REV="A06"' \
 '-DHARDWARE_BOARD_DEFAULT_RF_BAND_915=1' \
 '-DHARDWARE_BOARD_SUPPORTS_1_RF_BAND=1' \
 '-DHARDWARE_BOARD_SUPPORTS_RF_BAND_915=1' \
 '-DHFXO_FREQ=39000000' \
 '-DSL_CLOCK_MANAGER_AUTO_BAND_VALID=1' \
 '-DSL_CODE_COMPONENT_CLOCK_MANAGER=clock_manager' \
 '-DSL_COMPONENT_CATALOG_PRESENT=1' \
 '-DSL_CODE_COMPONENT_DEVICE_PERIPHERAL=device_peripheral' \
 '-DSL_CODE_COMPONENT_DMADRV=dmadrv' \
 '-DSL_CODE_COMPONENT_GPIO=gpio' \
 '-DSL_CODE_COMPONENT_HAL_COMMON=hal_common' \
 '-DSL_CODE_COMPONENT_HAL_GPIO=hal_gpio' \
 '-DSL_CODE_COMPONENT_HAL_LDMA=hal_ldma' \
 '-DSL_CODE_COMPONENT_HAL_SYSRTC=hal_sysrtc' \
 '-DSL_CODE_COMPONENT_INTERRUPT_MANAGER=interrupt_manager' \
 '-DCMSIS_NVIC_VIRTUAL=1' \
 '-DCMSIS_NVIC_VIRTUAL_HEADER_FILE="cmsis_nvic_virtual.h"' \
 '-DSL_RAIL_LIB_MULTIPROTOCOL_SUPPORT=0' \
 '-DSL_CODE_COMPONENT_CORE=core' \
 '-DSL_RAIL_UTIL_PA_CONFIG_HEADER=<sl_rail_util_pa_config.h>' \
 '-DSL_RAIL_UTIL_PA_PLUGIN_HEADER=<sl_rail_util_pa_conversions.h>' \
 '-DSL_RAIL_UTIL_PA_TABLES_CONFIG_HEADER=<sl_rail_util_pa_tables_config.h>' \
 '-DSL_CODE_COMPONENT_SLEEPTIMER=sleeptimer'

INCLUDES += \
 -Iconfig \
 -Iconfig/rail \
 -Iautogen \
 -I$(COPIED_SDK_PATH)/devices/platform/Device/SiliconLabs/EFR32FG25/Include \
 -I$(COPIED_SDK_PATH)/platform_common/platform/common/inc \
 -I$(COPIED_SDK_PATH)/platform_core/platform/driver/button/inc \
 -I$(COPIED_SDK_PATH)/platform_core/platform/service/cli/inc \
 -I$(COPIED_SDK_PATH)/platform_core/platform/service/cli/src \
 -I$(COPIED_SDK_PATH)/platform_core/platform/service/clock_manager/inc \
 -I$(COPIED_SDK_PATH)/platform_core/platform/service/clock_manager/src \
 -I$(COPIED_SDK_PATH)/cmsis/Core/Include \
 -I$(COPIED_SDK_PATH)/platform_core/hardware/driver/configuration_over_swo/inc \
 -I$(COPIED_SDK_PATH)/platform_core/platform/driver/debug/inc \
 -I$(COPIED_SDK_PATH)/platform_core/platform/service/device_manager/inc \
 -I$(COPIED_SDK_PATH)/platform_core/platform/service/device_init/inc \
 -I$(COPIED_SDK_PATH)/platform_core/platform/emdrv/dmadrv/inc \
 -I$(COPIED_SDK_PATH)/platform_core/platform/emdrv/dmadrv/inc/s2_signals \
 -I$(COPIED_SDK_PATH)/platform_core/platform/emdrv/common/inc \
 -I$(COPIED_SDK_PATH)/platform_core/platform/emlib/inc \
 -I$(COPIED_SDK_PATH)/platform_core/platform/driver/gpio/inc \
 -I$(COPIED_SDK_PATH)/platform_core/platform/peripheral/inc \
 -I$(COPIED_SDK_PATH)/platform_core/platform/driver/i2c/inc \
 -I$(COPIED_SDK_PATH)/platform_core/platform/driver/i2c/src \
 -I$(COPIED_SDK_PATH)/platform_core/platform/driver/i2cspm/inc \
 -I$(COPIED_SDK_PATH)/platform_core/platform/service/interrupt_manager/inc \
 -I$(COPIED_SDK_PATH)/platform_core/platform/service/interrupt_manager/src \
 -I$(COPIED_SDK_PATH)/platform_core/platform/service/interrupt_manager/inc/arm \
 -I$(COPIED_SDK_PATH)/platform_core/platform/service/iostream/inc \
 -I$(COPIED_SDK_PATH)/platform_core/platform/service/memory_manager/inc \
 -I$(COPIED_SDK_PATH)/platform_core/platform/service/mpu/inc \
 -I$(COPIED_SDK_PATH)/printf \
 -I$(COPIED_SDK_PATH)/printf/inc \
 -I$(COPIED_SDK_PATH)/rail_library/common \
 -I$(COPIED_SDK_PATH)/rail_library/protocol/ble \
 -I$(COPIED_SDK_PATH)/rail_library/protocol/ieee802154 \
 -I$(COPIED_SDK_PATH)/rail_library/protocol/wmbus \
 -I$(COPIED_SDK_PATH)/rail_library/protocol/zwave \
 -I$(COPIED_SDK_PATH)/rail_library/chip/efr32/efr32xg2x \
 -I$(COPIED_SDK_PATH)/rail_library/protocol/sidewalk \
 -I$(COPIED_SDK_PATH)/platform_core/platform/common/inc \
 -I$(COPIED_SDK_PATH)/rail_library/plugin/sl_rail_util_compatible_pa \
 -I$(COPIED_SDK_PATH)/rail_library/plugin/sl_rail_util_pa_conversions \
 -I$(COPIED_SDK_PATH)/rail_library/plugin/sl_rail_util_pa_tables \
 -I$(COPIED_SDK_PATH)/rail_library/plugin/sl_rail_util_pa_tables/efr32xg25 \
 -I$(COPIED_SDK_PATH)/platform_core/platform/service/sleeptimer/inc \
 -I$(COPIED_SDK_PATH)/platform_core/platform/service/sleeptimer/src \
 -I$(COPIED_SDK_PATH)/platform_core/platform/service/udelay/inc

GROUP_START =-Wl,--start-group
GROUP_END =-Wl,--end-group

PROJECT_LIBS = \
 -lgcc \
 -lc \
 -lm \
 -lnosys \
 $(COPIED_SDK_PATH)/rail_library/autogen/librail_release/librail_efr32xg25_gcc_release.a

LIBS += $(GROUP_START) $(PROJECT_LIBS) $(GROUP_END)

LIB_FILES += $(filter %.a, $(PROJECT_LIBS))

C_FLAGS += \
 -mcpu=cortex-m33 \
 -mthumb \
 -mfpu=fpv5-sp-d16 \
 -mfloat-abi=hard \
 -std=c18 \
 -mcmse \
 -Wall \
 -Wextra \
 -Og \
 -fdata-sections \
 -ffunction-sections \
 -fomit-frame-pointer \
 -g \
 --specs=nano.specs \
 -fno-builtin-printf \
 -fno-builtin-sprintf \
 -fno-lto

CXX_FLAGS += \
 -mcpu=cortex-m33 \
 -mthumb \
 -mfpu=fpv5-sp-d16 \
 -mfloat-abi=hard \
 -std=c++17 \
 -fno-rtti \
 -fno-exceptions \
 -mcmse \
 -Wall \
 -Wextra \
 -Og \
 -fdata-sections \
 -ffunction-sections \
 -fomit-frame-pointer \
 -g \
 --specs=nano.specs \
 -fno-builtin-printf \
 -fno-builtin-sprintf \
 -fno-lto

ASM_FLAGS += \
 -mcpu=cortex-m33 \
 -mthumb \
 -mfpu=fpv5-sp-d16 \
 -mfloat-abi=hard \
 -x assembler-with-cpp

LD_FLAGS += \
 -mcpu=cortex-m33 \
 -mthumb \
 -mfpu=fpv5-sp-d16 \
 -mfloat-abi=hard \
 -T"autogen/linkerfile.ld" \
 --specs=nano.specs \
 -Wl,-Map=$(OUTPUT_DIR)/$(PROJECTNAME).map \
 -fno-lto \
 -Wl,--gc-sections


####################################################################
# Pre/Post Build Rules                                             #
####################################################################
pre-build:
	# No pre-build defined

post-build: $(OUTPUT_DIR)/$(PROJECTNAME).out
	# No post-build defined

####################################################################
# SDK Build Rules                                                  #
####################################################################
$(OUTPUT_DIR)/sdk/devices/platform/Device/SiliconLabs/EFR32FG25/Source/startup_efr32fg25.o: $(COPIED_SDK_PATH)/devices/platform/Device/SiliconLabs/EFR32FG25/Source/startup_efr32fg25.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/devices/platform/Device/SiliconLabs/EFR32FG25/Source/startup_efr32fg25.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/devices/platform/Device/SiliconLabs/EFR32FG25/Source/startup_efr32fg25.c
CDEPS += $(OUTPUT_DIR)/sdk/devices/platform/Device/SiliconLabs/EFR32FG25/Source/startup_efr32fg25.d
OBJS += $(OUTPUT_DIR)/sdk/devices/platform/Device/SiliconLabs/EFR32FG25/Source/startup_efr32fg25.o

$(OUTPUT_DIR)/sdk/devices/platform/Device/SiliconLabs/EFR32FG25/Source/system_efr32fg25.o: $(COPIED_SDK_PATH)/devices/platform/Device/SiliconLabs/EFR32FG25/Source/system_efr32fg25.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/devices/platform/Device/SiliconLabs/EFR32FG25/Source/system_efr32fg25.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/devices/platform/Device/SiliconLabs/EFR32FG25/Source/system_efr32fg25.c
CDEPS += $(OUTPUT_DIR)/sdk/devices/platform/Device/SiliconLabs/EFR32FG25/Source/system_efr32fg25.d
OBJS += $(OUTPUT_DIR)/sdk/devices/platform/Device/SiliconLabs/EFR32FG25/Source/system_efr32fg25.o

$(OUTPUT_DIR)/sdk/platform_common/platform/common/src/sl_assert.o: $(COPIED_SDK_PATH)/platform_common/platform/common/src/sl_assert.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_common/platform/common/src/sl_assert.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_common/platform/common/src/sl_assert.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_common/platform/common/src/sl_assert.d
OBJS += $(OUTPUT_DIR)/sdk/platform_common/platform/common/src/sl_assert.o

$(OUTPUT_DIR)/sdk/platform_common/platform/common/src/sl_slist.o: $(COPIED_SDK_PATH)/platform_common/platform/common/src/sl_slist.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_common/platform/common/src/sl_slist.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_common/platform/common/src/sl_slist.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_common/platform/common/src/sl_slist.d
OBJS += $(OUTPUT_DIR)/sdk/platform_common/platform/common/src/sl_slist.o

$(OUTPUT_DIR)/sdk/platform_common/platform/common/src/sl_string.o: $(COPIED_SDK_PATH)/platform_common/platform/common/src/sl_string.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_common/platform/common/src/sl_string.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_common/platform/common/src/sl_string.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_common/platform/common/src/sl_string.d
OBJS += $(OUTPUT_DIR)/sdk/platform_common/platform/common/src/sl_string.o

$(OUTPUT_DIR)/sdk/platform_common/platform/common/src/sl_syscalls.o: $(COPIED_SDK_PATH)/platform_common/platform/common/src/sl_syscalls.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_common/platform/common/src/sl_syscalls.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_common/platform/common/src/sl_syscalls.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_common/platform/common/src/sl_syscalls.d
OBJS += $(OUTPUT_DIR)/sdk/platform_common/platform/common/src/sl_syscalls.o

$(OUTPUT_DIR)/sdk/platform_core/hardware/driver/configuration_over_swo/src/sl_cos.o: $(COPIED_SDK_PATH)/platform_core/hardware/driver/configuration_over_swo/src/sl_cos.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_core/hardware/driver/configuration_over_swo/src/sl_cos.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_core/hardware/driver/configuration_over_swo/src/sl_cos.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_core/hardware/driver/configuration_over_swo/src/sl_cos.d
OBJS += $(OUTPUT_DIR)/sdk/platform_core/hardware/driver/configuration_over_swo/src/sl_cos.o

$(OUTPUT_DIR)/sdk/platform_core/platform/common/src/sl_core_cortexm.o: $(COPIED_SDK_PATH)/platform_core/platform/common/src/sl_core_cortexm.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_core/platform/common/src/sl_core_cortexm.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_core/platform/common/src/sl_core_cortexm.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_core/platform/common/src/sl_core_cortexm.d
OBJS += $(OUTPUT_DIR)/sdk/platform_core/platform/common/src/sl_core_cortexm.o

$(OUTPUT_DIR)/sdk/platform_core/platform/driver/button/src/sl_button.o: $(COPIED_SDK_PATH)/platform_core/platform/driver/button/src/sl_button.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_core/platform/driver/button/src/sl_button.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_core/platform/driver/button/src/sl_button.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_core/platform/driver/button/src/sl_button.d
OBJS += $(OUTPUT_DIR)/sdk/platform_core/platform/driver/button/src/sl_button.o

$(OUTPUT_DIR)/sdk/platform_core/platform/driver/button/src/sl_simple_button.o: $(COPIED_SDK_PATH)/platform_core/platform/driver/button/src/sl_simple_button.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_core/platform/driver/button/src/sl_simple_button.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_core/platform/driver/button/src/sl_simple_button.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_core/platform/driver/button/src/sl_simple_button.d
OBJS += $(OUTPUT_DIR)/sdk/platform_core/platform/driver/button/src/sl_simple_button.o

$(OUTPUT_DIR)/sdk/platform_core/platform/driver/debug/src/sl_debug_swo.o: $(COPIED_SDK_PATH)/platform_core/platform/driver/debug/src/sl_debug_swo.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_core/platform/driver/debug/src/sl_debug_swo.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_core/platform/driver/debug/src/sl_debug_swo.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_core/platform/driver/debug/src/sl_debug_swo.d
OBJS += $(OUTPUT_DIR)/sdk/platform_core/platform/driver/debug/src/sl_debug_swo.o

$(OUTPUT_DIR)/sdk/platform_core/platform/driver/gpio/src/sl_gpio.o: $(COPIED_SDK_PATH)/platform_core/platform/driver/gpio/src/sl_gpio.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_core/platform/driver/gpio/src/sl_gpio.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_core/platform/driver/gpio/src/sl_gpio.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_core/platform/driver/gpio/src/sl_gpio.d
OBJS += $(OUTPUT_DIR)/sdk/platform_core/platform/driver/gpio/src/sl_gpio.o

$(OUTPUT_DIR)/sdk/platform_core/platform/driver/i2c/src/sl_i2c.o: $(COPIED_SDK_PATH)/platform_core/platform/driver/i2c/src/sl_i2c.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_core/platform/driver/i2c/src/sl_i2c.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_core/platform/driver/i2c/src/sl_i2c.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_core/platform/driver/i2c/src/sl_i2c.d
OBJS += $(OUTPUT_DIR)/sdk/platform_core/platform/driver/i2c/src/sl_i2c.o

$(OUTPUT_DIR)/sdk/platform_core/platform/driver/i2cspm/src/sl_i2cspm.o: $(COPIED_SDK_PATH)/platform_core/platform/driver/i2cspm/src/sl_i2cspm.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_core/platform/driver/i2cspm/src/sl_i2cspm.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_core/platform/driver/i2cspm/src/sl_i2cspm.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_core/platform/driver/i2cspm/src/sl_i2cspm.d
OBJS += $(OUTPUT_DIR)/sdk/platform_core/platform/driver/i2cspm/src/sl_i2cspm.o

$(OUTPUT_DIR)/sdk/platform_core/platform/emdrv/dmadrv/src/dmadrv.o: $(COPIED_SDK_PATH)/platform_core/platform/emdrv/dmadrv/src/dmadrv.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_core/platform/emdrv/dmadrv/src/dmadrv.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_core/platform/emdrv/dmadrv/src/dmadrv.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_core/platform/emdrv/dmadrv/src/dmadrv.d
OBJS += $(OUTPUT_DIR)/sdk/platform_core/platform/emdrv/dmadrv/src/dmadrv.o

$(OUTPUT_DIR)/sdk/platform_core/platform/emlib/src/em_acmp.o: $(COPIED_SDK_PATH)/platform_core/platform/emlib/src/em_acmp.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_core/platform/emlib/src/em_acmp.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_core/platform/emlib/src/em_acmp.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_core/platform/emlib/src/em_acmp.d
OBJS += $(OUTPUT_DIR)/sdk/platform_core/platform/emlib/src/em_acmp.o

$(OUTPUT_DIR)/sdk/platform_core/platform/emlib/src/em_burtc.o: $(COPIED_SDK_PATH)/platform_core/platform/emlib/src/em_burtc.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_core/platform/emlib/src/em_burtc.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_core/platform/emlib/src/em_burtc.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_core/platform/emlib/src/em_burtc.d
OBJS += $(OUTPUT_DIR)/sdk/platform_core/platform/emlib/src/em_burtc.o

$(OUTPUT_DIR)/sdk/platform_core/platform/emlib/src/em_cmu.o: $(COPIED_SDK_PATH)/platform_core/platform/emlib/src/em_cmu.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_core/platform/emlib/src/em_cmu.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_core/platform/emlib/src/em_cmu.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_core/platform/emlib/src/em_cmu.d
OBJS += $(OUTPUT_DIR)/sdk/platform_core/platform/emlib/src/em_cmu.o

$(OUTPUT_DIR)/sdk/platform_core/platform/emlib/src/em_emu.o: $(COPIED_SDK_PATH)/platform_core/platform/emlib/src/em_emu.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_core/platform/emlib/src/em_emu.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_core/platform/emlib/src/em_emu.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_core/platform/emlib/src/em_emu.d
OBJS += $(OUTPUT_DIR)/sdk/platform_core/platform/emlib/src/em_emu.o

$(OUTPUT_DIR)/sdk/platform_core/platform/emlib/src/em_eusart.o: $(COPIED_SDK_PATH)/platform_core/platform/emlib/src/em_eusart.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_core/platform/emlib/src/em_eusart.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_core/platform/emlib/src/em_eusart.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_core/platform/emlib/src/em_eusart.d
OBJS += $(OUTPUT_DIR)/sdk/platform_core/platform/emlib/src/em_eusart.o

$(OUTPUT_DIR)/sdk/platform_core/platform/emlib/src/em_gpio.o: $(COPIED_SDK_PATH)/platform_core/platform/emlib/src/em_gpio.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_core/platform/emlib/src/em_gpio.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_core/platform/emlib/src/em_gpio.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_core/platform/emlib/src/em_gpio.d
OBJS += $(OUTPUT_DIR)/sdk/platform_core/platform/emlib/src/em_gpio.o

$(OUTPUT_DIR)/sdk/platform_core/platform/emlib/src/em_i2c.o: $(COPIED_SDK_PATH)/platform_core/platform/emlib/src/em_i2c.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_core/platform/emlib/src/em_i2c.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_core/platform/emlib/src/em_i2c.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_core/platform/emlib/src/em_i2c.d
OBJS += $(OUTPUT_DIR)/sdk/platform_core/platform/emlib/src/em_i2c.o

$(OUTPUT_DIR)/sdk/platform_core/platform/emlib/src/em_ldma.o: $(COPIED_SDK_PATH)/platform_core/platform/emlib/src/em_ldma.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_core/platform/emlib/src/em_ldma.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_core/platform/emlib/src/em_ldma.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_core/platform/emlib/src/em_ldma.d
OBJS += $(OUTPUT_DIR)/sdk/platform_core/platform/emlib/src/em_ldma.o

$(OUTPUT_DIR)/sdk/platform_core/platform/emlib/src/em_msc.o: $(COPIED_SDK_PATH)/platform_core/platform/emlib/src/em_msc.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_core/platform/emlib/src/em_msc.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_core/platform/emlib/src/em_msc.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_core/platform/emlib/src/em_msc.d
OBJS += $(OUTPUT_DIR)/sdk/platform_core/platform/emlib/src/em_msc.o

$(OUTPUT_DIR)/sdk/platform_core/platform/emlib/src/em_prs.o: $(COPIED_SDK_PATH)/platform_core/platform/emlib/src/em_prs.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_core/platform/emlib/src/em_prs.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_core/platform/emlib/src/em_prs.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_core/platform/emlib/src/em_prs.d
OBJS += $(OUTPUT_DIR)/sdk/platform_core/platform/emlib/src/em_prs.o

$(OUTPUT_DIR)/sdk/platform_core/platform/emlib/src/em_system.o: $(COPIED_SDK_PATH)/platform_core/platform/emlib/src/em_system.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_core/platform/emlib/src/em_system.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_core/platform/emlib/src/em_system.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_core/platform/emlib/src/em_system.d
OBJS += $(OUTPUT_DIR)/sdk/platform_core/platform/emlib/src/em_system.o

$(OUTPUT_DIR)/sdk/platform_core/platform/emlib/src/em_timer.o: $(COPIED_SDK_PATH)/platform_core/platform/emlib/src/em_timer.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_core/platform/emlib/src/em_timer.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_core/platform/emlib/src/em_timer.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_core/platform/emlib/src/em_timer.d
OBJS += $(OUTPUT_DIR)/sdk/platform_core/platform/emlib/src/em_timer.o

$(OUTPUT_DIR)/sdk/platform_core/platform/emlib/src/em_vdac.o: $(COPIED_SDK_PATH)/platform_core/platform/emlib/src/em_vdac.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_core/platform/emlib/src/em_vdac.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_core/platform/emlib/src/em_vdac.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_core/platform/emlib/src/em_vdac.d
OBJS += $(OUTPUT_DIR)/sdk/platform_core/platform/emlib/src/em_vdac.o

$(OUTPUT_DIR)/sdk/platform_core/platform/peripheral/src/sl_hal_eusart.o: $(COPIED_SDK_PATH)/platform_core/platform/peripheral/src/sl_hal_eusart.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_core/platform/peripheral/src/sl_hal_eusart.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_core/platform/peripheral/src/sl_hal_eusart.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_core/platform/peripheral/src/sl_hal_eusart.d
OBJS += $(OUTPUT_DIR)/sdk/platform_core/platform/peripheral/src/sl_hal_eusart.o

$(OUTPUT_DIR)/sdk/platform_core/platform/peripheral/src/sl_hal_gpio.o: $(COPIED_SDK_PATH)/platform_core/platform/peripheral/src/sl_hal_gpio.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_core/platform/peripheral/src/sl_hal_gpio.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_core/platform/peripheral/src/sl_hal_gpio.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_core/platform/peripheral/src/sl_hal_gpio.d
OBJS += $(OUTPUT_DIR)/sdk/platform_core/platform/peripheral/src/sl_hal_gpio.o

$(OUTPUT_DIR)/sdk/platform_core/platform/peripheral/src/sl_hal_i2c.o: $(COPIED_SDK_PATH)/platform_core/platform/peripheral/src/sl_hal_i2c.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_core/platform/peripheral/src/sl_hal_i2c.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_core/platform/peripheral/src/sl_hal_i2c.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_core/platform/peripheral/src/sl_hal_i2c.d
OBJS += $(OUTPUT_DIR)/sdk/platform_core/platform/peripheral/src/sl_hal_i2c.o

$(OUTPUT_DIR)/sdk/platform_core/platform/peripheral/src/sl_hal_ldma.o: $(COPIED_SDK_PATH)/platform_core/platform/peripheral/src/sl_hal_ldma.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_core/platform/peripheral/src/sl_hal_ldma.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_core/platform/peripheral/src/sl_hal_ldma.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_core/platform/peripheral/src/sl_hal_ldma.d
OBJS += $(OUTPUT_DIR)/sdk/platform_core/platform/peripheral/src/sl_hal_ldma.o

$(OUTPUT_DIR)/sdk/platform_core/platform/peripheral/src/sl_hal_prs.o: $(COPIED_SDK_PATH)/platform_core/platform/peripheral/src/sl_hal_prs.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_core/platform/peripheral/src/sl_hal_prs.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_core/platform/peripheral/src/sl_hal_prs.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_core/platform/peripheral/src/sl_hal_prs.d
OBJS += $(OUTPUT_DIR)/sdk/platform_core/platform/peripheral/src/sl_hal_prs.o

$(OUTPUT_DIR)/sdk/platform_core/platform/peripheral/src/sl_hal_sysrtc.o: $(COPIED_SDK_PATH)/platform_core/platform/peripheral/src/sl_hal_sysrtc.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_core/platform/peripheral/src/sl_hal_sysrtc.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_core/platform/peripheral/src/sl_hal_sysrtc.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_core/platform/peripheral/src/sl_hal_sysrtc.d
OBJS += $(OUTPUT_DIR)/sdk/platform_core/platform/peripheral/src/sl_hal_sysrtc.o

$(OUTPUT_DIR)/sdk/platform_core/platform/peripheral/src/sl_hal_sysrtc_subsystem.o: $(COPIED_SDK_PATH)/platform_core/platform/peripheral/src/sl_hal_sysrtc_subsystem.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_core/platform/peripheral/src/sl_hal_sysrtc_subsystem.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_core/platform/peripheral/src/sl_hal_sysrtc_subsystem.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_core/platform/peripheral/src/sl_hal_sysrtc_subsystem.d
OBJS += $(OUTPUT_DIR)/sdk/platform_core/platform/peripheral/src/sl_hal_sysrtc_subsystem.o

$(OUTPUT_DIR)/sdk/platform_core/platform/peripheral/src/sl_hal_timer.o: $(COPIED_SDK_PATH)/platform_core/platform/peripheral/src/sl_hal_timer.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_core/platform/peripheral/src/sl_hal_timer.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_core/platform/peripheral/src/sl_hal_timer.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_core/platform/peripheral/src/sl_hal_timer.d
OBJS += $(OUTPUT_DIR)/sdk/platform_core/platform/peripheral/src/sl_hal_timer.o

$(OUTPUT_DIR)/sdk/platform_core/platform/service/cli/src/sl_cli.o: $(COPIED_SDK_PATH)/platform_core/platform/service/cli/src/sl_cli.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_core/platform/service/cli/src/sl_cli.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_core/platform/service/cli/src/sl_cli.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/cli/src/sl_cli.d
OBJS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/cli/src/sl_cli.o

$(OUTPUT_DIR)/sdk/platform_core/platform/service/cli/src/sl_cli_arguments.o: $(COPIED_SDK_PATH)/platform_core/platform/service/cli/src/sl_cli_arguments.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_core/platform/service/cli/src/sl_cli_arguments.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_core/platform/service/cli/src/sl_cli_arguments.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/cli/src/sl_cli_arguments.d
OBJS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/cli/src/sl_cli_arguments.o

$(OUTPUT_DIR)/sdk/platform_core/platform/service/cli/src/sl_cli_command.o: $(COPIED_SDK_PATH)/platform_core/platform/service/cli/src/sl_cli_command.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_core/platform/service/cli/src/sl_cli_command.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_core/platform/service/cli/src/sl_cli_command.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/cli/src/sl_cli_command.d
OBJS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/cli/src/sl_cli_command.o

$(OUTPUT_DIR)/sdk/platform_core/platform/service/cli/src/sl_cli_input.o: $(COPIED_SDK_PATH)/platform_core/platform/service/cli/src/sl_cli_input.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_core/platform/service/cli/src/sl_cli_input.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_core/platform/service/cli/src/sl_cli_input.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/cli/src/sl_cli_input.d
OBJS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/cli/src/sl_cli_input.o

$(OUTPUT_DIR)/sdk/platform_core/platform/service/cli/src/sl_cli_io.o: $(COPIED_SDK_PATH)/platform_core/platform/service/cli/src/sl_cli_io.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_core/platform/service/cli/src/sl_cli_io.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_core/platform/service/cli/src/sl_cli_io.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/cli/src/sl_cli_io.d
OBJS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/cli/src/sl_cli_io.o

$(OUTPUT_DIR)/sdk/platform_core/platform/service/cli/src/sl_cli_tokenize.o: $(COPIED_SDK_PATH)/platform_core/platform/service/cli/src/sl_cli_tokenize.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_core/platform/service/cli/src/sl_cli_tokenize.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_core/platform/service/cli/src/sl_cli_tokenize.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/cli/src/sl_cli_tokenize.d
OBJS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/cli/src/sl_cli_tokenize.o

$(OUTPUT_DIR)/sdk/platform_core/platform/service/clock_manager/src/sl_clock_manager.o: $(COPIED_SDK_PATH)/platform_core/platform/service/clock_manager/src/sl_clock_manager.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_core/platform/service/clock_manager/src/sl_clock_manager.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_core/platform/service/clock_manager/src/sl_clock_manager.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/clock_manager/src/sl_clock_manager.d
OBJS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/clock_manager/src/sl_clock_manager.o

$(OUTPUT_DIR)/sdk/platform_core/platform/service/clock_manager/src/sl_clock_manager_hal_s2.o: $(COPIED_SDK_PATH)/platform_core/platform/service/clock_manager/src/sl_clock_manager_hal_s2.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_core/platform/service/clock_manager/src/sl_clock_manager_hal_s2.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_core/platform/service/clock_manager/src/sl_clock_manager_hal_s2.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/clock_manager/src/sl_clock_manager_hal_s2.d
OBJS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/clock_manager/src/sl_clock_manager_hal_s2.o

$(OUTPUT_DIR)/sdk/platform_core/platform/service/clock_manager/src/sl_clock_manager_init.o: $(COPIED_SDK_PATH)/platform_core/platform/service/clock_manager/src/sl_clock_manager_init.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_core/platform/service/clock_manager/src/sl_clock_manager_init.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_core/platform/service/clock_manager/src/sl_clock_manager_init.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/clock_manager/src/sl_clock_manager_init.d
OBJS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/clock_manager/src/sl_clock_manager_init.o

$(OUTPUT_DIR)/sdk/platform_core/platform/service/clock_manager/src/sl_clock_manager_init_hal_s2.o: $(COPIED_SDK_PATH)/platform_core/platform/service/clock_manager/src/sl_clock_manager_init_hal_s2.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_core/platform/service/clock_manager/src/sl_clock_manager_init_hal_s2.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_core/platform/service/clock_manager/src/sl_clock_manager_init_hal_s2.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/clock_manager/src/sl_clock_manager_init_hal_s2.d
OBJS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/clock_manager/src/sl_clock_manager_init_hal_s2.o

$(OUTPUT_DIR)/sdk/platform_core/platform/service/device_init/src/sl_device_init_dcdc_s2.o: $(COPIED_SDK_PATH)/platform_core/platform/service/device_init/src/sl_device_init_dcdc_s2.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_core/platform/service/device_init/src/sl_device_init_dcdc_s2.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_core/platform/service/device_init/src/sl_device_init_dcdc_s2.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/device_init/src/sl_device_init_dcdc_s2.d
OBJS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/device_init/src/sl_device_init_dcdc_s2.o

$(OUTPUT_DIR)/sdk/platform_core/platform/service/device_init/src/sl_device_init_emu_s2.o: $(COPIED_SDK_PATH)/platform_core/platform/service/device_init/src/sl_device_init_emu_s2.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_core/platform/service/device_init/src/sl_device_init_emu_s2.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_core/platform/service/device_init/src/sl_device_init_emu_s2.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/device_init/src/sl_device_init_emu_s2.d
OBJS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/device_init/src/sl_device_init_emu_s2.o

$(OUTPUT_DIR)/sdk/platform_core/platform/service/device_manager/clocks/sl_device_clock_efr32xg25.o: $(COPIED_SDK_PATH)/platform_core/platform/service/device_manager/clocks/sl_device_clock_efr32xg25.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_core/platform/service/device_manager/clocks/sl_device_clock_efr32xg25.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_core/platform/service/device_manager/clocks/sl_device_clock_efr32xg25.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/device_manager/clocks/sl_device_clock_efr32xg25.d
OBJS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/device_manager/clocks/sl_device_clock_efr32xg25.o

$(OUTPUT_DIR)/sdk/platform_core/platform/service/device_manager/devices/sl_device_peripheral_hal_efr32xg25.o: $(COPIED_SDK_PATH)/platform_core/platform/service/device_manager/devices/sl_device_peripheral_hal_efr32xg25.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_core/platform/service/device_manager/devices/sl_device_peripheral_hal_efr32xg25.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_core/platform/service/device_manager/devices/sl_device_peripheral_hal_efr32xg25.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/device_manager/devices/sl_device_peripheral_hal_efr32xg25.d
OBJS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/device_manager/devices/sl_device_peripheral_hal_efr32xg25.o

$(OUTPUT_DIR)/sdk/platform_core/platform/service/device_manager/dma/sl_device_dma_s2.o: $(COPIED_SDK_PATH)/platform_core/platform/service/device_manager/dma/sl_device_dma_s2.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_core/platform/service/device_manager/dma/sl_device_dma_s2.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_core/platform/service/device_manager/dma/sl_device_dma_s2.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/device_manager/dma/sl_device_dma_s2.d
OBJS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/device_manager/dma/sl_device_dma_s2.o

$(OUTPUT_DIR)/sdk/platform_core/platform/service/device_manager/src/sl_device_clock.o: $(COPIED_SDK_PATH)/platform_core/platform/service/device_manager/src/sl_device_clock.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_core/platform/service/device_manager/src/sl_device_clock.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_core/platform/service/device_manager/src/sl_device_clock.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/device_manager/src/sl_device_clock.d
OBJS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/device_manager/src/sl_device_clock.o

$(OUTPUT_DIR)/sdk/platform_core/platform/service/device_manager/src/sl_device_dma.o: $(COPIED_SDK_PATH)/platform_core/platform/service/device_manager/src/sl_device_dma.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_core/platform/service/device_manager/src/sl_device_dma.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_core/platform/service/device_manager/src/sl_device_dma.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/device_manager/src/sl_device_dma.d
OBJS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/device_manager/src/sl_device_dma.o

$(OUTPUT_DIR)/sdk/platform_core/platform/service/device_manager/src/sl_device_gpio.o: $(COPIED_SDK_PATH)/platform_core/platform/service/device_manager/src/sl_device_gpio.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_core/platform/service/device_manager/src/sl_device_gpio.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_core/platform/service/device_manager/src/sl_device_gpio.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/device_manager/src/sl_device_gpio.d
OBJS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/device_manager/src/sl_device_gpio.o

$(OUTPUT_DIR)/sdk/platform_core/platform/service/device_manager/src/sl_device_peripheral.o: $(COPIED_SDK_PATH)/platform_core/platform/service/device_manager/src/sl_device_peripheral.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_core/platform/service/device_manager/src/sl_device_peripheral.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_core/platform/service/device_manager/src/sl_device_peripheral.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/device_manager/src/sl_device_peripheral.d
OBJS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/device_manager/src/sl_device_peripheral.o

$(OUTPUT_DIR)/sdk/platform_core/platform/service/interrupt_manager/src/sl_interrupt_manager_cortexm.o: $(COPIED_SDK_PATH)/platform_core/platform/service/interrupt_manager/src/sl_interrupt_manager_cortexm.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_core/platform/service/interrupt_manager/src/sl_interrupt_manager_cortexm.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_core/platform/service/interrupt_manager/src/sl_interrupt_manager_cortexm.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/interrupt_manager/src/sl_interrupt_manager_cortexm.d
OBJS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/interrupt_manager/src/sl_interrupt_manager_cortexm.o

$(OUTPUT_DIR)/sdk/platform_core/platform/service/iostream/src/sl_iostream.o: $(COPIED_SDK_PATH)/platform_core/platform/service/iostream/src/sl_iostream.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_core/platform/service/iostream/src/sl_iostream.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_core/platform/service/iostream/src/sl_iostream.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/iostream/src/sl_iostream.d
OBJS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/iostream/src/sl_iostream.o

$(OUTPUT_DIR)/sdk/platform_core/platform/service/iostream/src/sl_iostream_eusart.o: $(COPIED_SDK_PATH)/platform_core/platform/service/iostream/src/sl_iostream_eusart.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_core/platform/service/iostream/src/sl_iostream_eusart.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_core/platform/service/iostream/src/sl_iostream_eusart.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/iostream/src/sl_iostream_eusart.d
OBJS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/iostream/src/sl_iostream_eusart.o

$(OUTPUT_DIR)/sdk/platform_core/platform/service/iostream/src/sl_iostream_retarget_stdio.o: $(COPIED_SDK_PATH)/platform_core/platform/service/iostream/src/sl_iostream_retarget_stdio.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_core/platform/service/iostream/src/sl_iostream_retarget_stdio.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_core/platform/service/iostream/src/sl_iostream_retarget_stdio.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/iostream/src/sl_iostream_retarget_stdio.d
OBJS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/iostream/src/sl_iostream_retarget_stdio.o

$(OUTPUT_DIR)/sdk/platform_core/platform/service/iostream/src/sl_iostream_stdlib_config.o: $(COPIED_SDK_PATH)/platform_core/platform/service/iostream/src/sl_iostream_stdlib_config.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_core/platform/service/iostream/src/sl_iostream_stdlib_config.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_core/platform/service/iostream/src/sl_iostream_stdlib_config.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/iostream/src/sl_iostream_stdlib_config.d
OBJS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/iostream/src/sl_iostream_stdlib_config.o

$(OUTPUT_DIR)/sdk/platform_core/platform/service/iostream/src/sl_iostream_uart.o: $(COPIED_SDK_PATH)/platform_core/platform/service/iostream/src/sl_iostream_uart.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_core/platform/service/iostream/src/sl_iostream_uart.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_core/platform/service/iostream/src/sl_iostream_uart.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/iostream/src/sl_iostream_uart.d
OBJS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/iostream/src/sl_iostream_uart.o

$(OUTPUT_DIR)/sdk/platform_core/platform/service/memory_manager/src/sl_memory_manager_region.o: $(COPIED_SDK_PATH)/platform_core/platform/service/memory_manager/src/sl_memory_manager_region.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_core/platform/service/memory_manager/src/sl_memory_manager_region.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_core/platform/service/memory_manager/src/sl_memory_manager_region.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/memory_manager/src/sl_memory_manager_region.d
OBJS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/memory_manager/src/sl_memory_manager_region.o

$(OUTPUT_DIR)/sdk/platform_core/platform/service/mpu/src/sl_mpu_s2.o: $(COPIED_SDK_PATH)/platform_core/platform/service/mpu/src/sl_mpu_s2.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_core/platform/service/mpu/src/sl_mpu_s2.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_core/platform/service/mpu/src/sl_mpu_s2.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/mpu/src/sl_mpu_s2.d
OBJS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/mpu/src/sl_mpu_s2.o

$(OUTPUT_DIR)/sdk/platform_core/platform/service/sleeptimer/src/sl_sleeptimer.o: $(COPIED_SDK_PATH)/platform_core/platform/service/sleeptimer/src/sl_sleeptimer.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_core/platform/service/sleeptimer/src/sl_sleeptimer.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_core/platform/service/sleeptimer/src/sl_sleeptimer.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/sleeptimer/src/sl_sleeptimer.d
OBJS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/sleeptimer/src/sl_sleeptimer.o

$(OUTPUT_DIR)/sdk/platform_core/platform/service/sleeptimer/src/sl_sleeptimer_hal_burtc.o: $(COPIED_SDK_PATH)/platform_core/platform/service/sleeptimer/src/sl_sleeptimer_hal_burtc.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_core/platform/service/sleeptimer/src/sl_sleeptimer_hal_burtc.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_core/platform/service/sleeptimer/src/sl_sleeptimer_hal_burtc.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/sleeptimer/src/sl_sleeptimer_hal_burtc.d
OBJS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/sleeptimer/src/sl_sleeptimer_hal_burtc.o

$(OUTPUT_DIR)/sdk/platform_core/platform/service/sleeptimer/src/sl_sleeptimer_hal_sysrtc.o: $(COPIED_SDK_PATH)/platform_core/platform/service/sleeptimer/src/sl_sleeptimer_hal_sysrtc.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_core/platform/service/sleeptimer/src/sl_sleeptimer_hal_sysrtc.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_core/platform/service/sleeptimer/src/sl_sleeptimer_hal_sysrtc.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/sleeptimer/src/sl_sleeptimer_hal_sysrtc.d
OBJS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/sleeptimer/src/sl_sleeptimer_hal_sysrtc.o

$(OUTPUT_DIR)/sdk/platform_core/platform/service/sleeptimer/src/sl_sleeptimer_hal_timer.o: $(COPIED_SDK_PATH)/platform_core/platform/service/sleeptimer/src/sl_sleeptimer_hal_timer.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_core/platform/service/sleeptimer/src/sl_sleeptimer_hal_timer.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_core/platform/service/sleeptimer/src/sl_sleeptimer_hal_timer.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/sleeptimer/src/sl_sleeptimer_hal_timer.d
OBJS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/sleeptimer/src/sl_sleeptimer_hal_timer.o

$(OUTPUT_DIR)/sdk/platform_core/platform/service/udelay/src/sl_udelay.o: $(COPIED_SDK_PATH)/platform_core/platform/service/udelay/src/sl_udelay.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_core/platform/service/udelay/src/sl_udelay.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_core/platform/service/udelay/src/sl_udelay.c
CDEPS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/udelay/src/sl_udelay.d
OBJS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/udelay/src/sl_udelay.o

$(OUTPUT_DIR)/sdk/platform_core/platform/service/udelay/src/sl_udelay_armv6m_gcc.o: $(COPIED_SDK_PATH)/platform_core/platform/service/udelay/src/sl_udelay_armv6m_gcc.S
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/platform_core/platform/service/udelay/src/sl_udelay_armv6m_gcc.S'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(ASMFLAGS) -c -o $@ $(COPIED_SDK_PATH)/platform_core/platform/service/udelay/src/sl_udelay_armv6m_gcc.S
ASMDEPS_S += $(OUTPUT_DIR)/sdk/platform_core/platform/service/udelay/src/sl_udelay_armv6m_gcc.d
OBJS += $(OUTPUT_DIR)/sdk/platform_core/platform/service/udelay/src/sl_udelay_armv6m_gcc.o

$(OUTPUT_DIR)/sdk/printf/printf.o: $(COPIED_SDK_PATH)/printf/printf.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/printf/printf.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/printf/printf.c
CDEPS += $(OUTPUT_DIR)/sdk/printf/printf.d
OBJS += $(OUTPUT_DIR)/sdk/printf/printf.o

$(OUTPUT_DIR)/sdk/printf/src/iostream_printf.o: $(COPIED_SDK_PATH)/printf/src/iostream_printf.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/printf/src/iostream_printf.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/printf/src/iostream_printf.c
CDEPS += $(OUTPUT_DIR)/sdk/printf/src/iostream_printf.d
OBJS += $(OUTPUT_DIR)/sdk/printf/src/iostream_printf.o

$(OUTPUT_DIR)/sdk/rail_library/plugin/sl_rail_util_pa_conversions/sl_rail_util_pa_conversions.o: $(COPIED_SDK_PATH)/rail_library/plugin/sl_rail_util_pa_conversions/sl_rail_util_pa_conversions.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/rail_library/plugin/sl_rail_util_pa_conversions/sl_rail_util_pa_conversions.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/rail_library/plugin/sl_rail_util_pa_conversions/sl_rail_util_pa_conversions.c
CDEPS += $(OUTPUT_DIR)/sdk/rail_library/plugin/sl_rail_util_pa_conversions/sl_rail_util_pa_conversions.d
OBJS += $(OUTPUT_DIR)/sdk/rail_library/plugin/sl_rail_util_pa_conversions/sl_rail_util_pa_conversions.o

$(OUTPUT_DIR)/sdk/rail_library/plugin/sl_rail_util_pa_conversions/sl_rail_util_pa_tables.o: $(COPIED_SDK_PATH)/rail_library/plugin/sl_rail_util_pa_conversions/sl_rail_util_pa_tables.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/rail_library/plugin/sl_rail_util_pa_conversions/sl_rail_util_pa_tables.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/rail_library/plugin/sl_rail_util_pa_conversions/sl_rail_util_pa_tables.c
CDEPS += $(OUTPUT_DIR)/sdk/rail_library/plugin/sl_rail_util_pa_conversions/sl_rail_util_pa_tables.d
OBJS += $(OUTPUT_DIR)/sdk/rail_library/plugin/sl_rail_util_pa_conversions/sl_rail_util_pa_tables.o

$(OUTPUT_DIR)/sdk/rail_library/plugin/sl_rail_util_sfm_sequencer/sl_rail_util_sfm_sequencer.o: $(COPIED_SDK_PATH)/rail_library/plugin/sl_rail_util_sfm_sequencer/sl_rail_util_sfm_sequencer.c
	@$(POSIX_TOOL_PATH)echo 'Building $(COPIED_SDK_PATH)/rail_library/plugin/sl_rail_util_sfm_sequencer/sl_rail_util_sfm_sequencer.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(COPIED_SDK_PATH)/rail_library/plugin/sl_rail_util_sfm_sequencer/sl_rail_util_sfm_sequencer.c
CDEPS += $(OUTPUT_DIR)/sdk/rail_library/plugin/sl_rail_util_sfm_sequencer/sl_rail_util_sfm_sequencer.d
OBJS += $(OUTPUT_DIR)/sdk/rail_library/plugin/sl_rail_util_sfm_sequencer/sl_rail_util_sfm_sequencer.o

$(OUTPUT_DIR)/project/autogen/rail_config.o: autogen/rail_config.c
	@$(POSIX_TOOL_PATH)echo 'Building autogen/rail_config.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ autogen/rail_config.c
CDEPS += $(OUTPUT_DIR)/project/autogen/rail_config.d
OBJS += $(OUTPUT_DIR)/project/autogen/rail_config.o

$(OUTPUT_DIR)/project/autogen/sl_cli_command_table.o: autogen/sl_cli_command_table.c
	@$(POSIX_TOOL_PATH)echo 'Building autogen/sl_cli_command_table.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ autogen/sl_cli_command_table.c
CDEPS += $(OUTPUT_DIR)/project/autogen/sl_cli_command_table.d
OBJS += $(OUTPUT_DIR)/project/autogen/sl_cli_command_table.o

$(OUTPUT_DIR)/project/autogen/sl_cli_instances.o: autogen/sl_cli_instances.c
	@$(POSIX_TOOL_PATH)echo 'Building autogen/sl_cli_instances.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ autogen/sl_cli_instances.c
CDEPS += $(OUTPUT_DIR)/project/autogen/sl_cli_instances.d
OBJS += $(OUTPUT_DIR)/project/autogen/sl_cli_instances.o

$(OUTPUT_DIR)/project/autogen/sl_i2cspm_init.o: autogen/sl_i2cspm_init.c
	@$(POSIX_TOOL_PATH)echo 'Building autogen/sl_i2cspm_init.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ autogen/sl_i2cspm_init.c
CDEPS += $(OUTPUT_DIR)/project/autogen/sl_i2cspm_init.d
OBJS += $(OUTPUT_DIR)/project/autogen/sl_i2cspm_init.o

$(OUTPUT_DIR)/project/autogen/sl_iostream_handles.o: autogen/sl_iostream_handles.c
	@$(POSIX_TOOL_PATH)echo 'Building autogen/sl_iostream_handles.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ autogen/sl_iostream_handles.c
CDEPS += $(OUTPUT_DIR)/project/autogen/sl_iostream_handles.d
OBJS += $(OUTPUT_DIR)/project/autogen/sl_iostream_handles.o

$(OUTPUT_DIR)/project/autogen/sl_iostream_init_eusart_instances.o: autogen/sl_iostream_init_eusart_instances.c
	@$(POSIX_TOOL_PATH)echo 'Building autogen/sl_iostream_init_eusart_instances.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ autogen/sl_iostream_init_eusart_instances.c
CDEPS += $(OUTPUT_DIR)/project/autogen/sl_iostream_init_eusart_instances.d
OBJS += $(OUTPUT_DIR)/project/autogen/sl_iostream_init_eusart_instances.o

$(OUTPUT_DIR)/project/autogen/sl_simple_button_instances.o: autogen/sl_simple_button_instances.c
	@$(POSIX_TOOL_PATH)echo 'Building autogen/sl_simple_button_instances.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ autogen/sl_simple_button_instances.c
CDEPS += $(OUTPUT_DIR)/project/autogen/sl_simple_button_instances.d
OBJS += $(OUTPUT_DIR)/project/autogen/sl_simple_button_instances.o

$(OUTPUT_DIR)/project/autogen/sli_cli_hooks.o: autogen/sli_cli_hooks.c
	@$(POSIX_TOOL_PATH)echo 'Building autogen/sli_cli_hooks.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ autogen/sli_cli_hooks.c
CDEPS += $(OUTPUT_DIR)/project/autogen/sli_cli_hooks.d
OBJS += $(OUTPUT_DIR)/project/autogen/sli_cli_hooks.o

# Automatically-generated Simplicity Studio Metadata
# Please do not edit or delete these lines!
# SIMPLICITY_STUDIO_METADATA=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END_SIMPLICITY_STUDIO_METADATA
# END OF METADATA