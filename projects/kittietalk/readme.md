# Kittietalk

`kittietalk` is the handheld-oriented application in this repository. It uses
the shared audio and radio stack from `common/`, but wraps it in board-specific
behavior: controlled power-up, push-to-talk, display output, local volume
control, and local channel stepping.

This target is built for `EFR32FG28B322F1024IM68` and expects the hardware
described by the checked-in board configuration:

- `TAS2505` audio codec
- `DLC-T1.3CDS#1` 240x240 display assembly using the `GC9A01` controller
- external flash on `EUSART1`
- dedicated power button and power-hold rail
- push-to-talk, volume, and RGB user-interface hardware

## Default Behavior

The checked-in build is the standalone handheld personality:

- `BOARD_MODE_CLI = 0`
- `BOARD_MODE_TONE_TRANSMITTER = 0`

In that default build:

- hold the power button for about 5 seconds to latch the power rail and finish
  startup
- press the push-to-talk button to transmit and release it to receive
- use `VOLUME_UP` and `VOLUME_DOWN` for local volume changes
- hold PTT and tap `VOLUME_UP` or `VOLUME_DOWN` once to change channel
- hold the power button again for about 5 seconds to power off

The volume buttons accelerate as they repeat:

- initial repeats: 0.5 dB steps
- then 1 dB steps
- then 2 dB steps
- long holds: 5 dB steps

Startup defaults worth knowing:

- PHY: `OQPSK with 8x DSSS-32` (`PHY_ID_DEFAULT`)
- TX power: `200` cBm (`+20 dBm`)
- audio sample rate: `48 kHz`
- audio buffer size: `20 ms`
- display default brightness: `48`
- panel zero-point rotation: `180` degrees physical rotation

## Build

### Prerequisites

- GNU Arm Embedded toolchain
- `make`
- `python3`
- optional: Docker
- optional: Simplicity Commander for CLI flashing

This project vendors Simplicity SDK `2025.12.3` under the project directory.

### Native Build

```bash
cd projects/kittietalk
ARM_GCC_DIR=/path/to/arm-gnu-toolchain make all
```

Useful targets:

```bash
make clean
make cppcheck
make tidy
```

### Docker Build

From the repository root:

```bash
docker build -t subghz-audio-transfer .
docker run --rm -it -v "$(pwd):/workspace" subghz-audio-transfer \
  bash -lc 'cd /workspace/projects/kittietalk && make all'
```

### Build Outputs

- `build/efr32/RELEASE/DEFAULT/kittietalk.elf`
- `build/efr32/RELEASE/DEFAULT/kittietalk.bin`
- `build/efr32/RELEASE/DEFAULT/kittietalk.hex`
- `build/efr32/RELEASE/DEFAULT/kittietalk.s37`

## Flashing

Example with Simplicity Commander:

```bash
commander-cli flash \
  build/efr32/RELEASE/DEFAULT/kittietalk.s37 \
  --device EFR32FG28B322F1024IM68
```

If you also need the OTA/AppLoader boot chain, build and flash the matching
`kittietalk-btl` bootloader first.

## Optional CLI Build

The default firmware initializes the VCOM UART, but it does not service the CLI
in the main loop. If you want the command-line tools, change
`BOARD_MODE_CLI` in `board_config.h` from `0U` to `1U`, then rebuild and
reflash.

CLI console settings:

- UART: `EUSART0`
- pins: `PA4` TX, `PA14` RX
- baud rate: `115200`
- framing: `8N1`
- flow control: none

With CLI mode enabled, the build registers the following top-level command
groups:

- runtime and radio: `ptt`, `bcast`, `idle`, `txpw`, `ch`, `phy`, `reset`
- bring-up tools: `tone`, `atest`, `rec`, `loopback`
- display tools: `dsp`
- codec control groups from `i2scodec_cli`, for example `master vol get` and
  `codec info`

## Hardware Summary

### User Controls and Power

- `PC7`: power button input
- `PC10`: power-hold output
- `PC0`: push-to-talk button
- `PB2`: volume up
- `PB4`: volume down
- `PA9`, `PA10`, `PA11`: RGB LED outputs

### Audio

- `PA6`, `PA7`: `I2C0` control bus for the codec, standard mode (`100 kbit/s`)
- `PD11`, `PD12`, `PD13`, `PD14`, `PD15`: I2S clock and data lines
- `PC6`: `TAS2505` reset
- `PA8`: microphone analog input
- `PA13`: microphone detect
- `PC9`: microphone bias enable
- `PB0`, `PB1`: analog DAC outputs
- `PD5`: headphone detect
- `PC11`: board-specific volume-control support signal

### Display

- `PD7`, `PD8`, `PD9`, `PD10`: `GC9A01` display bus on `EUSART2`
- `PD3`: display reset
- `PD1`: LCD power enable
- `PD0`: display backlight
- `PD6`: display VSYNC / tearing input
- `PA12`: touch-panel interrupt
- `PD4`: touch-panel reset

### Storage and Auxiliary Board Signals

- `PC1`, `PC2`, `PC3`, `PC4`: external flash bus on `EUSART1`
- `PC8`: flash power enable
- `PA5`: `VCNL_INT`
- `PC5`: auxiliary interrupt input
- `PB3`: fuse alert input
- `PD2`: USB detect
- `PA0`: `VCDM_PWM`
- `PB5`: `SW_VC`

Not every support signal listed above is exercised directly by the current
application image, but they are all present in the checked-in pin map and worth
keeping in board-level documentation.

## Low-Level Routing and Resource Notes

### Audio Path

- backend: plain I2S-over-USART (`BOARD_HAVE_I2S=1`, `BOARD_HAVE_SPI2S=0`)
- data engine: `USART0`
- `I2S_MODE_LEADER=0`, so the external codec provides BCLK and LRCLK while the
  MCU exports MCLK
- `I2S_MCLK_USE_TIMER=0`, so MCLK comes from `CMU CLKOUT1` on `PD11`
- `I2S_BITS_PER_SLOT=32`, `I2S_CHANNELS=2`, `I2S_SAMPLE_RATE=48000`
- derived clocks: `BCLK = 3.072 MHz`, `MCLK = 24.576 MHz`
- one record DMA channel and one playback DMA channel are allocated at runtime
  through `DMADRV_AllocateChannel()`

### Display Path

- controller: `GC9A01`
- resolution: `240 x 240`
- bus: `EUSART2` synchronous interface
- requested bus frequency: `50 MHz`
- `GC9A01_VSYNC_EXTI = 6` on `PD6`
- `GC9A01_VSYNC_PRS = 6`
- `GC9A01_BUS_SYNC_PRS = 5`
- two display DMA channels, `disp_channel` and `disp_clone_channel`, are
  allocated at runtime
- framebuffer depth: `1` hardware buffer

### Backlight

- default brightness control uses `TIMER1 CC0`
- output pin: `PD0`
- `BKL_TIMER_PRS = 11`
- LETIMER fallback is enabled for low-brightness EM2 behavior

### Buttons and Wake Routing

- PTT: EXTI `3`, EM2 wake, EM4 wake
- volume up: EXTI `2`, EM2 wake
- volume down: EXTI `5`, EM2 wake
- power button: EXTI `7`, EM2 wake, EM4 wake
- the startup code clears stale EM4 wake configuration before reinitializing
  the active button set

### Radio

- this project ships the legacy 915 MHz profile families: 2-MSK, 4-MSK, and
  OQPSK
- OFDM is not compiled into this target
- default profile is `OQPSK with 8x DSSS-32`
- use `phy lst` in CLI mode to print the exact runtime table and numbering

## Relationship To The Bootloader

The application project includes AppLoader and bootloader-interface components
and is the natural companion to a matching `kittietalk-btl` bootloader image.
If you are bringing up new boards, testing OTA DFU, or provisioning field
units, build the bootloader alongside this app.
