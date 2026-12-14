# PIScanner — Project Specification

| | |
|---|---|
| **Status** | Draft v0.2 |
| **Date** | 2026-12-07 |
| **Target board** | Raspberry Pi Pico 2 W (RP2350A + CYW43439 wireless) |
| **Scanner** | Waveshare Barcode Scanner Module, 1D/2D, USB + UART (Amazon ASIN B07DFL41JQ) |
| **Debug** | Raspberry Pi Debug Probe (SWD + UART) |
| **Language / SDK** | C/C++ with the official Raspberry Pi Pico SDK (`pico-sdk`) |

---

## 1. Purpose and scope

PIScanner is a standalone 1D/2D barcode and QR code scanner built from a
Raspberry Pi Pico 2 W and a Waveshare barcode scanner module. The Pico drives the
scanner over UART, receives decoded data, and forwards it to a host computer
over USB.

The firmware is written **as low-level as practical**:

- Bare-metal C/C++ on top of the official `pico-sdk` (no Arduino core, no
  MicroPython, no RTOS in v1).
- Direct use of the SDK hardware libraries (`hardware_uart`, `hardware_gpio`,
  `hardware_irq`, `hardware_dma`, `hardware_pwm`, `hardware_watchdog`) rather
  than higher-level wrappers.
- Waveshare libraries and demo code may be used or ported for the scanner
  protocol. Waveshare publishes Arduino / Raspberry Pi examples rather than a
  `pico-sdk` library, so the expected outcome is a thin, self-written C driver
  that follows Waveshare's documented command set.

### 1.1 Goals

1. Read 1D and 2D codes (EAN/UPC, Code 128, Code 39, QR, Data Matrix, PDF417…).
2. **Type what is scanned** on the host as a USB keyboard, with no host-side
   driver, and with a **configurable output keyboard layout** (AZERTY, QWERTY…)
   so characters come out right whatever the host's language setting.
3. Configure the scanner from the Pico (scan mode, enabled symbologies, baud
   rate) using the module's serial command protocol.
4. Provide user feedback (LED, optional buzzer) and a physical trigger button.
5. Document the hardware assembly (pin mapping and wiring diagram).

### 1.2 Non-goals (v1)

- Wireless transport. The Pico 2 W radio (Wi-Fi + Bluetooth LE) is not used in
  v1, but the architecture keeps the door open for a Bluetooth HID keyboard
  later (see §9).
- On-device display or storage of scan history.
- Battery power management (v1 is USB-powered).
- Decoding images on the RP2350; decoding is done by the scanner module.

---

## 2. System overview

```
 +-----------+   USB (HID + CDC)   +----------------+   UART 3.3 V TTL   +---------------------+
 |  Host PC  | <-----------------> | Pico 2 W      | <----------------> | Waveshare Barcode   |
 +-----------+     5 V power       |                |  5 V supply (VBUS) | Scanner Module      |
                                   |  GPIO: button, |------------------> |                     |
                                   |  LED, buzzer   |                    +---------------------+
                                   +----------------+
```

Data flow: trigger (button or host command) → Pico sends *scan* command over
UART → module decodes → module sends decoded string terminated by CR (and/or
LF) → Pico parses the frame → Pico emits it to the host as USB keyboard input
(HID) and/or a line on the USB serial port (CDC) → LED/buzzer feedback.

---

## 3. Hardware

### 3.1 Bill of materials

| # | Item | Qty | Notes |
|---|------|-----|-------|
| 1 | Raspberry Pi Pico 2 W (RP2350A, 4 MB flash, CYW43439) | 1 | "WH" version (pre-soldered headers + 3-pin JST-SH debug connector) recommended |
| 2 | Waveshare Barcode Scanner Module (1D/2D, USB + UART) | 1 | Amazon ASIN B07DFL41JQ |
| 3 | 4-pin cable / jumper wires for scanner UART header | 1 set | Usually supplied with the module |
| 4 | Momentary push button | 1 | Trigger |
| 5 | Active piezo buzzer, 3.3 V, or passive buzzer + NPN transistor | 1 | Optional |
| 6 | LED + 330 Ω resistor | 1 | Optional (on-board LED is used by default) |
| 7 | 100 µF electrolytic + 100 nF ceramic capacitor | 1 each | Decoupling on the scanner 5 V rail |
| 8 | Half-size breadboard or perfboard | 1 | Prototype |
| 9 | USB cable (Micro-USB on Pico 2 W) | 1 | Power + data to host |
| 10 | Raspberry Pi Debug Probe | 1 | SWD + UART bridge, with its JST-SH cables. See §4.4 |
| 11 | Second USB cable (Micro-USB on Debug Probe) | 1 | Development only |

### 3.2 Raspberry Pi Pico 2 W key characteristics

- RP2350A, dual Arm Cortex-M33 (or Hazard3 RISC-V) at 150 MHz, 520 KB SRAM,
  4 MB QSPI flash.
- 26 user GPIOs at 3.3 V logic, 2 UARTs, 2 SPI, 2 I²C, 12 PIO state machines.
- USB 1.1 device/host on the Micro-USB connector.
- Infineon CYW43439 Wi-Fi 4 / Bluetooth 5.2 chip, connected over an internal
  SPI on GP23, GP24, GP25 and GP29. **These GPIOs are not available** to the
  application.
- The on-board LED is wired to the wireless chip (`CYW43_WL_GPIO_LED_PIN`), not
  to GP25. Driving it requires `pico_cyw43_arch_none` and
  `cyw43_arch_gpio_put()`.
- 3-pin SWD debug connector (SWCLK, GND, SWDIO).
- `VBUS` (pin 40) exposes the 5 V USB supply; `3V3(OUT)` (pin 36) is the
  on-board regulator output (≤ 300 mA recommended).

### 3.3 Waveshare Barcode Scanner Module

The purchased part (Amazon ASIN B07DFL41JQ, "Waveshare Barcode Scanner Module
1D/2D Codes Reader with USB and UART Interface") is the base *Barcode Scanner
Module*, not the (B)–(E) variants. Values below are from Waveshare's user
manual for that module.

| Parameter | Value |
|-----------|-------|
| Supply | 5 V |
| Current | ~135 mA scanning, ~58 mA standby, ~2 mA sleep |
| Interfaces | UART (TTL) and USB (Micro-USB, HID keyboard or virtual COM) |
| UART default | 9600 bps, 8N1, no flow control |
| Connector | 4 pins: VCC, TX, RX, GND |
| Scan modes | Manual (button on module), Command (host-triggered), Continuous, Sensing (motion/brightness) |
| Factory-enabled codes | Codabar, Code 39/93, UPC/EAN, Code 128/GS1-128, GS1 DataBar, QR, Data Matrix, PDF417 |
| Optional codes | Code 11, Interleaved 2 of 5, Matrix 2 of 5, MSI, Industrial 2 of 5 |
| Dimensions | 53.3 × 21.4 mm |
| Operating temperature | 0 to 60 °C |

**Logic level.** The RP2350 GPIOs are 3.3 V. The scanner's UART is specified
as TTL; before connecting, measure the idle voltage on the module's TX pin.
If it is above 3.6 V, a level shifter or a resistor divider (e.g. 1 kΩ / 2 kΩ)
must be inserted on the scanner TX → Pico RX line. The Pico TX (3.3 V) driving
the scanner RX is expected to be within the module's input threshold.

### 3.4 Power budget

| Consumer | Typical | Peak |
|----------|---------|------|
| Pico 2 W (active, USB, radio off) | ~25 mA | ~50 mA |
| Scanner module | 58 mA | 135 mA (+ inrush on illumination) |
| Buzzer + LED | ~15 mA | 30 mA |
| **Total from USB** | **~100 mA** | **~215 mA** |

Well within a standard 500 mA USB 2.0 port. The scanner is powered from
`VBUS` (5 V) and **not** from `3V3(OUT)`.

---

## 4. Wiring and assembly plan

### 4.1 Pin mapping

| Function | Pico 2 W GPIO | Pico 2 W physical pin | Peripheral / connects to | Direction |
|----------|-------------|---------------------|--------------------------|-----------|
| Scanner UART TX | GP4 | 6 | UART1 TX → scanner **RX** | Out |
| Scanner UART RX | GP5 | 7 | UART1 RX ← scanner **TX** | In |
| Scanner 5 V | — (VBUS) | 40 | Scanner **VCC** | Power |
| Scanner GND | — (GND) | 38 | Scanner **GND** | Power |
| Trigger button | GP15 | 20 | Button to GND (internal pull-up) | In |
| Button GND | — (GND) | 18 | Button other leg | Power |
| Buzzer | GP16 | 21 | Buzzer + (PWM slice 0 A) | Out |
| Buzzer GND | — (GND) | 23 | Buzzer − | Power |
| External LED (optional) | GP17 | 22 | 330 Ω → LED anode, cathode → GND | Out |
| Status LED | WL_GPIO0 (CYW43) | — (on-board) | On-board LED, via wireless chip | Out |
| Debug UART TX | GP0 | 1 | UART0 TX → Debug Probe UART **RX** | Out |
| Debug UART RX | GP1 | 2 | UART0 RX ← Debug Probe UART **TX** | In |
| Debug UART GND | — (GND) | 3 | Debug Probe UART GND | Power |
| SWD | SWCLK / GND / SWDIO | 3-pin debug connector | Debug Probe "D" port | — |
| Reserved (wireless) | GP23, GP24, GP25, GP29 | — | CYW43439, do not use | — |

Rationale:

- UART1 on GP4/GP5 is dedicated to the scanner so UART0 (GP0/GP1) stays free
  for the debug probe's serial bridge.
- GP15/GP16/GP17 sit on the same side of the board, which keeps the prototype
  wiring short.
- No pin used by the wireless chip (GP23/24/25/29) is assigned.
- All pins are configurable in a single header (`board_config.h`, see §6.2).

### 4.2 Wiring rules

1. Cross the UART lines: Pico TX → scanner RX, scanner TX → Pico RX.
2. Common ground between Pico, scanner, buzzer and button.
3. Place the 100 µF + 100 nF capacitors across scanner VCC/GND, close to the
   module connector, to absorb illumination current spikes.
4. Do not connect the scanner's own Micro-USB port while it is powered from
   the Pico.
5. Check the scanner TX level before first power-up (§3.3).

### 4.3 Wiring diagram

A schematic and breadboard diagram will be added in a later step as
`docs/wiring/` (KiCad schematic + Fritzing or SVG breadboard view), generated
from the pin mapping above. Text version:

```
 Raspberry Pi Pico 2 W                        Waveshare Scanner
 -------------------                          -----------------
 pin 40  VBUS  ------------+----------------> VCC (5 V)
                           = 100 µF + 100 nF
 pin 38  GND   ------------+----------------> GND
 pin 6   GP4 (UART1 TX) --------------------> RX
 pin 7   GP5 (UART1 RX) <-------------------- TX

 pin 20  GP15 ----[ push button ]---- pin 18 GND
 pin 21  GP16 ----( buzzer + )( buzzer - )---- pin 23 GND
 pin 22  GP17 ----[ 330 Ω ]----|>| LED ---- GND        (optional)
```

### 4.4 Raspberry Pi Debug Probe

The Debug Probe provides both an SWD (CMSIS-DAP) interface and a USB-to-UART
bridge on a single USB connection to the development PC.

| Debug Probe port | Cable | Connects to on Pico 2 W |
|------------------|-------|-------------------------|
| **D** (SWD) | 3-pin JST-SH to JST-SH (or to 0.1" female) | 3-pin debug connector: SWCLK, GND, SWDIO |
| **U** (UART) | 3-pin JST-SH to 0.1" female | Probe TX (orange) → GP1 (pin 2), probe RX (yellow) ← GP0 (pin 1), GND (black) → pin 3 |

```
 Development PC ==USB==> [ Debug Probe ] --D (SWD)--> Pico 2 W debug connector
                                          --U (UART)-> GP0/GP1/GND (pins 1-3)
 Host PC (or same PC) ==USB==> Pico 2 W Micro-USB  (power + HID keyboard + CDC)
```

The Pico 2 W is always powered from its own USB connector; the Debug Probe
does not power the target.

**Workflow**

- *Flash and run* (no BOOTSEL needed):
  ```sh
  openocd -f interface/cmsis-dap.cfg -f target/rp2350.cfg \
          -c "adapter speed 5000" \
          -c "program build/piscanner.elf verify reset exit"
  ```
- *Debug*: start OpenOCD with the same `-f` options (without `program`), then
  `arm-none-eabi-gdb build/piscanner.elf` (or `gdb-multiarch`) and
  `target extended-remote :3333`, `monitor reset init`, `load`, `continue`.
  The official VS Code Pico extension wraps the same steps.
- *Logs*: the firmware's debug output goes to UART0 at 115200 8N1 and appears on
  the Debug Probe's virtual COM port (`/dev/ttyACM*` on Linux, `COMx` on
  Windows). Logs never go to the Pico's own USB port, which is reserved for
  the keyboard and CDC interfaces.
- OpenOCD must be the Raspberry Pi fork (or upstream ≥ 0.12 with RP2350
  support); the Pico VS Code extension installs a suitable build.

### 4.5 Enclosure (later)

Out of scope for v1. A 3D-printed handheld enclosure may be designed once the
scanner variant and board layout are fixed.

---

## 5. Scanner communication protocol

### 5.1 Physical layer

UART1, 9600 bps 8N1 at boot (factory default). The firmware may switch the
module to 115200 bps through a configuration command, then reconfigure UART1
to match and save the setting to the module's flash.

### 5.2 Decoded data

In the default output mode the module sends the decoded payload as raw bytes
followed by a terminator (CR `0x0D`, configurable to CR LF). The firmware
accumulates bytes until the terminator or an inter-byte timeout (50 ms) and
treats the buffer as one scan.

Maximum payload: QR codes can carry several kilobytes; the receive buffer is
sized at **4 KB** in v1, and longer payloads are truncated with an error flag.

### 5.3 Command frames

The module uses a register ("zone bit") read/write protocol. Layout inferred
from Waveshare's manual examples (to be confirmed against the full setup
manual of the purchased variant):

**Host → module**

| Field | Size | Value |
|-------|------|-------|
| Head | 2 | `0x7E 0x00` |
| Type | 1 | `0x07` read zone, `0x08` write zone, `0x09` save zone to EEPROM |
| Length | 1 | Number of data bytes |
| Address | 2 | Zone address, big-endian |
| Data | n | Value(s) to write, or number of bytes to read |
| CRC | 2 | CRC-16/CCITT over Type…Data, big-endian; `0xAB 0xCD` disables the check |

**Module → host (acknowledge)**

| Field | Size | Value |
|-------|------|-------|
| Head | 2 | `0x02 0x00` |
| Type | 1 | `0x00` = success |
| Length | 1 | Number of data bytes |
| Data | n | Read value(s) |
| CRC | 2 | CRC-16/CCITT |

**Commands used by the firmware**

| Action | Frame | Expected answer |
|--------|-------|-----------------|
| Trigger one scan (command mode) | `7E 00 08 01 00 02 01 AB CD` | `02 00 00 01 00 33 31` |
| Save settings to EEPROM | `7E 00 09 01 00 00 DE C8` | ack |
| Query baud rate | `7E 00 07 01 00 2A 02 D8 0F` | `02 00 00 02 <lo> <hi> <crc>` |
| Set 9600 bps | `7E 00 08 01 00 D9 D3 20 38` | ack |
| Enable command-trigger mode | write zone `0x0002`, set bit0 = 1 | ack |

Because the decoded data and acknowledge frames share the same RX line, the
parser is a small state machine: a frame starting with `0x02 0x00` while a
command is pending is treated as an acknowledge; anything else is scan data.

---

## 6. Firmware architecture

### 6.1 Principles

- Single-threaded super-loop on core 0, interrupt-driven I/O. Core 1 is unused
  in v1 (reserved for future work).
- No dynamic allocation after initialisation; all buffers are static.
- Hardware access only through `pico-sdk` `hardware_*` APIs, or direct register
  access through `hardware/structs/*` where the SDK API is insufficient.
- Each module exposes a small C API (`module_init()`, `module_task()`, …) and
  hides its state.

### 6.2 Module breakdown

| Module | Files | Responsibility |
|--------|-------|----------------|
| Board config | `src/board_config.h` | Pin numbers, UART instance, baud rates, buffer sizes |
| Scanner driver | `src/scanner/scanner.{h,c}` | UART1 init, RX ring buffer filled from UART IRQ, frame parser, command encoder, CRC-16 |
| USB output | `src/usb/usb_output.{h,c}`, `usb_descriptors.c`, `tusb_config.h` | TinyUSB composite device: HID keyboard + CDC; paced key report queue |
| Keyboard layouts | `src/kbd/kbd_layout.{h,c}`, `src/kbd/layouts/*.c` | Text (UTF-8) → HID usage + modifiers, one table per layout (see §6.5) |
| Settings | `src/settings/settings.{h,c}` | Persistent settings (layout, scan mode, terminator) in the last flash sector |
| Input | `src/input/button.{h,c}` | Debounced trigger button (GPIO IRQ + 20 ms timer debounce) |
| Feedback | `src/feedback/feedback.{h,c}` | LED patterns (on-board LED through `cyw43_arch`) and buzzer beeps via PWM, non-blocking |
| Application | `src/main.c` | Init sequence, state machine, watchdog |
| Logging | `src/log.h` | `printf`-style logging to UART0 (debug builds only) |

### 6.3 Application state machine

```
          +--------+  init OK   +------+  button / host "SCAN"  +----------+
 boot --> |  INIT  | ---------> | IDLE | ---------------------> | SCANNING |
          +--------+            +------+                        +----------+
              | init fail          ^   ^                          |      |
              v                    |   |  data received           |      | timeout (3 s)
          +-------+                |   +---- (emit + beep) -------+      |
          | ERROR |                +-------------------------------------+
          +-------+  (LED fast blink, retry every 2 s)
```

- **INIT**: clocks, GPIO, UART1, TinyUSB; probe scanner with a baud-rate query;
  apply configuration (command mode, CR terminator); save to EEPROM once.
- **IDLE**: LED solid. Waits for trigger.
- **SCANNING**: sends trigger command, LED blinks, waits for data or timeout.
- **ERROR**: scanner not responding; retries probe periodically.

Optional *continuous mode* (compile-time or host command) puts the module in
its own continuous/sensing mode and the Pico only forwards data.

### 6.4 USB interface

- Composite device (TinyUSB, bundled with `pico-sdk`):
  - **HID keyboard** (primary output): types exactly what was scanned, followed
    by a configurable suffix (Enter by default, or Tab, or nothing), so it
    works in any text field like a commercial scanner ("keyboard wedge").
  - **CDC ACM**: one line per scan (`<payload>\r\n`) and a simple text command
    interface: `SCAN`, `MODE MANUAL|CMD|CONT`, `LAYOUT <id>`, `SUFFIX
    ENTER|TAB|NONE`, `BAUD <n>`, `SAVE`, `VERSION`.
- Keyboard layout: see §6.5.
- USB VID/PID: Raspberry Pi VID `0x2E8A` with a development PID during
  prototyping; a proper PID must be obtained before any distribution.

### 6.5 Output keyboard layout

A USB keyboard sends *key positions* (HID usage codes), not characters; the
host turns them into characters using **its own** layout setting. To type the
scanned text correctly, the firmware must know the host's layout and pick the
key + modifier combination that produces each character on that layout. For
example, `1` is the unshifted top-row key on QWERTY but needs Shift on AZERTY,
and `a`/`q`, `z`/`w`, `m`/`;` are swapped.

**Requirements**

- Supported layouts in v1: `FR` (French AZERTY, default), `US` (US QWERTY).
  Planned next: `BE` (Belgian AZERTY), `CH-FR`, `UK`, `DE` (QWERTZ).
- The active layout is selected at runtime and saved in flash:
  - CDC command `LAYOUT FR|US|…`;
  - **configuration barcodes**: scanning a QR code whose content is
    `#PISCANNER:LAYOUT=FR` switches the layout and is not typed (a printable
    sheet will be provided in `docs/config-codes.pdf`);
  - build-time default `-DPISCANNER_KBD_LAYOUT=FR`.
- Each layout is a table mapping a Unicode code point to `{usage, modifiers}`
  where modifiers include Shift and AltGr (Right Alt). Characters that need a
  dead key (e.g. `^`, `¨`, `~` on AZERTY) are sent as dead key + Space.
- Non-ASCII characters that exist on the layout (e.g. `é è à ç ù` on AZERTY)
  are typed directly; the scanned payload is decoded as UTF-8 for this.
- Characters with no mapping on the active layout are replaced by `?`, counted,
  and reported on the CDC port. (Windows Alt+numpad entry is a possible
  later option but is OS-specific.)
- Control characters in the payload: CR/LF → Enter, TAB → Tab, GS (`0x1D`, used
  in GS1 codes) → configurable (ignore by default); others are dropped.
- Typing pace: one key press + release per 1 ms HID poll interval by default,
  configurable delay (0–20 ms) for slow host applications. A 4 KB QR code is
  therefore typed in about 8–10 s at the default rate.
- Caps Lock / Num Lock: the firmware reads the host's LED output report and,
  if Caps Lock is on, inverts Shift for letters so the output is still correct.
- Unit tests check every printable ASCII character for each layout against a
  reference table.

### 6.6 Interrupts and timing

| Source | Handler | Work done |
|--------|---------|-----------|
| UART1 RX | `scanner_uart_irq()` | Push bytes into 4 KB ring buffer; nothing else |
| GPIO15 falling edge | `button_irq()` | Start debounce alarm |
| Hardware alarm | debounce / timeouts | Set flags |
| USB | TinyUSB (`tud_task()` in main loop) | — |

Main loop: `tud_task(); scanner_task(); button_task(); app_task(); feedback_task(); watchdog_update();`
with a target loop period below 1 ms.

### 6.7 Error handling

- Watchdog enabled with an 8 s timeout.
- UART framing/overrun errors are counted and logged; the ring buffer is reset
  on overrun.
- Scanner command timeout: 500 ms, 3 retries, then ERROR state.

---

## 7. Build system and toolchain

### 7.1 Requirements

| Tool | Version |
|------|---------|
| `pico-sdk` | 2.x (latest stable at time of writing: 2.3.1), as a git submodule in `lib/pico-sdk` |
| CMake | ≥ 3.13 |
| Arm GNU Toolchain (`arm-none-eabi-gcc`) | ≥ 13 |
| Ninja or Make | any recent |
| `picotool` | matching SDK version (fetched automatically by the SDK if missing) |
| Optional | VS Code + official Raspberry Pi Pico extension, OpenOCD for SWD |

### 7.2 Repository layout

```
PIScanner/
├── CMakeLists.txt
├── pico_sdk_import.cmake
├── lib/
│   └── pico-sdk/              (git submodule)
├── src/
│   ├── main.c
│   ├── board_config.h
│   ├── log.h
│   ├── scanner/
│   ├── usb/
│   ├── kbd/                (layout tables)
│   ├── settings/
│   ├── input/
│   └── feedback/
├── test/                      (host-side unit tests: CRC, frame parser, HID mapping)
├── docs/
│   ├── SPECIFICATION.md
│   └── wiring/
└── .github/workflows/build.yml
```

### 7.3 Build configuration

- `PICO_BOARD=pico2_w`, `PICO_PLATFORM=rp2350-arm-s` (Cortex-M33). A RISC-V build
  (`rp2350-riscv`) is a stretch goal.
- Build commands:
  ```sh
  git submodule update --init --recursive
  cmake -S . -B build -G Ninja -DPICO_BOARD=pico2_w
  cmake --build build
  ```
- Output: `build/piscanner.elf` and `build/piscanner.uf2`. During development,
  flash the `.elf` over SWD with the Debug Probe (§4.4). Without the probe, hold
  BOOTSEL and copy the `.uf2`, or use `picotool load -x build/piscanner.uf2`.
- Libraries linked: `pico_stdlib`, `hardware_uart`, `hardware_gpio`,
  `hardware_irq`, `hardware_pwm`, `hardware_watchdog`, `hardware_flash`,
  `pico_cyw43_arch_none` (on-board LED only, radio off), `tinyusb_device`,
  `tinyusb_board`.
- `stdio` over UART0 in debug builds; disabled in release builds so USB is
  used only by the HID/CDC device.

### 7.4 Continuous integration

GitHub Actions workflow builds the firmware on every push and pull request and
uploads the `.uf2` as an artifact. Host-side unit tests run with CTest.

---

## 8. Testing and validation

| Level | What | How |
|-------|------|-----|
| Unit (host) | CRC-16, frame encoder/parser, text→HID mapping for every layout | CTest, plain C, no hardware |
| Integration | UART link to scanner, command acknowledges | On target, logs on UART0 |
| System | Scan reference sheet of codes (EAN-13, Code 128, QR, Data Matrix, PDF417) and compare host output | Manual test checklist in `docs/TESTING.md` |
| Robustness | Rapid repeated triggers, 4 KB QR, unplug/replug scanner, USB re-enumeration | Manual |

### 8.1 Acceptance criteria (v1)

1. Pressing the trigger button scans a code and types it on the host within
   300 ms of decode.
2. EAN-13, Code 128, QR and Data Matrix samples are read correctly 10/10 times.
3. A QR code containing all printable ASCII characters plus `é è à ç` is typed
   correctly on a host set to French AZERTY with layout `FR`, and on a host set
   to US QWERTY with layout `US`.
4. The same scan appears on the CDC port.
5. The device enumerates on Windows, macOS and Linux without a driver.
6. Disconnecting the scanner puts the device in ERROR state, and it recovers on
   reconnection without a reset.

---

## 9. Milestones

| # | Milestone | Deliverable |
|---|-----------|-------------|
| M0 | Specification | This document |
| M1 | Toolchain | CMake project, `pico-sdk` submodule, blink + UART0 log, SWD flashing/debugging with the Debug Probe, CI build |
| M2 | Scanner driver | UART1 link, scan data printed on debug UART |
| M3 | Command protocol | Trigger/configure scanner from the Pico, CRC, unit tests |
| M4 | USB output | HID keyboard + CDC composite device, `FR` and `US` layouts, settings in flash |
| M5 | UX | Button, LED, buzzer, state machine, watchdog |
| M6 | Assembly docs | Wiring diagram (schematic + breadboard), photos |
| M7 (later) | Bluetooth | Optional BLE HID keyboard output using the Pico 2 W radio |

---

## 10. References

- Raspberry Pi Pico 2 datasheet — <https://pip-assets.raspberrypi.com/categories/1005-raspberry-pi-pico-2/documents/RP-008299-DS-3-pico-2-datasheet.pdf>
- Raspberry Pi Pico 2 W datasheet and Debug Probe documentation — <https://www.raspberrypi.com/documentation/microcontrollers/>
- Raspberry Pi Pico SDK — <https://github.com/raspberrypi/pico-sdk>
- Waveshare Barcode Scanner Module wiki — <https://www.waveshare.com/wiki/Barcode_Scanner_Module>
- Waveshare Barcode Scanner Module (B), (C), (D), (E) wikis — <https://www.waveshare.com/wiki/Barcode_Scanner_Module_(B)> etc.

---

## 11. Open questions

1. **Scanner TX voltage level.** Measure the module's TX idle level before the
   first connection; add a level shifter if it is above 3.6 V (§3.3).
2. **Additional layouts.** Which layouts beyond `FR` and `US` are needed first?
3. **Power.** USB only for now; a battery option could follow together with
   Bluetooth output.

### Resolved

- Scanner: Waveshare Barcode Scanner Module, base model (ASIN B07DFL41JQ).
- Board: Raspberry Pi Pico 2 W.
- Debugging: Raspberry Pi Debug Probe (SWD + UART).
- Output: USB HID keyboard typing the scanned text, with a configurable output
  layout (default French AZERTY).
