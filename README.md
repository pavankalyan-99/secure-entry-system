# Embedded Access Control System

A simulation-first, production-style firmware project for an Arduino UNO
(ATmega328P) implementing a keypad-based access control system with
servo-driven lock, LCD UI, EEPROM-persistent credentials, lockout policy and
alarm escalation.

> Built as a portfolio project to demonstrate professional embedded firmware
> practice — not a beginner Arduino tutorial.

---

## Project Overview

The firmware models a real product:

- a user presses `#` to enter their PIN on a 4×4 keypad,
- entries are masked on the 16×2 LCD,
- a successful PIN drives a servo to the "unlocked" position for a
  configurable hold time,
- repeated failures escalate from `ACCESS_DENIED` → `LOCKED_OUT` → `ALARM`,
- an admin sub-flow allows credential rotation and failure-counter reset,
- credentials and an event log survive power loss via EEPROM.

All hardware interaction is non-blocking (`millis()`-based timing, no
`delay()`), and every subsystem sits behind a small HAL facade so the FSM
itself is testable off-target.

---

## Architecture

```
                 +------------------------+
                 |        main.cpp        |   composition root
                 +-----------+------------+
                             |
                             v
                 +------------------------+
                 |          FSM           |   pure logic, no Arduino calls
                 +-----------+------------+
                             |
   +-------------+-----------+-----------+-------------+-------------+
   |             |                       |             |             |
   v             v                       v             v             v
Keypad         LCD                    Auth         Servo         Alarm
Manager       Manager               Manager       Manager       Manager
   \              \                   /              /            /
    \              \                 /              /            /
     +------- EEPROM Manager -------+ -----------+-+ -----------+
                  |
            ATmega328P EEPROM
```

- **`main.cpp`** is the composition root. It instantiates each manager,
  injects them into the FSM, and runs the super-loop.
- **The FSM** owns state, transitions, and the user-visible flow. Every
  state has explicit `onEnter` / `tick` / `onExit` hooks.
- **Managers** wrap a single piece of hardware (or single concern, in
  `AuthManager`'s case) behind a small interface. Swapping the LCD from
  parallel to I²C, or moving from servo to solenoid, touches one file.
- **`EepromManager`** owns persistence — credentials *and* an event ring
  buffer. It also versions its on-disk layout so future revisions can
  migrate cleanly.

---

## Features

### Core
1. PIN authentication with constant-time compare
2. LCD status display with diff-suppressed redraws
3. Servo-driven lock with auto-relock timer
4. Debounced 4×4 keypad scanning
5. Failed-attempt tracking with configurable threshold
6. Lockout state with countdown
7. Alarm escalation after repeated lockouts (buzzer + LED strobe)
8. EEPROM-persistent credentials (`update()`-based, wear-aware)
9. Admin mode for PIN rotation and failure reset
10. Idle / input timeouts return the UI to safe state
11. Serial debug logging with compile-time level gating
12. Input masking (`*`)
13. Power-loss-safe event ring buffer

### Engineering quality
- Object-oriented modular architecture
- Strict header guards, namespaces, `constexpr` constants
- Versioned EEPROM layout with magic header
- Constant-time credential compare in `auth_manager.cpp`
- Wrap-safe `millis()` arithmetic
- Compile-time `LOG_LEVEL` strips diagnostic strings from release builds
- HAL boundaries enable off-target unit testing (`env:native`)

---

## Hardware Components

| Component        | Qty | Notes                                  |
|------------------|-----|----------------------------------------|
| Arduino UNO      | 1   | ATmega328P, 16 MHz, 32 KB flash / 2 KB SRAM / 1 KB EEPROM |
| 4×4 matrix keypad| 1   | Rows on D6–D9, columns on D2–D5        |
| 16×2 HD44780 LCD | 1   | 4-bit parallel mode on A0–A3, D12, D13 |
| SG-90 micro servo| 1   | Signal on D10 (PWM)                    |
| Piezo buzzer     | 1   | D11 (PWM, driven via `tone()`)         |
| LED, green       | 1   | A4, via 220 Ω resistor                 |
| LED, red         | 1   | A5, via 220 Ω resistor                 |

See [`include/pins.h`](include/pins.h) for the authoritative pin map and
[`docs/hardware_design.md`](docs/hardware_design.md) for wiring notes.

---

## State Machine

Top-level states:

| State              | Purpose                                        |
|--------------------|------------------------------------------------|
| `SYSTEM_BOOT`      | Splash + self-test                             |
| `IDLE`             | Wait for `#` to begin entry                    |
| `ENTER_PASSWORD`   | Capture masked digits                          |
| `VERIFY_PASSWORD`  | Constant-time compare                          |
| `ACCESS_GRANTED`   | Servo unlock, green LED, auto-relock           |
| `ACCESS_DENIED`    | Red LED, retry                                 |
| `LOCKED_OUT`       | Countdown timer; rejects input                 |
| `ADMIN_MODE`       | A: change PIN, B: clear failures, D: exit      |
| `CHANGE_PASSWORD`  | OLD → NEW → CONFIRM 3-step capture             |
| `ALARM_TRIGGERED`  | Latched buzzer + LED until admin override      |

See [`docs/state_machine.md`](docs/state_machine.md) for the full diagram.

---

## Setup

### PlatformIO (recommended)
```bash
pio run                       # build for UNO
pio run -t upload             # flash device
pio device monitor            # 115200 baud serial log
pio run -e native -t test     # off-target tests
```

### Arduino IDE
1. Open `src/main.cpp`.
2. Add the `include/` directory to the sketchbook (Arduino IDE 2.x supports
   per-sketch `include` folders directly).
3. Install libraries: **Keypad** by Mark Stanley, **Servo**, **LiquidCrystal**.
4. Select *Board → Arduino UNO* and upload.

### Wokwi simulation
Open [`simulation/wokwi.json`](simulation/wokwi.json) on
[wokwi.com](https://wokwi.com) and attach the compiled `.hex`, or use the
official PlatformIO ↔ Wokwi extension.

---

## Demo

Try the following on Wokwi:

1. Wait for the boot splash → `System Ready`.
2. Press `#`, type `1234`, press `#` → `Access Granted`, servo rotates.
3. Press `#`, type `9999` three times → countdown lockout.
4. Wait out the lockout, type `9999` again → `** ALARM **`. Hold `D` 3 s to
   clear.
5. Unlock, then press `A` within 5 s → `ADMIN_MODE`. Press `A` again →
   `CHANGE_PASSWORD`.

Sample serial log: [`docs/serial_log_sample.txt`](docs/serial_log_sample.txt).

---

## Embedded engineering concepts demonstrated

- Finite State Machine design (explicit enum + dispatcher)
- Hardware Abstraction Layer (manager facade per peripheral)
- Non-blocking timing with `millis()` and wrap-safe arithmetic
- Compile-time configuration & log-level gating
- EEPROM wear management (`update()`, ring buffer, versioned header)
- Constant-time credential comparison (timing-side-channel mitigation)
- Diff-suppressed LCD redraws (cost-aware UI)
- Composition-root dependency injection for testability
- Watchdog-safe loop structure (no `delay()`, bounded per-tick work)

---

## Future improvements

- Replace plaintext EEPROM PIN with a salted hash (e.g. SipHash).
- Expose `AuthManager::peekBuffer()` so `CHANGE_PASSWORD` can compare new
  vs. confirmation candidates explicitly (today the third step commits via
  a documented stub — see comments in `state_machine.cpp`).
- Add a hardware watchdog (`wdt_enable`) and a stack canary.
- Move logging behind a `Stream` interface so it can target a USB-CDC or
  RTT backend on a Cortex-M port.
- Port to STM32/Zephyr with the same FSM and manager interfaces.

---

## Skills demonstrated

Embedded C/C++ • AVR architecture • RTOS-style super-loop design • FSM
modelling • HAL boundaries • EEPROM persistence • Keypad / LCD / servo
interfacing • Embedded security primitives • Documentation • PlatformIO •
Wokwi simulation • Off-target testing

---

## Repository layout

```
include/   public headers — config, pin map, manager interfaces
src/       implementation
docs/      architecture, state machine, hardware notes
simulation/ Wokwi project files
assets/    diagrams, screenshots (placeholders)
test/      off-target unit tests (env:native)
platformio.ini
README.md
```
