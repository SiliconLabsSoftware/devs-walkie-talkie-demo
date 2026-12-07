#/***************************************************************************//**
# * @file Makefile
# * @brief Buildscript for automated/precompiled builds
# *******************************************************************************
# * # License
# * <b>Copyright 2020 Silicon Laboratories Inc. www.silabs.com</b>
# *******************************************************************************
# *
# * SPDX-License-Identifier: LicenseRef-MSLA
# *
# * The licensor of this software is Silicon Laboratories Inc. Your use of this
# * software is governed by the terms of Silicon Labs Master Software License
# * Agreement (MSLA) available at
# * www.silabs.com/about-us/legal/master-software-license-agreement. This
# * software is distributed to you in Source Code format and is governed by the
# * sections of the MSLA applicable to Source Code.
# *
# ******************************************************************************/

PROJECTNAME         := kittietalk

OPUS_VERSION        := 1.6.1

BUILD_DIR           := build
CPPCHECK            ?= cppcheck
TIDY                ?= clang-tidy
COPY                ?= cp -af
TARGET              ?= arm-none-eabi
TOOLCHAIN_DIR       ?= $(ARM_GCC_DIR)

ifeq ($(BUILD_TYPE),)
override BUILD_TYPE := RELEASE
endif

ifeq ($(BUILD_VARIANT),)
override BUILD_VARIANT := DEFAULT
endif

ifeq ($(ARM_GCC_DIR),)
override ARM_GCC_DIR := /ucrt64
endif

# Architecture directories
BUILD_ARCH          ?= efr32

OUTPUT_DIR          := $(BUILD_DIR)/$(BUILD_ARCH)/$(BUILD_TYPE)/$(BUILD_VARIANT)

ifeq ($(INSTALL_DIR),)
override INSTALL_DIR := $(OUTPUT_DIR)
endif

ifneq ($(findstring tidy,$(MAKECMDGOALS)),)
override TOOLCHAIN  := clang
endif

ifndef TOOLCHAIN
TOOLCHAIN           := $(TARGET)-
endif

ifneq ($(TOOLCHAIN),clang)
CROSS_CPP           ?= $(TOOLCHAIN_DIR)/bin/$(TOOLCHAIN)cpp
CROSS_CC            ?= $(TOOLCHAIN_DIR)/bin/$(TOOLCHAIN)gcc
CROSS_CXX           ?= $(TOOLCHAIN_DIR)/bin/$(TOOLCHAIN)g++
CROSS_AS            ?= $(TOOLCHAIN_DIR)/bin/$(TOOLCHAIN)as
CROSS_AR            ?= $(TOOLCHAIN_DIR)/bin/$(TOOLCHAIN)ar
CROSS_LD            ?= $(TOOLCHAIN_DIR)/bin/$(TOOLCHAIN)gcc
CROSS_RANLIB        ?= $(TOOLCHAIN_DIR)/bin/$(TOOLCHAIN)ranlib
CROSS_NM            ?= $(TOOLCHAIN_DIR)/bin/$(TOOLCHAIN)nm
CROSS_SIZE          ?= $(TOOLCHAIN_DIR)/bin/$(TOOLCHAIN)size
CROSS_STRIP         ?= $(TOOLCHAIN_DIR)/bin/$(TOOLCHAIN)strip
CROSS_OBJCOPY       ?= $(TOOLCHAIN_DIR)/bin/$(TOOLCHAIN)objcopy
else
CROSS_CPP           ?= clang-cpp
CROSS_CC            ?= clang
CROSS_CXX           ?= clang++
CROSS_AS            ?= clang
CROSS_AR            ?= llvm-ar
CROSS_LD            ?= clang
CROSS_RANLIB        ?= llvm-ranlib
CROSS_NM            ?= llvm-nm
CROSS_SIZE          ?= llvm-size
CROSS_STRIP         ?= llvm-strip
CROSS_OBJCOPY       ?= llvm-objcopy
endif

CROSS_SYSROOT       ?= $(TOOLCHAIN_DIR)/$(TARGET)

RESOURCE_PYTHON     ?= python3
RESOURCE_GENERATOR  := ../../common/build/generate_embedded_resources.py
RESOURCE_SOURCE     := autogen/embedded_resources.S
RESOURCE_HEADER     := autogen/embedded_resources.h

# Stack and submodule directories
GLOBAL_SDK_DIR      ?= simplicity_sdk_2025.12.3

SOURCE_FILES_APP    := \
	UI/sprite_left_eye_1_center.c \
	UI/sprite_left_eye_1_left.c \
	UI/sprite_left_eye_1_right.c \
	UI/sprite_left_eye_2_center.c \
	UI/sprite_left_eye_2_left.c \
	UI/sprite_left_eye_2_right.c \
	UI/sprite_left_eye_3_center.c \
	UI/sprite_left_eye_3_left.c \
	UI/sprite_left_eye_3_right.c \
	UI/sprite_left_eye_4_center.c \
	UI/sprite_left_eye_4_left.c \
	UI/sprite_left_eye_4_right.c \
	UI/sprite_left_eye_5_center.c \
	UI/sprite_left_eye_5_left.c \
	UI/sprite_left_eye_5_right.c \
	UI/sprite_left_whisker_base.c \
	UI/sprite_left_whisker_1_x0.c \
	UI/sprite_left_whisker_2_x0.c \
	UI/sprite_left_whisker_3_x0.c \
	UI/sprite_left_whisker_4_x0.c \
	UI/sprite_left_whisker_5_x0.c \
	UI/sprite_left_whisker_1_5x.c \
	UI/sprite_left_whisker_2_5x.c \
	UI/sprite_left_whisker_3_5x.c \
	UI/sprite_left_whisker_4_5x.c \
	UI/sprite_left_whisker_5_5x.c \
	UI/sprite_nose_normal.c \
	UI/sprite_nose_pressed.c \
	UI/sprite_right_eye_1_center.c \
	UI/sprite_right_eye_1_left.c \
	UI/sprite_right_eye_1_right.c \
	UI/sprite_right_eye_2_center.c \
	UI/sprite_right_eye_2_left.c \
	UI/sprite_right_eye_2_right.c \
	UI/sprite_right_eye_3_center.c \
	UI/sprite_right_eye_3_left.c \
	UI/sprite_right_eye_3_right.c \
	UI/sprite_right_eye_4_center.c \
	UI/sprite_right_eye_4_left.c \
	UI/sprite_right_eye_4_right.c \
	UI/sprite_right_eye_5_center.c \
	UI/sprite_right_eye_5_left.c \
	UI/sprite_right_eye_5_right.c \
	UI/sprite_right_whisker_base.c \
	UI/sprite_right_whisker_1_x0.c \
	UI/sprite_right_whisker_2_x0.c \
	UI/sprite_right_whisker_3_x0.c \
	UI/sprite_right_whisker_4_x0.c \
	UI/sprite_right_whisker_5_x0.c \
	UI/sprite_right_whisker_1_5x.c \
	UI/sprite_right_whisker_2_5x.c \
	UI/sprite_right_whisker_3_5x.c \
	UI/sprite_right_whisker_4_5x.c \
	UI/sprite_right_whisker_5_5x.c \
	UI/sprite_tongue_center.c \
	UI/sprite_tongue_left.c \
	UI/sprite_tongue_right.c \
	UI/sprite_number_0.c \
	UI/sprite_number_1.c \
	UI/sprite_number_2.c \
	UI/sprite_number_3.c \
	UI/sprite_number_4.c \
	UI/sprite_number_5.c \
	UI/sprite_number_6.c \
	UI/sprite_number_7.c \
	UI/sprite_number_8.c \
	UI/sprite_number_9.c \
	UI/catface.c \
	UI/render.c \
	UI/sequencer.c \
	../../common/src/common.c \
	../../common/src/wake_lock.c \
	../../common/src/lqueue.c \
	../../common/src/opuscodec.c \
	../../common/src/opuscustomcodec.c \
	../../common/src/dma_driver.c \
	../../common/src/audiobuf.c \
	../../common/src/asrc.c \
	../../common/src/sine_table.c \
	../../common/src/audio_tone.c \
	../../common/src/i2s.c \
	../../common/src/spi2s.c \
	../../common/src/i2scodec.c \
	../../common/src/phy.c \
	../../common/src/volume_control.c \
	../../common/src/i2scodec_cli.c \
	../../common/src/tas2505.c \
	../../common/src/max9867.c \
	../../common/src/radio.c \
	../../common/src/gc9a01.c \
	../../common/src/dlct13cds1.c \
	../../common/src/disp_cli.c \
	../../common/src/btn.c \
	../../common/src/bkl_timer.c \
	../../common/src/channel_control.c \
	../../common/src/radio_cli.c \
	../../common/src/bcast_cli.c \
	../../common/src/atest.c \
	../../common/src/rec.c \
	../../common/src/loopback.c \
	../../common/src/mod_player.c \
	../../common/src/bcast_transmitter.c \
	../../common/src/bcast_receiver.c \
	../../common/src/transmitter.c \
	../../common/src/receiver.c \
	../../common/src/bench.c \
	../../common/src/level_test.c \
	phy_table.c \
	pushtotalk.c \
	channel_buttons.c \
	volume_buttons.c \
	power_control.c \
	main.c

SOURCE_FILES_GEN    := \
	autogen/sl_iostream_init_eusart_instances.c \
	autogen/sl_iostream_handles.c \
	autogen/sli_cli_hooks.c \
	autogen/sl_cli_instances.c \
	autogen/sl_cli_command_table.c \
	autogen/sl_i2cspm_init.c \
	autogen/rail_config.c \
	autogen/sl_rail_util_callbacks.c

RESOURCE_MANIFEST   := embedded_resources.toml

SOURCE_FILES_RES    := $(RESOURCE_SOURCE)

SOURCE_FILES        := \
	$(SOURCE_FILES_RES) \
	$(SOURCE_FILES_APP) \
	$(SOURCE_FILES_GEN)

SOURCE_INCLUDE_DIRS := \
	. \
	config \
	config/rail \
	autogen \
	../../third_party/opus-$(OPUS_VERSION) \
	../../third_party/include \
	../../common/inc

SOURCE_DIRS         := \
	../../third_party/opus-$(OPUS_VERSION)/celt/arm \
	../../third_party/opus-$(OPUS_VERSION)/celt \
	../../third_party/opus-$(OPUS_VERSION)/silk/fixed/arm \
	../../third_party/opus-$(OPUS_VERSION)/silk/fixed \
	../../third_party/opus-$(OPUS_VERSION)/silk/float \
	../../third_party/opus-$(OPUS_VERSION)/silk/arm \
	../../third_party/opus-$(OPUS_VERSION)/silk \
	../../third_party/opus-$(OPUS_VERSION)/src \
	../../third_party/opus-$(OPUS_VERSION) \
	../../third_party/hxcmod

EXTRA_INCLUDE_FILES :=

DEFINES             := \
	EFR32FG28B322F1024IM68=1 \
	SL_CODE_COMPONENT_SYSTEM=system \
	SL_APP_PROPERTIES=1 \
	HARDWARE_BOARD_SUPPORTS_3_RF_BANDS=1 \
	HARDWARE_BOARD_SUPPORTS_RF_BAND_2400=1 \
	HARDWARE_BOARD_SUPPORTS_RF_BAND_868=1 \
	HARDWARE_BOARD_SUPPORTS_RF_BAND_915=1 \
	HFXO_FREQ=39000000 \
	SL_CLOCK_MANAGER_AUTO_BAND_VALID=1 \
	SL_CODE_COMPONENT_CLOCK_MANAGER=clock_manager \
	configNUM_SDK_THREAD_LOCAL_STORAGE_POINTERS=2 \
	SL_COMPONENT_CATALOG_PRESENT=1 \
	SL_CODE_COMPONENT_DEVICE_PERIPHERAL=device_peripheral \
	SL_CODE_COMPONENT_DMADRV=dmadrv \
	SL_CODE_COMPONENT_GPIO=gpio \
	SL_CODE_COMPONENT_HAL_COMMON=hal_common \
	SL_CODE_COMPONENT_HAL_GPIO=hal_gpio \
	SL_CODE_COMPONENT_HAL_LDMA=hal_ldma \
	SL_CODE_COMPONENT_HAL_SYSRTC=hal_sysrtc \
	SL_CODE_COMPONENT_INTERRUPT_MANAGER=interrupt_manager \
	CMSIS_NVIC_VIRTUAL=1 \
	CMSIS_NVIC_VIRTUAL_HEADER_FILE='"cmsis_nvic_virtual.h"' \
	MBEDTLS_CONFIG_FILE='<sl_mbedtls_config.h>' \
	SL_CODE_COMPONENT_MEMORY_MANAGER=memory_manager \
	MBEDTLS_PSA_CRYPTO_CONFIG_FILE='<psa_crypto_config.h>' \
	SL_RAIL_LIB_MULTIPROTOCOL_SUPPORT=0 \
	SL_CODE_COMPONENT_SE_MANAGER=se_manager \
	SL_CODE_COMPONENT_CORE=core \
	SL_RAIL_UTIL_PA_CONFIG_HEADER='<sl_rail_util_pa_config.h>' \
	SL_RAIL_UTIL_PA_PLUGIN_HEADER='<sl_rail_util_pa_conversions.h>' \
	SL_RAIL_UTIL_PA_TABLES_CONFIG_HEADER='<sl_rail_util_pa_tables_config.h>' \
	SL_CODE_COMPONENT_SLEEPTIMER=sleeptimer \
	SL_CODE_COMPONENT_PSEC_OSAL=psec_osal \
	HAVE_CONFIG_H=1 \
	HXCMOD_MOD_FILE_IN_ROM

LINKER_DEFINES      :=

STACK_LINKER_SCRIPT := \
	autogen/linkerfile.ld

CROSS_CFLAGS_CORE   := \
	-mcpu=cortex-m33 \
	-mtune=cortex-m33 \
	-mthumb \
	-mfpu=fpv5-sp-d16 \
	-mfloat-abi=hard \
	-mno-long-calls \
	-mcmse

CROSS_ASFLAGS_CORE  := \
	-mcpu=cortex-m33 \
	-mtune=cortex-m33 \
	-mthumb \
	-mfpu=fpv5-sp-d16 \
	-mfloat-abi=hard \
	-mno-long-calls \
	-mcmse

CROSS_CFLAGS_COMMON := \
	-std=c18 \
	-g3 \
	-gdwarf-4 \
	-fno-builtin-printf \
	-fno-builtin-sprintf \
	-fno-lto \
	-Wall \
	-Wextra \
	-fmessage-length=0 \
	-ffunction-sections \
	-fdata-sections \
	-fno-delete-null-pointer-checks \
	-funwind-tables \
	-fasynchronous-unwind-tables \
	-fno-dwarf2-cfi-asm \
	-pedantic \
	-Wdouble-promotion \
	-Wformat=2 \
	-Wmisleading-indentation \
	-Wstrict-aliasing \
	-Warray-bounds \
	-Wfloat-equal \
	-Wshadow \
	-Wpedantic \
	-Wcast-qual \
	-Wcast-align \
	-Wconversion \
	-Wsign-conversion \
	-Wformat-signedness \
	-Wfloat-equal

ifeq ($(TOOLCHAIN),clang)
CROSS_CFLAGS_COMMON += \
	--target=$(TARGET) \
	--sysroot=$(CROSS_SYSROOT)
else
CROSS_CFLAGS_COMMON += \
	-fno-tree-loop-distribute-patterns \
	-fvar-tracking-assignments \
	-Wformat-overflow=2 \
	-Wformat-truncation=2 \
	-Wmultistatement-macros \
	-Wsuggest-attribute=pure \
	-Wsuggest-attribute=const \
	-Wsuggest-attribute=malloc \
	-Wsuggest-attribute=format \
	-Wvla-parameter \
	-Warray-parameter \
	-Wduplicated-branches \
	-Wduplicated-cond \
	-Wtrampolines \
	-Warith-conversion \
	-Wlogical-op
endif

CROSS_CFLAGS_SDK     := \
	-Wno-unused-function \
	-Wno-pedantic \
	-Wno-sign-conversion \
	-Wno-cast-align \
	-Wno-cast-qual \
	-Wno-conversion

ifneq ($(TOOLCHAIN),clang)
CROSS_CFLAGS_SDK     += \
	-Wno-suggest-attribute=const \
	-Wno-suggest-attribute=pure \
	-Wno-duplicated-branches \
	-Wno-arith-conversion
endif

CROSS_ASFLAGS_COMMON := \
	-g3 \
	-gdwarf-4 \
	-fno-lto \
	-Wall \
	-Wextra \
	-fmessage-length=0

ifeq ($(TOOLCHAIN),clang)
CROSS_ASFLAGS_COMMON += \
	--target=$(TARGET) \
	--sysroot=$(CROSS_SYSROOT)
endif

CROSS_CFLAGS_RELEASE := \
	-D_FORTIFY_SOURCE=1 \
	-O2 \
	-fomit-frame-pointer

ifneq ($(TOOLCHAIN),clang)
CROSS_CFLAGS_RELEASE += \
	-floop-interchange \
	-fpredictive-commoning \
	-fsplit-loops \
	-fsplit-paths \
	-fstdarg-opt \
	-ftree-partial-pre \
	-fgcse-after-reload \
	-fivopts \
	-frename-registers \
	-funswitch-loops \
	-fipa-cp-clone \
	-floop-unroll-and-jam \
	-fpeel-loops \
	-ftree-loop-distribution \
	-fversion-loops-for-strides
endif

CROSS_CFLAGS_DEBUG  := \
	-D_FORTIFY_SOURCE=2 \
	-Og \
	-mtpcs-frame \
	-mtpcs-leaf-frame \
	-fno-omit-frame-pointer \
	-fno-optimize-sibling-calls \
	-mno-sched-prolog

CROSS_CFLAGS_DEFAULT :=

CROSS_CFLAGS_ASAN   := \
	-fsanitize=address \
	-fsanitize=pointer-compare \
	-fsanitize=pointer-subtract \
	-fsanitize=leak

CROSS_CFLAGS_UBSAN  := \
	-fsanitize=undefined \
	-fsanitize=shift \
	-fsanitize=shift-exponent \
	-fsanitize=shift-base \
	-fsanitize=integer-divide-by-zero \
	-fsanitize=unreachable \
	-fsanitize=vla-bound \
	-fsanitize=null \
	-fsanitize=return \
	-fsanitize=signed-integer-overflow \
	-fsanitize=bounds \
	-fsanitize=alignment \
	-fsanitize=object-size \
	-fsanitize=float-divide-by-zero \
	-fsanitize=float-cast-overflow \
	-fsanitize=bool \
	-fsanitize=enum \
	-fsanitize=pointer-overflow \
	-fsanitize-trap=all \
	-fno-sanitize-recover=all \
	-fsanitize-undefined-trap-on-error

ifneq ($(TOOLCHAIN),clang)
CROSS_CFLAGS_UBSAN    += \
	-fsanitize=bounds-strict
endif

CROSS_CFLAGS_ANALYZER := \
	-fanalyzer \
	-Wanalyzer-too-complex

CROSS_LDFLAGS       := \
	-T$(STACK_LINKER_SCRIPT) \
	-Wl,--gc-sections \
	-Wl,--no-warn-rwx-segments \
	$(foreach def,$(LINKER_DEFINES),-Wl,--defsym=$(def))
# -u _printf_float

ifneq ($(TOOLCHAIN),clang)
CROSS_LDFLAGS       += \
	--specs=nano.specs
else
# THIS DOES NOT WORK YET, THERE'S NO COMPILER_RT FOR ARM IN MSYS2, MUST BE COMPILED BEFOREHAND
# https://llvm.org/docs/HowToCrossCompileBuiltinsOnArm.html
CROSS_LDFLAGS       += \
	--ld-path=$(TOOLCHAIN_DIR)/bin/$(TARGET)-ld
endif

STACK_INCLUDE_DIRS  := \
	$(GLOBAL_SDK_DIR)/devices/platform/Device/SiliconLabs/EFR32FG28/Include \
	$(GLOBAL_SDK_DIR)/platform_common/platform/common/inc \
	$(GLOBAL_SDK_DIR)/bootloader_interface/platform/bootloader \
	$(GLOBAL_SDK_DIR)/bootloader_interface/platform/bootloader/api \
	$(GLOBAL_SDK_DIR)/bootloader_interface/platform/bootloader/core/flash \
	$(GLOBAL_SDK_DIR)/platform_core/platform/service/cli/inc \
	$(GLOBAL_SDK_DIR)/platform_core/platform/service/cli/src \
	$(GLOBAL_SDK_DIR)/platform_core/platform/service/clock_manager/inc \
	$(GLOBAL_SDK_DIR)/platform_core/platform/service/clock_manager/src \
	$(GLOBAL_SDK_DIR)/cmsis/Core/Include \
	$(GLOBAL_SDK_DIR)/platform_core/platform/driver/debug/inc \
	$(GLOBAL_SDK_DIR)/platform_core/platform/service/device_manager/inc \
	$(GLOBAL_SDK_DIR)/platform_core/platform/service/device_init/inc \
	$(GLOBAL_SDK_DIR)/platform_core/platform/emdrv/dmadrv/inc \
	$(GLOBAL_SDK_DIR)/platform_core/platform/emdrv/dmadrv/inc/s2_signals \
	$(GLOBAL_SDK_DIR)/platform_core/platform/emdrv/common/inc \
	$(GLOBAL_SDK_DIR)/platform_core/platform/emlib/inc \
	$(GLOBAL_SDK_DIR)/platform_core/platform/common/errno_error_codes/inc \
	$(GLOBAL_SDK_DIR)/platform_core/platform/driver/gpio/inc \
	$(GLOBAL_SDK_DIR)/platform_core/platform/peripheral/inc \
	$(GLOBAL_SDK_DIR)/platform_core/platform/driver/i2c/inc \
	$(GLOBAL_SDK_DIR)/platform_core/platform/driver/i2c/src \
	$(GLOBAL_SDK_DIR)/platform_core/platform/driver/i2cspm/inc \
	$(GLOBAL_SDK_DIR)/platform_core/platform/service/interrupt_manager/inc \
	$(GLOBAL_SDK_DIR)/platform_core/platform/service/interrupt_manager/src \
	$(GLOBAL_SDK_DIR)/platform_core/platform/service/interrupt_manager/inc/arm \
	$(GLOBAL_SDK_DIR)/platform_core/platform/service/iostream/inc \
	$(GLOBAL_SDK_DIR)/security_mbedtls/platform/security/sl_component/sl_mbedtls_support/config \
	$(GLOBAL_SDK_DIR)/security_mbedtls_source/include \
	$(GLOBAL_SDK_DIR)/security_mbedtls/platform/security/sl_component/sl_mbedtls_support/inc \
	$(GLOBAL_SDK_DIR)/security_mbedtls_source/library \
	$(GLOBAL_SDK_DIR)/platform_core/platform/service/memory_manager/inc \
	$(GLOBAL_SDK_DIR)/platform_core/platform/service/memory_manager/src \
	$(GLOBAL_SDK_DIR)/platform_core/platform/service/mpu/inc \
	$(GLOBAL_SDK_DIR)/platform_core/platform/emdrv/nvm3/inc \
	$(GLOBAL_SDK_DIR)/platform_core/platform/emdrv/nvm3/config \
	$(GLOBAL_SDK_DIR)/printf \
	$(GLOBAL_SDK_DIR)/printf/inc \
	$(GLOBAL_SDK_DIR)/security_mbedtls/platform/security/sl_component/sl_psa_driver/inc \
	$(GLOBAL_SDK_DIR)/rail_library/common \
	$(GLOBAL_SDK_DIR)/rail_library/protocol/ble \
	$(GLOBAL_SDK_DIR)/rail_library/protocol/ieee802154 \
	$(GLOBAL_SDK_DIR)/rail_library/protocol/wmbus \
	$(GLOBAL_SDK_DIR)/rail_library/protocol/zwave \
	$(GLOBAL_SDK_DIR)/rail_library/chip/efr32/efr32xg2x \
	$(GLOBAL_SDK_DIR)/rail_library/protocol/sidewalk \
	$(GLOBAL_SDK_DIR)/security_se_manager/platform/security/sl_component/se_manager/inc \
	$(GLOBAL_SDK_DIR)/platform_core/platform/common/inc \
	$(GLOBAL_SDK_DIR)/rail_library/plugin/sl_rail_util_callbacks \
	$(GLOBAL_SDK_DIR)/rail_library/plugin/sl_rail_util_compatible_pa \
	$(GLOBAL_SDK_DIR)/rail_library/plugin/sl_rail_util_pa_conversions \
	$(GLOBAL_SDK_DIR)/rail_library/plugin/sl_rail_util_pa_tables \
	$(GLOBAL_SDK_DIR)/rail_library/plugin/sl_rail_util_pa_tables/efr32xg28 \
	$(GLOBAL_SDK_DIR)/rail_library/plugin/sl_rail_util_rf_path_switch \
	$(GLOBAL_SDK_DIR)/platform_core/platform/service/sleeptimer/inc \
	$(GLOBAL_SDK_DIR)/platform_core/platform/service/sleeptimer/src \
	$(GLOBAL_SDK_DIR)/security_se_manager/platform/security/sl_component/sli_psec_osal/inc \
	$(GLOBAL_SDK_DIR)/platform_core/platform/service/udelay/inc

STACK_SOURCE_FILES  := \
	$(GLOBAL_SDK_DIR)/bootloader_interface/platform/bootloader/api/btl_interface.c \
	$(GLOBAL_SDK_DIR)/bootloader_interface/platform/bootloader/api/btl_interface_storage.c \
	$(GLOBAL_SDK_DIR)/bootloader_interface/platform/bootloader/app_properties/app_properties.c \
	$(GLOBAL_SDK_DIR)/bootloader_interface/platform/bootloader/core/flash/btl_internal_flash.c \
	$(GLOBAL_SDK_DIR)/bootloader_interface/platform/bootloader/storage/internal_flash/btl_storage_internal_flash_raw.c \
	$(GLOBAL_SDK_DIR)/devices/platform/Device/SiliconLabs/EFR32FG28/Source/startup_efr32fg28.c \
	$(GLOBAL_SDK_DIR)/devices/platform/Device/SiliconLabs/EFR32FG28/Source/system_efr32fg28.c \
	$(GLOBAL_SDK_DIR)/platform_common/platform/common/src/sl_assert.c \
	$(GLOBAL_SDK_DIR)/platform_common/platform/common/src/sl_slist.c \
	$(GLOBAL_SDK_DIR)/platform_common/platform/common/src/sl_string.c \
	$(GLOBAL_SDK_DIR)/platform_common/platform/common/src/sl_syscalls.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/common/src/sl_core_cortexm.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/driver/debug/src/sl_debug_swo.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/driver/gpio/src/sl_gpio.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/driver/i2c/src/sl_i2c.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/driver/i2cspm/src/sl_i2cspm.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/emdrv/dmadrv/src/dmadrv.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/emdrv/nvm3/src/nvm3.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/emdrv/nvm3/src/nvm3_cache.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/emdrv/nvm3/src/nvm3_default_common_linker.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/emdrv/nvm3/src/nvm3_hal_flash.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/emdrv/nvm3/src/nvm3_lock.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/emdrv/nvm3/src/nvm3_object.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/emdrv/nvm3/src/nvm3_page.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/emdrv/nvm3/src/nvm3_utils.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/emlib/src/em_acmp.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/emlib/src/em_burtc.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/emlib/src/em_cmu.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/emlib/src/em_dbg.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/emlib/src/em_emu.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/emlib/src/em_eusart.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/emlib/src/em_gpcrc.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/emlib/src/em_gpio.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/emlib/src/em_i2c.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/emlib/src/em_iadc.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/emlib/src/em_ldma.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/emlib/src/em_lesense.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/emlib/src/em_letimer.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/emlib/src/em_msc.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/emlib/src/em_opamp.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/emlib/src/em_prs.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/emlib/src/em_rmu.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/emlib/src/em_se.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/emlib/src/em_system.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/emlib/src/em_timer.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/emlib/src/em_usart.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/emlib/src/em_vdac.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/emlib/src/em_wdog.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/peripheral/src/sl_hal_acmp.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/peripheral/src/sl_hal_burtc.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/peripheral/src/sl_hal_emu.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/peripheral/src/sl_hal_eusart.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/peripheral/src/sl_hal_gpcrc.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/peripheral/src/sl_hal_gpio.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/peripheral/src/sl_hal_i2c.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/peripheral/src/sl_hal_iadc.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/peripheral/src/sl_hal_ldma.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/peripheral/src/sl_hal_lesense.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/peripheral/src/sl_hal_letimer.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/peripheral/src/sl_hal_msc.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/peripheral/src/sl_hal_prs.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/peripheral/src/sl_hal_syscfg.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/peripheral/src/sl_hal_sysrtc.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/peripheral/src/sl_hal_sysrtc_subsystem.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/peripheral/src/sl_hal_system.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/peripheral/src/sl_hal_timer.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/peripheral/src/sl_hal_usart.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/peripheral/src/sl_hal_vdac.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/peripheral/src/sl_hal_wdog.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/service/cli/src/sl_cli.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/service/cli/src/sl_cli_arguments.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/service/cli/src/sl_cli_command.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/service/cli/src/sl_cli_input.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/service/cli/src/sl_cli_io.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/service/cli/src/sl_cli_tokenize.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/service/clock_manager/src/sl_clock_manager.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/service/clock_manager/src/sl_clock_manager_hal_s2.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/service/clock_manager/src/sl_clock_manager_init.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/service/clock_manager/src/sl_clock_manager_init_hal_s2.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/service/device_init/src/sl_device_init_dcdc_s2.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/service/device_init/src/sl_device_init_emu_s2.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/service/device_manager/clocks/sl_device_clock_efr32xg28.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/service/device_manager/devices/sl_device_peripheral_hal_efr32xg28.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/service/device_manager/dma/sl_device_dma_s2.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/service/device_manager/src/sl_device_clock.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/service/device_manager/src/sl_device_dma.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/service/device_manager/src/sl_device_gpio.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/service/device_manager/src/sl_device_peripheral.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/service/interrupt_manager/src/sl_interrupt_manager_cortexm.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/service/iostream/src/sl_iostream.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/service/iostream/src/sl_iostream_eusart.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/service/iostream/src/sl_iostream_retarget_stdio.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/service/iostream/src/sl_iostream_stdlib_config.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/service/iostream/src/sl_iostream_uart.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/service/memory_manager/src/sl_memory_manager.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/service/memory_manager/src/sl_memory_manager_dynamic_reservation.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/service/memory_manager/src/sl_memory_manager_pool.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/service/memory_manager/src/sl_memory_manager_pool_common.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/service/memory_manager/src/sl_memory_manager_region.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/service/memory_manager/src/sl_memory_manager_retarget.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/service/memory_manager/src/sli_memory_manager_common.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/service/mpu/src/sl_mpu_s2.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/service/sleeptimer/src/sl_sleeptimer.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/service/sleeptimer/src/sl_sleeptimer_hal_burtc.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/service/sleeptimer/src/sl_sleeptimer_hal_sysrtc.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/service/sleeptimer/src/sl_sleeptimer_hal_timer.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/service/udelay/src/sl_udelay.c \
	$(GLOBAL_SDK_DIR)/platform_core/platform/service/udelay/src/sl_udelay_armv6m_gcc.S \
	$(GLOBAL_SDK_DIR)/printf/printf.c \
	$(GLOBAL_SDK_DIR)/printf/src/iostream_printf.c \
	$(GLOBAL_SDK_DIR)/rail_library/plugin/sl_rail_util_pa_conversions/sl_rail_util_pa_conversions.c \
	$(GLOBAL_SDK_DIR)/rail_library/plugin/sl_rail_util_pa_conversions/sl_rail_util_pa_tables.c \
	$(GLOBAL_SDK_DIR)/rail_library/plugin/sl_rail_util_rf_path_switch/sl_rail_util_rf_path_switch.c \
	$(GLOBAL_SDK_DIR)/security_mbedtls/platform/security/sl_component/sl_mbedtls_support/src/sl_mbedtls.c \
	$(GLOBAL_SDK_DIR)/security_mbedtls/platform/security/sl_component/sl_mbedtls_support/src/sl_psa_crypto.c \
	$(GLOBAL_SDK_DIR)/security_mbedtls/platform/security/sl_component/sl_mbedtls_support/src/sli_psa_crypto.c \
	$(GLOBAL_SDK_DIR)/security_mbedtls/platform/security/sl_component/sl_psa_driver/src/sl_psa_its_nvm3.c \
	$(GLOBAL_SDK_DIR)/security_mbedtls/platform/security/sl_component/sl_psa_driver/src/sli_psa_driver_common.c \
	$(GLOBAL_SDK_DIR)/security_mbedtls/platform/security/sl_component/sl_psa_driver/src/sli_psa_driver_init.c \
	$(GLOBAL_SDK_DIR)/security_mbedtls/platform/security/sl_component/sl_psa_driver/src/sli_psa_trng.c \
	$(GLOBAL_SDK_DIR)/security_mbedtls/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_aead.c \
	$(GLOBAL_SDK_DIR)/security_mbedtls/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_builtin_keys.c \
	$(GLOBAL_SDK_DIR)/security_mbedtls/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_cipher.c \
	$(GLOBAL_SDK_DIR)/security_mbedtls/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_key_derivation.c \
	$(GLOBAL_SDK_DIR)/security_mbedtls/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_key_management.c \
	$(GLOBAL_SDK_DIR)/security_mbedtls/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_mac.c \
	$(GLOBAL_SDK_DIR)/security_mbedtls/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_signature.c \
	$(GLOBAL_SDK_DIR)/security_mbedtls/platform/security/sl_component/sl_psa_driver/src/sli_se_opaque_driver_aead.c \
	$(GLOBAL_SDK_DIR)/security_mbedtls/platform/security/sl_component/sl_psa_driver/src/sli_se_opaque_driver_cipher.c \
	$(GLOBAL_SDK_DIR)/security_mbedtls/platform/security/sl_component/sl_psa_driver/src/sli_se_opaque_driver_mac.c \
	$(GLOBAL_SDK_DIR)/security_mbedtls/platform/security/sl_component/sl_psa_driver/src/sli_se_opaque_key_derivation.c \
	$(GLOBAL_SDK_DIR)/security_mbedtls/platform/security/sl_component/sl_psa_driver/src/sli_se_transparent_driver_aead.c \
	$(GLOBAL_SDK_DIR)/security_mbedtls/platform/security/sl_component/sl_psa_driver/src/sli_se_transparent_driver_cipher.c \
	$(GLOBAL_SDK_DIR)/security_mbedtls/platform/security/sl_component/sl_psa_driver/src/sli_se_transparent_driver_hash.c \
	$(GLOBAL_SDK_DIR)/security_mbedtls/platform/security/sl_component/sl_psa_driver/src/sli_se_transparent_driver_mac.c \
	$(GLOBAL_SDK_DIR)/security_mbedtls/platform/security/sl_component/sl_psa_driver/src/sli_se_transparent_key_derivation.c \
	$(GLOBAL_SDK_DIR)/security_mbedtls/platform/security/sl_component/sl_psa_driver/src/sli_se_version_dependencies.c \
	$(GLOBAL_SDK_DIR)/security_mbedtls_source/library/cipher.c \
	$(GLOBAL_SDK_DIR)/security_mbedtls_source/library/cipher_wrap.c \
	$(GLOBAL_SDK_DIR)/security_mbedtls_source/library/constant_time.c \
	$(GLOBAL_SDK_DIR)/security_mbedtls_source/library/platform.c \
	$(GLOBAL_SDK_DIR)/security_mbedtls_source/library/platform_util.c \
	$(GLOBAL_SDK_DIR)/security_mbedtls_source/library/psa_crypto.c \
	$(GLOBAL_SDK_DIR)/security_mbedtls_source/library/psa_crypto_aead.c \
	$(GLOBAL_SDK_DIR)/security_mbedtls_source/library/psa_crypto_cipher.c \
	$(GLOBAL_SDK_DIR)/security_mbedtls_source/library/psa_crypto_client.c \
	$(GLOBAL_SDK_DIR)/security_mbedtls_source/library/psa_crypto_driver_wrappers_no_static.c \
	$(GLOBAL_SDK_DIR)/security_mbedtls_source/library/psa_crypto_ecp.c \
	$(GLOBAL_SDK_DIR)/security_mbedtls_source/library/psa_crypto_ffdh.c \
	$(GLOBAL_SDK_DIR)/security_mbedtls_source/library/psa_crypto_hash.c \
	$(GLOBAL_SDK_DIR)/security_mbedtls_source/library/psa_crypto_mac.c \
	$(GLOBAL_SDK_DIR)/security_mbedtls_source/library/psa_crypto_pake.c \
	$(GLOBAL_SDK_DIR)/security_mbedtls_source/library/psa_crypto_rsa.c \
	$(GLOBAL_SDK_DIR)/security_mbedtls_source/library/psa_crypto_se.c \
	$(GLOBAL_SDK_DIR)/security_mbedtls_source/library/psa_crypto_slot_management.c \
	$(GLOBAL_SDK_DIR)/security_mbedtls_source/library/psa_crypto_storage.c \
	$(GLOBAL_SDK_DIR)/security_mbedtls_source/library/psa_util.c \
	$(GLOBAL_SDK_DIR)/security_mbedtls_source/library/threading.c \
	$(GLOBAL_SDK_DIR)/security_se_manager/platform/security/sl_component/se_manager/src/sl_se_manager.c \
	$(GLOBAL_SDK_DIR)/security_se_manager/platform/security/sl_component/se_manager/src/sl_se_manager_attestation.c \
	$(GLOBAL_SDK_DIR)/security_se_manager/platform/security/sl_component/se_manager/src/sl_se_manager_cipher.c \
	$(GLOBAL_SDK_DIR)/security_se_manager/platform/security/sl_component/se_manager/src/sl_se_manager_entropy.c \
	$(GLOBAL_SDK_DIR)/security_se_manager/platform/security/sl_component/se_manager/src/sl_se_manager_hash.c \
	$(GLOBAL_SDK_DIR)/security_se_manager/platform/security/sl_component/se_manager/src/sl_se_manager_key_derivation.c \
	$(GLOBAL_SDK_DIR)/security_se_manager/platform/security/sl_component/se_manager/src/sl_se_manager_key_handling.c \
	$(GLOBAL_SDK_DIR)/security_se_manager/platform/security/sl_component/se_manager/src/sl_se_manager_signature.c \
	$(GLOBAL_SDK_DIR)/security_se_manager/platform/security/sl_component/se_manager/src/sl_se_manager_util.c \
	$(GLOBAL_SDK_DIR)/security_se_manager/platform/security/sl_component/se_manager/src/sli_se_manager_mailbox.c

STACK_LIB_DIRS      :=

STACK_LIB_FILES     := \
	$(GLOBAL_SDK_DIR)/rail_library/autogen/librail_release/librail_efr32xg28_gcc_release.a

COMMON_SOURCE_FILES := \
	$(foreach dir,$(COMMON_SOURCE_DIRS),$(wildcard $(dir)/*))

ALL_SOURCE_FILES    := \
	$(abspath $(SOURCE_FILES)) \
	$(abspath $(foreach dir,$(SOURCE_DIRS),$(wildcard $(dir)/*))) \
	$(abspath $(STACK_SOURCE_FILES))

CROSS_CPPFLAGS      := \
	$(foreach def,$(DEFINES),-D$(def)) \
	$(foreach inc,$(SOURCE_INCLUDE_DIRS),-I$(inc)) \
	$(foreach inc,$(STACK_INCLUDE_DIRS),-isystem $(inc)) \
	$(foreach inc,$(EXTRA_INCLUDE_FILES),-include $(inc))

CROSS_CFLAGS        := \
	$(CROSS_CFLAGS_COMMON) \
	$(CROSS_CFLAGS_CORE) \
	$(CROSS_CFLAGS_$(BUILD_TYPE)) \
	$(CROSS_CFLAGS_$(BUILD_VARIANT))

CROSS_ASFLAGS       := \
	$(CROSS_ASFLAGS_COMMON) \
	$(CROSS_ASFLAGS_CORE)

LIBS                := \
	m \
	c \
	nosys

ALL_LIBS            := \
	$(STACK_LIB_FILES) \
	$(foreach lib,$(STACK_LIB_DIRS),-L$(lib)) \
	$(foreach lib,$(STACK_LIBS),-l$(lib)) \
	$(foreach lib,$(LIBS),-l$(lib))

CMACROS := $(shell $(CROSS_CC) $(CROSS_CPPFLAGS) $(CROSS_CFLAGS) -E -dM -xc /dev/null 2>&1 | sed -E "s/#define ([^ ]*) (.*)/'-D\1=\2'/g;")
CXXMACROS := $(shell $(CROSS_CXX) $(CROSS_CPPFLAGS) $(CROSS_CXXFLAGS) -E -dM -xc++ /dev/null 2>&1 | sed -E "s/#define ([^ ]*) (.*)/'-D\1=\2'/g;")

CINCLUDES := $(shell $(CROSS_CC) $(CROSS_CFLAGS) -E -Wp,-v -xc /dev/null 2>&1 | sed -n "s,^ ,,p")
CXXINCLUDES := $(shell $(CROSS_CXX) $(CROSS_CXXFLAGS) -E -Wp,-v -xc++ /dev/null 2>&1 | sed -n "s,^ ,,p")

CROSS_CPPFLAGS      += \
	$(addprefix -isystem ,$(CINCLUDES))

# TODO: convert this to a config file
# https://stackoverflow.com/questions/69272046/disable-or-enable-warnings-for-cppcheck-using-a-configuration-file
# seems like that supports exclusions

CPPCHECK_FLAGS      := \
	$(CMACROS) \
	$(subst -isystem,-I,$(CROSS_CPPFLAGS)) \
	-D__cppcheck__ \
	-D__extension__= \
	-UNDEBUG \
	--platform=unix32 \
	--language=c \
	--std=c18 \
	--enable=all \
	--suppress=preprocessorErrorDirective \
	--suppress="*:$(GLOBAL_SDK_DIR)/*" \
	--suppress="*:config/*" \
	--suppress="*:autogen/*" \
	--inline-suppr \
	--inconclusive \
	--check-level=exhaustive \
	--xml \
	--xml-version=2 \
	--output-file=$(INSTALL_DIR)/$(PROJECTNAME).cppcheck.xml \
	--checkers-report=$(INSTALL_DIR)/$(PROJECTNAME).cppcheck-report.txt

TIDY_FLAGS          := \
	--config-file=.clang-tidy \
	--header-filter=.* \
	--exclude-header-filter=autogen/.*

CSOURCES            := $(filter %.c, $(ALL_SOURCE_FILES))
ASMSOURCES1         := $(filter %.s79, $(ALL_SOURCE_FILES))
ASMSOURCES2         := $(filter %.s, $(ALL_SOURCE_FILES))
ASMSOURCES3         := $(filter %.S, $(ALL_SOURCE_FILES))

COBJS               := $(addprefix $(OUTPUT_DIR)/,$(CSOURCES:.c=.o))
ASMOBJS1            := $(addprefix $(OUTPUT_DIR)/,$(ASMSOURCES1:.s79=.o))
ASMOBJS2            := $(addprefix $(OUTPUT_DIR)/,$(ASMSOURCES2:.s=.o))
ASMOBJS3            := $(addprefix $(OUTPUT_DIR)/,$(ASMSOURCES3:.S=.o))

CDIRS               := $(sort $(dir $(COBJS)))
ASMDIRS1            := $(sort $(dir $(ASMOBJS1)))
ASMDIRS2            := $(sort $(dir $(ASMOBJS2)))
ASMDIRS3            := $(sort $(dir $(ASMOBJS3)))

ifneq ($(strip $(VERBOSE)),1)
	V := @
else
	V :=
endif

all: $(INSTALL_DIR)/$(PROJECTNAME).s37

.PHONY: resources
resources: $(RESOURCE_SOURCE) $(RESOURCE_HEADER)

$(RESOURCE_SOURCE) $(RESOURCE_HEADER) &: $(RESOURCE_MANIFEST) $(RESOURCE_GENERATOR)
	@echo 'Generating embedded resources ...'
	$(V)mkdir -p $(sort $(dir $(RESOURCE_SOURCE)) $(dir $(RESOURCE_HEADER)))
	$(V)$(RESOURCE_PYTHON) "$(RESOURCE_GENERATOR)" --manifest "$(RESOURCE_MANIFEST)" --asm-out "$(RESOURCE_SOURCE)" --header-out "$(RESOURCE_HEADER)"

cppcheck :: $(INSTALL_DIR)
cppcheck :: $(SOURCE_FILES_APP)
	@echo 'Checking $(notdir $^) with cppcheck ...'
	$(V)$(CPPCHECK) $(CPPCHECK_FLAGS) $^

tidy :: $(INSTALL_DIR)
tidy :: $(SOURCE_FILES_APP)
	@echo 'Checking $(notdir $^) with clang-tidy ...'
	$(V)$(TIDY) $(TIDY_FLAGS) $^ -- $(CROSS_CPPFLAGS) $(CROSS_CFLAGS) | tee $(INSTALL_DIR)/$(PROJECTNAME).clang-tidy.txt

$(sort $(CDIRS) $(ASMDIRS1) $(ASMDIRS2) $(ASMDIRS3) $(INSTALL_DIR)) :
	$(V)mkdir -p $@

SDK_FILTER = $(foreach v,$(2),$(if $(findstring $(1),$(v)),$(v),))

$(call SDK_FILTER,$(GLOBAL_SDK_DIR),$(COBJS)) :: CROSS_CFLAGS += $(CROSS_CFLAGS_SDK)

$(COBJS) $(ASMOBJS1) $(ASMOBJS2) $(ASMOBJS3) :: | resources

$(COBJS) :: $(CDIRS)
$(COBJS) :: $(OUTPUT_DIR)/%.o : %.c
	@echo 'Compiling $(notdir $<) ...'
	$(V)$(CROSS_CC) $(CROSS_CPPFLAGS) $(CROSS_CFLAGS) -MMD -MP -MF $(@:.o=.d) -MT $@: -c -o $@ $<

$(ASMOBJS1) :: $(ASMDIRS1)
$(ASMOBJS1) :: $(OUTPUT_DIR)/%.o : %.s79
	@echo 'Compiling $(notdir $<) ...'
	$(V)$(CROSS_CC) -x assembler-with-cpp $(CROSS_CPPFLAGS) $(CROSS_ASFLAGS) -MMD -MP -MF $(@:.o=.d) -MT $@: -c -o $@ $<

$(ASMOBJS2) :: $(ASMDIRS2)
$(ASMOBJS2) :: $(OUTPUT_DIR)/%.o : %.s
	@echo 'Compiling $(notdir $<) ...'
	$(V)$(CROSS_CC) -x assembler-with-cpp $(CROSS_CPPFLAGS) $(CROSS_ASFLAGS) -MMD -MP -MF $(@:.o=.d) -MT $@: -c -o $@ $<

$(ASMOBJS3) :: $(ASMDIRS3)
$(ASMOBJS3) :: $(OUTPUT_DIR)/%.o : %.S
	@echo 'Compiling $(notdir $<) ...'
	$(V)$(CROSS_CC) -x assembler-with-cpp $(CROSS_CPPFLAGS) $(CROSS_ASFLAGS) -MMD -MP -MF $(@:.o=.d) -MT $@: -c -o $@ $<

$(OUTPUT_DIR)/$(PROJECTNAME).elf :: $(COBJS) $(ASMOBJS1) $(ASMOBJS2) $(ASMOBJS3)
	@echo 'Linking $(notdir $@) ...'
	$(V)$(CROSS_LD) $(CROSS_CPPFLAGS) $(CROSS_CFLAGS) $(CROSS_LDFLAGS) -Wl,-Map=$@.map -Wl,--start-group $^ $(ALL_LIBS) -Wl,--end-group -o $@

ifneq ($(INSTALL_DIR),$(OUTPUT_DIR))
$(INSTALL_DIR)/$(PROJECTNAME).elf :: $(INSTALL_DIR)
$(INSTALL_DIR)/$(PROJECTNAME).elf :: $(OUTPUT_DIR)/$(PROJECTNAME).elf
	$(V)$(COPY) $< $@
endif

$(INSTALL_DIR)/$(PROJECTNAME).bin :: $(INSTALL_DIR)
$(INSTALL_DIR)/$(PROJECTNAME).bin :: $(OUTPUT_DIR)/$(PROJECTNAME).elf
	$(V)$(CROSS_OBJCOPY) $< -O binary $@

$(INSTALL_DIR)/$(PROJECTNAME).hex :: $(INSTALL_DIR)
$(INSTALL_DIR)/$(PROJECTNAME).hex :: $(OUTPUT_DIR)/$(PROJECTNAME).elf
	$(V)$(CROSS_OBJCOPY) $< -O ihex $@

$(INSTALL_DIR)/$(PROJECTNAME).s37 :: $(INSTALL_DIR)
$(INSTALL_DIR)/$(PROJECTNAME).s37 :: $(OUTPUT_DIR)/$(PROJECTNAME).elf
	$(V)$(CROSS_OBJCOPY) $< -O srec $@

clean:
	$(V)rm -rf $(OUTPUT_DIR)

-include $(COBJS:.o=.d)
-include $(ASMOBJS1:.o=.d)
-include $(ASMOBJS2:.o=.d)
-include $(ASMOBJS3:.o=.d)

.PHONY: clean
