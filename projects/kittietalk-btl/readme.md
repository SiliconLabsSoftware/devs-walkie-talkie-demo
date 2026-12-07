# Kittietalk Bootloader

This project is the standalone Bluetooth AppLoader OTA DFU bootloader for the
same `EFR32FG28B322F1024IM68` handheld hardware target as the main application.

Target device:

- `EFR32FG28B322F1024IM68`

The bootloader project itself is mostly generated Silicon Labs content. The
useful repo-specific details are the build entry points, the expected artifact
locations, and how it fits next to the main application image.

## What It Is For

Use this project when you need to:

- provision a blank target board with an AppLoader-capable boot chain
- validate Bluetooth OTA DFU behavior
- pair the main application with the matching bootloader side

## Build

### Prerequisites

- CMake `3.25+`
- Ninja
- GNU Arm Embedded toolchain
- Simplicity Commander

The generated toolchain files can locate the toolchain automatically when `slt`
is on `PATH`. If you do not use `slt`, set the environment overrides expected
by `cmake_gcc/toolchain.cmake` instead:

- `ARM_GCC_DIR`
- `POST_BUILD_EXE`
- `NINJA_EXE_PATH`

### CLI Build

```bash
cd projects/kittietalk-btl/cmake_gcc
cmake --preset project
cmake --build --preset default_config
```

The configure preset uses the generated `toolchain.cmake` file and builds the
`base` configuration.

## Build Outputs

The generated CMake target places its main executable under:

- `cmake_gcc/build/base/kittietalk-btl.out`

The post-build steps then generate the usual firmware images next to it:

- `cmake_gcc/build/base/kittietalk-btl.bin`
- `cmake_gcc/build/base/kittietalk-btl.hex`
- `cmake_gcc/build/base/kittietalk-btl.s37`

The Silicon Labs project configuration also declares a post-build package:

- `kittietalk-btl.slpb`

## Flashing

Example with Simplicity Commander:

```bash
commander-cli flash \
  cmake_gcc/build/base/kittietalk-btl.s37 \
  --device EFR32FG28B322F1024IM68
```

After the bootloader is on the device, flash or OTA-load the main application
image built for the same hardware target.
