# Interview Questions & Answers

Talking points to walk an interviewer through this project.

---

### Q1. Why a single super-loop instead of FreeRTOS?

The workload is human-paced and trivially fits in cooperative scheduling.
Adding FreeRTOS costs ~6 KB of flash, an extra stack per task, and a heap
that can fragment over time. With no real-time deadline and no I/O that
benefits from preemption, an RTOS would add complexity without solving a
problem. The non-blocking architecture means we keep the *property* of an
RTOS — bounded per-tick work — without the runtime cost.

---

### Q2. Why a constant-time PIN compare on a hobby project?

Side-channel attacks on a 4-digit PIN are not theoretical: a textbook
`strcmp` returns on the first mismatched byte, leaking the matched-prefix
length through timing. The constant-time XOR-accumulate loop costs ~4
extra cycles and removes that leak. More importantly, it signals you
understand auth code is a special context — the kind of detail a senior
reviewer is looking for.

---

### Q3. How do you handle `millis()` rollover?

Two ways. For deadline comparisons (lockout expiry) I use the signed-diff
idiom: `static_cast<int32_t>(deadline - millis()) > 0`, which is correct
across the 49.7-day rollover because the 32-bit subtraction wraps the same
way the counter does. For state-age comparisons I use `millis() -
stateEnter_`, which is naturally wrap-safe as long as state duration is
less than 2³² ms.

---

### Q4. Why version the EEPROM layout?

EEPROM cells live across firmware versions. Without a magic number and a
version byte, a fresh device looks identical to a corrupted one, and an
old device with a new firmware silently misinterprets bytes. The header
lets us (a) detect a virgin chip and write defaults, (b) detect a
schema change and migrate or reformat. The cost is two bytes.

---

### Q5. Why diff-suppress LCD writes?

HD44780 character writes take ~37 µs each plus the enable pulse, and a
full clear is ~1.5 ms. Repainting the same screen every tick at 1 kHz
loop rate is wasteful and causes visible flicker. Comparing against a
cached frame in SRAM and skipping the I/O when unchanged costs 32 bytes
of SRAM (two 16-byte cache lines) and reclaims meaningful CPU and battery
life. It's the same trick a graphics framework uses — dirty rectangles.

---

### Q6. How would you scale this firmware to 100 doors?

Each door is independent, so the obvious split is: keep the FSM and
managers as a per-door instance, add a transport layer (RS-485 modbus or
CAN), centralise PIN management and audit log on a controller. The FSM
and AuthManager don't change — they're already injected with a
`EepromManager` reference, so swapping it for an `RemoteAuthManager` that
queries the controller is a one-file change. That portability is the
whole point of the HAL boundary.

---

### Q7. What's the worst bug you'd worry about?

A wedged servo with the lock in the unlocked position after `ACCESS_
GRANTED` if the controller resets during the hold timer. Mitigations: a
hardware watchdog that drives the servo back to locked on reset, and a
hall-effect or limit switch giving real position feedback rather than the
open-loop "we asked for 0°, must be there" assumption. The current
firmware logs a `SERVO: lock` event but has no way to confirm it.

---

### Q8. How is this firmware testable?

Two layers. The HAL boundary means I can build with `env:native` (host
toolchain, no Arduino), inject fake managers into the `Fsm` constructor,
and drive transitions deterministically. The `AuthManager` is pure logic
plus an `EepromManager` reference — I can stub the EEPROM with an
in-memory array and unit-test lockout policy. On-target, the FSM emits a
serial transition log that doubles as a trace for end-to-end scenarios.

---

### Q9. Why no dynamic allocation?

On a 2 KB SRAM target with no MMU and no malloc telemetry, heap
fragmentation is unrecoverable in the field. The factory-installed
firmware needs to behave identically on day 1 and day 1000. Statically
sized buffers bounded by `constexpr` values in `config.h` give a stack
ceiling I can verify with `avr-size` at build time.

---

### Q10. What would you change about this design in v2?

Three things: (1) replace the plaintext PIN in EEPROM with a salted hash
to defeat physical chip readout, (2) add a watchdog and a brown-out
detector, (3) replace the polled keypad scan with pin-change interrupts
so the loop can spend most of its time in `SLEEP_MODE_IDLE` and drop the
average current by an order of magnitude. The FSM and managers don't need
to change for any of those.
