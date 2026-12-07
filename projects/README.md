# Projects

This directory contains the standalone build targets that sit on top of the
shared code under `../common`.

## Applications

- [`walkietalkie`](./walkietalkie/README.md): EFR32FG25-based Sub-GHz audio
  demo for WSTK + `BRD4270B` + `MAX9867EVKIT`, with CLI control, bring-up test
  modes, and exposed timing pins.
- [`kittietalk`](./kittietalk/readme.md): EFR32FG28 handheld-style app with
  display, power-control logic, push-to-talk, and local volume/channel
  controls.

## Bootloader

- [`kittietalk-btl`](./kittietalk-btl/readme.md): Bluetooth AppLoader OTA DFU
  bootloader intended for the `kittietalk` target.

## Shared Code

The project-specific sources are intentionally thin. Most of the reusable
implementation lives in `../common`, including:

- radio and PHY selection helpers
- audio buffer, DMA, and codec plumbing
- button handling
- display drivers
- reusable CLI groups
