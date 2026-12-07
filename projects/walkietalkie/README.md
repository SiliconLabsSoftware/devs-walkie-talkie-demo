# Walkietalkie

`walkietalkie` is the bench-oriented Sub-GHz audio demo in this repository. It
is the easier project to build on WSTK hardware when you want to debug the
audio path, try different PHYs, or watch timing signals on a logic analyzer.

The application captures `48 kHz` stereo PCM from a MAX9867-based audio board,
compresses it with Opus, sends it over a proprietary RAIL PHY, and plays it
back on the peer.

## Target Hardware

- `EFR32FG25B222F1920IM56`
- `BRD4270B` radio board on `BRD4001A` WSTK mainboard
- `MAX9867EVKIT`
- speaker, headphones, microphone, or line-level source as needed for the codec
  board
- jumper wires between the WSTK expansion header and the codec board

The FG25 target matters here because this project includes the legacy 2-MSK /
4-MSK / OQPSK profile families plus an OFDM profile.

## Default Behavior

This project is built with `BOARD_MODE_CLI = 1`, so after boot it waits on the
VCOM console for commands. The usual entry points are:

- `ptt`
- `bcast tx`
- `bcast rx`
- `bcast tone`

Once inside PTT mode, `BTN0` (`PB0`) drives the role:

- press and hold `BTN0` to transmit
- release `BTN0` to receive

Startup defaults worth knowing:

- PHY: `OQPSK with 8x DSSS-32` (`PHY_ID_DEFAULT`)
- TX power: `100` cBm (`+10 dBm`)
- sample rate: `48 kHz`
- frame size: `20 ms`

## Build

### Prerequisites

- GNU Arm Embedded toolchain
- `make`
- `python3`
- optional: Docker
- optional: Simplicity Commander for CLI flashing

This project vendors Simplicity SDK `2025.12.1` under the project directory.

### Native Build

```bash
cd projects/walkietalkie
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
  bash -lc 'cd /workspace/projects/walkietalkie && make all'
```

### Build Outputs

- `build/efr32/RELEASE/DEFAULT/walkietalkie.elf`
- `build/efr32/RELEASE/DEFAULT/walkietalkie.bin`
- `build/efr32/RELEASE/DEFAULT/walkietalkie.hex`
- `build/efr32/RELEASE/DEFAULT/walkietalkie.s37`

## Flashing and Console

Example with Simplicity Commander:

```bash
commander-cli flash \
  build/efr32/RELEASE/DEFAULT/walkietalkie.s37 \
  --device EFR32FG25B222F1920IM56
```

Console settings:

- UART: `EUSART0`
- pins: `PA8` TX, `PA9` RX
- VCOM enable: `PA11`
- baud rate: `115200`
- framing: `8N1`
- flow control: none

## Quick Start

1. Build and flash the same image to two nodes.
2. Wire both WSTKs to MAX9867EVKIT boards.
3. Open a serial terminal to each node at `115200 8N1`.
4. On each console, inspect the available PHYs with `phy lst`.
5. Leave the default PHY in place or select the same PHY on both ends with
   `phy sel <index>`.
6. If needed, choose the same relative channel on both ends with
   `ch set <channel>`.
7. Start one of the runtime modes:
   - `ptt`
   - `bcast tx`
   - `bcast rx`
8. In `ptt`, hold `BTN0` on one board to talk and release it to listen.

If you switch modes while experimenting, `idle` is the quickest way to reset
the radio state machine.

## CLI Surface

Top-level runtime and radio commands:

- `ptt`
- `bcast tone`
- `bcast tx`
- `bcast rx`
- `idle`
- `txpw get`
- `txpw set <cBm>`
- `ch get`
- `ch set <channel>`
- `phy lst`
- `phy sel <index>`

The checked-in build also registers bring-up and diagnostic tools:

- `tone`
- `atest`
- `rec`
- `loopback`
- `opustest`
- `cloopbk`
- `mod`
- `bench`

Codec control is exposed through `i2scodec_cli`. Useful examples:

- `master vol get`
- `master vol set <left/same cB> [<right cB>]`
- `master mute <left/same on|off> [<right on|off>]`
- `codec info`
- `dac vol get`
- `dac vol set <cB>`
- `adc src set <left/same source> [<right source>]`
- `lmic vol set <cB>`
- `rmic vol set <cB>`

Valid ADC source strings are `off`, `mic`, `line`, `digmic`, and `combined`.
All volume values are in centibels (`cB`, tenths of a decibel).

## Audio and Radio Defaults

### Audio

- sample rate: `48000 Hz`
- sample size: `16 bits`
- channels: `2`
- audio buffer interval: `20 ms`
- queue depth: `4` TX buffers and `4` RX buffers
- Opus application type: `OPUS_APPLICATION_VOIP`
- Opus data rate: `16000 bit/s`
- Opus complexity: `0`
- VBR: off
- FEC: off

The build keeps `AUDIO_FORCE_MODE` at `AUTO`. If you want to bias the codec
harder toward voice or music, change `audio_config.h` and
`opuscodec_config.h`.

### Radio

- compiled profile families: 2-MSK, 4-MSK, OQPSK, and one OFDM profile
- default profile: `OQPSK with 8x DSSS-32`
- OFDM availability: `OFDM Option 1 MCS2` is compiled into this target only
- use `phy lst` to print the exact runtime numbering and parameters

## MAX9867EVKIT Jumper Setup

| Jumper | Setting |
| --- | --- |
| `JU1` | Leave open. |
| `JU2` | Leave open. Close only when using a single-ended analog microphone on `MICRP`/`MICRN`, with `MICRN` tied to GND. |
| `JU3` | Leave open. Close only if the microphone needs bias voltage. |
| `JU4` | Leave open. |
| `JU5` | Leave open. |
| `JU6` | Leave open. |
| `JU7` | Leave open. |
| `JU8` | Close to enable the digital microphone path. |
| `JU9` | Close to enable the digital microphone path. |
| `JU10` | Close for click-less mode. Leave open for OCL / fast turn-on mode. |
| `JU11` | Close for click-less mode. Leave open for OCL / fast turn-on mode. |
| `JU12` | Keep open for WSTK wiring. |
| `JU13` | Keep all positions open for WSTK wiring. |
| `JU14` | Leave closed. |
| `JU15` | Leave closed. |
| `JU16` | Leave closed. |
| `JU17` | Leave closed. |
| `JU18` | Open to power the EVKIT from the WSTK supply. |

## WSTK to MAX9867EVKIT Wiring

| WSTK expansion pin | Signal on this project | MAX9867EVKIT side | Connection point |
| --- | --- | --- | --- |
| `EXP_1` | `GND` | `GND` | Left pin of any row in `JU12`-`JU13` (1). |
| `EXP_18` | `V5V` | `VUSB` | Top pin of `JU18` (1). |
| `EXP_7` | `MCLK` | `MAX9867_MCLK` | Middle pin on `JU12` (2, `MCLK`). |
| `EXP_11` | `BCLK` | `MAX9867_BCLK` | Middle pin of row 4 on `JU13` (2, `BCLK`). |
| `EXP_13` | `LRCLK` | `MAX9867_LRCLK` | Middle pin of row 3 on `JU13` (2, `LRCLK`). |
| `EXP_4` | `SDI` | `MAX9867_ADCOUT` | Middle pin of row 1 on `JU13` (2, `ADCOUT`). |
| `EXP_6` | `SDO` | `MAX9867_DACIN` | Middle pin of row 2 on `JU13` (2, `DACIN`). |
| `EXP_15` | `SCL` | `MAX9867_SCL` | Middle pin of row 5 on `JU13` (2, `SCL`). |
| `EXP_16` | `SDA` | `MAX9867_SDA` | Middle pin of row 6 on `JU13` (2, `SDA`). |

## MCU Pin Map

### Audio Interface

| Signal | Pin | Notes |
| --- | --- | --- |
| `I2S_MCLK` | `PA5` | External main clock output to the codec. |
| `I2S_BCLK` | `PA6` | Bit clock output. |
| `I2S_LRCLK` | `PA7` | Left/right frame clock output. |
| `I2S_SDI` | `PC0` | `EUSART1_TX`, audio data toward codec `DIN`. |
| `I2S_SDO` | `PC1` | `EUSART1_RX`, audio data from codec `DOUT`. |
| `SPI2S_GUARD` | `PC2` | Guard / timing monitor output. |
| `CODEC_SCL` | `PB2` | `I2C0_SCL`, codec control bus. |
| `CODEC_SDA` | `PB3` | `I2C0_SDA`, codec control bus. |

### User Interface and Console

| Signal | Pin | Notes |
| --- | --- | --- |
| `BTN0` | `PB0` | Push-to-talk button in the default CLI workflow. |
| `LED0` | `PC6` | Activity indicator toggled by the PTT path. |
| `LED1` | `PC7` | Activity indicator toggled by the playback path. |
| `VCOM TX` | `PA8` | Serial console transmit. |
| `VCOM RX` | `PA9` | Serial console receive. |
| `ENABLE_VCOM` | `PA11` | Enables the mainboard VCOM bridge. |

### Radio and Timing Instrumentation

| Signal | Pin | Source |
| --- | --- | --- |
| `RADIO_ACTIVE` | `PA0` | PRS channel `4` |
| `RX_TIMDET` | `PA3` | PRS channel `1` |
| `TX_CALL` | `PA4` | Software pulse around TX-start calls |
| `RX_COMPLETE` | `PA10` | Software toggle on RX-completion handling |
| `RX_PREDET` | `PB4` | PRS channel `5` |
| `TX_COMPLETE` | `PC4` | Software toggle on TX-completion handling |
| `RX_ACTIVE` | `PC5` | PRS channel `8` |
| `TX_ACTIVE` | `PC8` | PRS channel `9` |
| `TX_SYNCSENT` | `PD3` | PRS channel `10` |
| `RX_FRAMEDET` | `PD4` | PRS channel `11` |

`PA3` is worth calling out: it is also the board SWV pin. The startup code
disables the debug route so the project can use that pin for `RX_TIMDET`.

## Low-Level Routing and Resource Notes

### Audio Transport

- backend: SPI2S over `EUSART1`
- `SPI2S_MCLK_USE_TIMER = 0`, so MCLK is exported from `CMU CLKOUT2`
- `SPI2S_TIMER_MODE_WIRED = 1` in the checked-in build
- derived clocks: `BCLK = 1.536 MHz`, `MCLK = 12.288 MHz`
- `I2C0` control bus runs in standard mode (`100 kbit/s`)
- one record DMA channel and one playback DMA channel are allocated at runtime
  through `DMADRV_AllocateChannel()`

Because the default build uses the wired timer mode, no EXTI lines are consumed
for the BCLK/LRCLK recovery path. If you turn wired mode off, the alternate
configuration uses:

- `SPI2S_BCLK_EXTI = 6`
- `SPI2S_LRCLK_EXTI = 7`
- `SPI2S_GUARD_SRC_PRS = 2`
- `SPI2S_GUARD_TRIG_PRS = 3`
- `SPI2S_GUARD_START_PRS = 6`

### Radio Timing Pins

The project-specific PRS assignments live in `radio_config.h`:

- `RX_TIMDET_PRS = 1`
- `RADIO_ACTIVE_PRS = 4`
- `RX_PREDET_PRS = 5`
- `RX_ACTIVE_PRS = 8`
- `TX_ACTIVE_PRS = 9`
- `TX_SYNCSENT_PRS = 10`
- `RX_FRAMEDET_PRS = 11`

The software-only timing markers are still useful on the bench:

- `TX_CALL` pulses around transmit API calls
- `TX_COMPLETE` toggles when TX completion is handled
- `RX_COMPLETE` toggles when RX completion is handled

## Signal Flow

```text
MAX9867 capture
    -> SPI2S RX DMA
    -> PCM buffers
    -> Opus encoder
    -> RAIL packet TX
    -> RF
    -> RAIL packet RX
    -> Opus decoder
    -> PCM buffers
    -> SPI2S TX DMA
    -> MAX9867 playback
```
