# Firmware Architecture

## Layering

```
+-------------------------------------------------+
|              Application FSM (state_machine)    |
+-------------------------------------------------+
|  KeypadMgr  LcdMgr  AuthMgr  ServoMgr  AlarmMgr |   "HAL"
+-------------------------------------------------+
|  Keypad lib | LiquidCrystal | Servo | EEPROM    |   third-party
+-------------------------------------------------+
|             Arduino core / AVR-libc             |
+-------------------------------------------------+
```

The FSM never touches a third-party library directly. This boundary is what
makes the design portable: a port to Zephyr or to a STM32 HAL touches only
the `*_manager.cpp` files, not the state machine or auth logic.

## Composition root

`main.cpp` instantiates every manager once, in a controlled order:

1. `EepromManager` — needs to come first, because `AuthManager::begin()`
   pulls the stored PIN from it.
2. `KeypadManager`, `LcdManager` — pure hardware, no cross-deps.
3. `AuthManager(eeprom)` — depends on EEPROM.
4. `ServoManager`, `AlarmManager` — pure hardware.
5. `Fsm(keypad, lcd, auth, servo, alarm)` — receives all references.

This is the same pattern used in larger embedded codebases (Zephyr,
NuttX): no global singletons, dependencies expressed by constructor.

## Memory considerations

| Region   | Used (approx) | Notes                                       |
|----------|---------------|---------------------------------------------|
| Flash    | ~12 KB        | Plenty of headroom in 32 KB.                |
| SRAM     | ~600 B        | Strings via `F()`, fixed-size buffers only. |
| EEPROM   | ~36 B         | Header + PIN + counters + 16-slot ring.     |

No dynamic allocation. Every buffer is statically sized and bounded by a
`constexpr` in `config.h`. This is a deliberate choice — heap fragmentation
on an AVR is unrecoverable.

## Event flow (happy path)

```
Keypad ISR-driven scan
   │
   ▼
KeypadManager.getKey() ── '#' ──▶ Fsm: IDLE → ENTER_PASSWORD
                                          │
                       digits             │
   Keypad → AuthMgr.pushDigit() ──────────┘
                                          │
                              buffer full / '#'
                                          ▼
                         Fsm: ENTER_PASSWORD → VERIFY_PASSWORD
                                          │
                  AuthMgr.verifyBuffer() = OK
                                          ▼
                         Fsm: → ACCESS_GRANTED
                                          │
                ServoMgr.unlock(); AlarmMgr.granted()
                                          │
                          5 s hold timer
                                          ▼
                         Fsm: → IDLE; ServoMgr.lock()
```

## Embedded design decisions

- **Explicit FSM, not table-driven.** With ~10 states the switch form is
  more debuggable and there is no win from data-driving transitions.
- **Single super-loop, no RTOS.** The workload is human-paced and trivially
  fits in a cooperative loop with bounded per-tick work. Adding FreeRTOS
  would cost ~6 KB flash and a heap, with no latency benefit.
- **`millis()` everywhere; signed wrap-safe deltas.** `static_cast<int32_t>(deadline - millis()) > 0` is the canonical idiom.
- **Compile-time log gating.** `LOG_LEVEL=0` strips every log call site
  including its arguments, so production builds shed the verbose strings
  and their flash cost.
- **Constant-time compare.** Even on a hobby project the auth path is the
  one place where doing the textbook-correct thing is essentially free.
- **Versioned EEPROM header.** Future firmware can detect old layouts and
  migrate, rather than corrupting persistent state silently.
