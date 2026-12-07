#/***************************************************************************//**
# * @file Makefile
# * @brief Buildscript for automated/precompiled builds
# *******************************************************************************
# * # License
# * <b>Copyright 2020 Silicon Laboratories Inc. www.silabs.com</b>
# *******************************************************************************
# *
# * The licensor of this software is Silicon Laboratories Inc. Your use of this
# * software is governed by the terms of Silicon Labs Master Software License
# * Agreement (MSLA) available at
# * www.silabs.com/about-us/legal/master-software-license-agreement. This
# * software is distributed to you in Source Code format and is governed by the
# * sections of the MSLA applicable to Source Code.
# *
# ******************************************************************************/

all: kittietalk

cppcheck: kittietalk_cppcheck

tidy: kittietalk_tidy

clean: kittietalk_clean

kittietalk:
	@$(MAKE) -C projects/kittietalk \
    BUILD_TYPE=$(BUILD_TYPE) \
    BUILD_VARIANT=$(BUILD_VARIANT) \
    ARM_GCC_DIR=$(ARM_GCC_DIR) \
    INSTALL_DIR=$(INSTALL_DIR) \
    all

kittietalk_cppcheck:
	@$(MAKE) -C projects/kittietalk \
    BUILD_TYPE=$(BUILD_TYPE) \
    BUILD_VARIANT=$(BUILD_VARIANT) \
    ARM_GCC_DIR=$(ARM_GCC_DIR) \
    INSTALL_DIR=$(INSTALL_DIR) \
    cppcheck

kittietalk_tidy:
	@$(MAKE) -C projects/kittietalk \
    BUILD_TYPE=$(BUILD_TYPE) \
    BUILD_VARIANT=$(BUILD_VARIANT) \
    ARM_GCC_DIR=$(ARM_GCC_DIR) \
    INSTALL_DIR=$(INSTALL_DIR) \
    tidy

kittietalk_clean:
	@$(MAKE) -C projects/kittietalk \
    BUILD_TYPE=$(BUILD_TYPE) \
    BUILD_VARIANT=$(BUILD_VARIANT) \
    ARM_GCC_DIR=$(ARM_GCC_DIR) \
    INSTALL_DIR=$(INSTALL_DIR) \
    clean

.PHONY: kittietalk kittietalk_cppcheck kittietalk_tidy kittietalk_clean
