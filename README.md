# PIScanner

Barcode / QR code scanner built on a **Raspberry Pi Pico 2 W** and a
**Waveshare Barcode Scanner Module**, written in C with the official
[Raspberry Pi Pico SDK](https://github.com/raspberrypi/pico-sdk).
The device types what it scans on the host computer as a USB keyboard.

See [docs/SPECIFICATION.md](docs/SPECIFICATION.md) for the full specification
(hardware, wiring, protocol, firmware architecture, milestones).

## Status

Milestone **M1 — toolchain bring-up**: the firmware boots, blinks the on-board
LED, feeds the watchdog and logs to the debug UART. Scanner, USB keyboard and
UI come in the next milestones.

## Prerequisites

- CMake ≥ 3.13 and Ninja (or Make)
- Arm GNU toolchain (`arm-none-eabi-gcc` ≥ 13 with newlib)
  - Debian/Ubuntu: `sudo apt install cmake ninja-build gcc-arm-none-eabi libnewlib-arm-none-eabi libstdc++-arm-none-eabi-newlib`
- Optional: [Raspberry Pi Pico VS Code extension](https://marketplace.visualstudio.com/items?itemName=raspberry-pi.raspberry-pi-pico),
  which installs the toolchain, OpenOCD and picotool for you.

## Build

The project targets `pico2_w` / `rp2350-arm-s` and pins **pico-sdk 2.3.1**.

```sh
# Option A: let CMake download the SDK (first configure takes a few minutes)
cmake -S . -B build -G Ninja

# Option B: use an existing SDK checkout
cmake -S . -B build -G Ninja -DPICO_SDK_PATH=/path/to/pico-sdk

cmake --build build
```

Outputs: `build/piscanner.elf` (for SWD) and `build/piscanner.uf2`
(for drag-and-drop).

Use `-DCMAKE_BUILD_TYPE=Release` to compile out debug logs.

## Flash

**With the Raspberry Pi Debug Probe** (recommended, no BOOTSEL needed):

```sh
openocd -f interface/cmsis-dap.cfg -f target/rp2350.cfg \
        -c "adapter speed 5000" \
        -c "program build/piscanner.elf verify reset exit"
```

**Without the probe**: hold BOOTSEL while plugging the Pico 2 W in, then copy
`build/piscanner.uf2` to the `RP2350` drive (or run
`picotool load -x build/piscanner.uf2`).

## Debug logs

Logs are printed on UART0 (GP0 = TX, GP1 = RX) at 115200 8N1. Connect the
Debug Probe's **U** port (probe TX → GP1, probe RX ← GP0, GND → pin 3) and
open its serial port, for example:

```sh
picocom -b 115200 /dev/ttyACM0
```

Expected output:

```
[     xx] INF PIScanner 0.1.0 booting (pico2_w)
```

## Debugging with GDB

```sh
openocd -f interface/cmsis-dap.cfg -f target/rp2350.cfg -c "adapter speed 5000"
# in another terminal
arm-none-eabi-gdb build/piscanner.elf   # or gdb-multiarch
(gdb) target extended-remote :3333
(gdb) monitor reset init
(gdb) load
(gdb) continue
```

## Repository layout

```
CMakeLists.txt          build definition (board, SDK version, libraries)
pico_sdk_import.cmake   standard SDK locator, copied from pico-sdk/external
src/main.c              entry point and main loop
src/board_config.h      pin mapping (spec §4.1)
src/log.h               debug UART logging
docs/SPECIFICATION.md   project specification
.github/workflows/      CI build (uploads the .uf2 / .elf)
```
