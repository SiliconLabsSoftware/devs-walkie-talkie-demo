# Sub-GHz Audio Transfer Demos

This repository contains a small family of Silicon Labs EFR32 audio-over-radio
projects. The applications share code from `common/` and `third_party/`, but
they target different hardware and different user experiences.

- [`walkietalkie`](./projects/walkietalkie/README.md) is a bench-oriented
  Sub-GHz audio demo for `EFR32FG25` on `BRD4270B`, paired with a
  `MAX9867EVKIT`. It exposes a CLI, multiple PHY profiles, and timing pins for
  bring-up work.
- [`kittietalk`](./projects/kittietalk/readme.md) is a handheld-style
  `EFR32FG28` application with display, power control, push-to-talk, and local
  volume/channel controls.
- [`kittietalk-btl`](./projects/kittietalk-btl/readme.md) is the Bluetooth
  AppLoader OTA DFU bootloader intended for the `kittietalk` target.

## Repository Layout

- `common/`: shared audio, radio, DMA, button, display, and CLI modules
- `projects/`: standalone application and bootloader targets
- `third_party/`: vendored dependencies, including Opus
- `resources/`: supporting material and generated docs/assets
- `.github/`: CI/CD workflows and contribution helpers
- `Dockerfile`: optional local build container, also used by the shared release action

## Project Index

- [`projects/README.md`](./projects/README.md): short index of all project targets
- [`projects/walkietalkie/README.md`](./projects/walkietalkie/README.md):
  wiring, CLI, PHY, and low-level signal-routing notes for the FG25/MAX9867
  setup
- [`projects/kittietalk/readme.md`](./projects/kittietalk/readme.md): user
  guide for the FG28 handheld target
- [`projects/kittietalk-btl/readme.md`](./projects/kittietalk-btl/readme.md):
  bootloader build and flashing notes

## Building

Treat the application projects as separate entry points. They share code, but
they do not rely on a single top-level human-facing build flow.

### Native build prerequisites

- GNU Arm Embedded toolchain (CI uses Arm GNU Toolchain 12.2.rel1)
- GNU Make 4.3 or later
- `cmake` and `ninja` for `kittietalk-btl`
- Python 3.11 or later
- Simplicity Commander if you want a CLI flashing flow

Each project vendors the matching Simplicity SDK under its own directory:

- `walkietalkie`: `simplicity_sdk_2025.12.1`
- `kittietalk` / `kittietalk-btl`: `simplicity_sdk_2025.12.3`

### Application builds

```bash
ARM_GCC_DIR=/path/to/arm-gnu-toolchain make -C projects/walkietalkie all
ARM_GCC_DIR=/path/to/arm-gnu-toolchain make -C projects/kittietalk all
```

Useful project-local targets:

```bash
make -C projects/walkietalkie clean
make -C projects/walkietalkie cppcheck
make -C projects/walkietalkie tidy

make -C projects/kittietalk clean
make -C projects/kittietalk cppcheck
make -C projects/kittietalk tidy
```

### Bootloader build

```bash
cd projects/kittietalk-btl/cmake_gcc
cmake --preset project
cmake --build --preset default_config
```

### Docker build

The repo `Dockerfile` installs the Arm GNU toolchain, CMake, Ninja, Python 3,
and Simplicity Commander for an optional container-based local build.

```bash
docker build -t subghz-audio-transfer .
docker run --rm -it -v "$(pwd):/workspace" subghz-audio-transfer \
  bash -lc 'cd /workspace && make -C projects/walkietalkie all'
```

Swap the last command for `projects/kittietalk` when building the handheld
target.

### Native CI builds

Firmware CI and SonarQube build directly on Linux x64 runners, without building
or running this repository's Dockerfile. Their shared setup action installs
Python 3.12 and checksum-verifies Arm GNU Toolchain 12.2.rel1. SonarQube also
installs SonarScanner CLI 6.1.0 and downloads the build wrapper from the configured
SonarQube server so it matches the server's CFamily analyzer.

The setup installs missing system utilities with `apt-get` (using passwordless
`sudo` for non-root runners), and requires GNU Make 4.3 or later. Both workflows
use the internal `[large, jammy]` runner pool. GitHub Actions caching is disabled.
Firmware toolchains and Sonar analyzer data use job-local `RUNNER_TEMP` storage.
Build and analysis outputs in the checkout are removed by workspace cleanup.
No cache archives are uploaded or restored.

The release workflow delegates to `devs-release-tool`, whose build still uses
the Dockerfile.

## Installing

Simplicity Commander installs use different executable names on different
hosts. The examples below use `commander-cli`; replace it with `commander` if
that is what your install provides.

```bash
commander-cli flash \
  projects/walkietalkie/build/efr32/RELEASE/DEFAULT/walkietalkie.s37 \
  --device EFR32FG25B222F1920IM56

commander-cli flash \
  projects/kittietalk/build/efr32/RELEASE/DEFAULT/kittietalk.s37 \
  --device EFR32FG28B322F1024IM68
```

For the bootloader target, see
[`projects/kittietalk-btl/readme.md`](./projects/kittietalk-btl/readme.md) for
the generated CMake build layout and output files.

## Where To Start

- Start with [`projects/walkietalkie/README.md`](./projects/walkietalkie/README.md)
  if you want the simplest radio/audio bring-up path on WSTK hardware.
- Start with [`projects/kittietalk/readme.md`](./projects/kittietalk/readme.md)
  if you are working on the handheld board and its local UI.
- Add [`projects/kittietalk-btl/readme.md`](./projects/kittietalk-btl/readme.md)
  if you also need the OTA/AppLoader bootloader side.
