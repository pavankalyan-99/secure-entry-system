# Test Scenarios

Manual scenarios for verifying the firmware in Wokwi or on hardware.

## Happy path

| Step | Input            | Expected                                     |
|------|------------------|----------------------------------------------|
| 1    | (power on)       | Boot splash 1.2 s → `System Ready`           |
| 2    | `#`              | `Enter PIN:` line 1, masked input line 2     |
| 3    | `1` `2` `3` `4`  | Stars accumulate; on 4th, auto-submit        |
| 4    | (none)           | `Access Granted`, servo to 90°, green LED    |
| 5    | wait 5 s         | Auto-relock, `System Ready`, servo 0°        |

## Wrong PIN, recovery

| Step | Input | Expected                                            |
|------|-------|-----------------------------------------------------|
| 1    | `#`   | enter password                                      |
| 2    | `9999`| `Access Denied`, red LED, after 1.5 s back to input |
| 3    | `1234`| `Access Granted`                                    |

## Lockout

1. `#`, `9999`, `#` ×3 → after 3rd failure: `LOCKED OUT`, countdown.
2. Any keypress during lockout is ignored.
3. After 30 s: returns to `IDLE`.

## Alarm escalation

1. Trigger 2 consecutive lockouts.
2. On second lockout expiry: `** ALARM **`, buzzer strobe, red LED strobe.
3. Hold `D` after 3 s: alarm clears, state returns to `IDLE`.

## Admin mode + PIN change

1. Unlock with `1234`.
2. While `ACCESS_GRANTED`, press `A` → `ADMIN_MODE`.
3. Press `A` → `CHANGE_PASSWORD`. Enter old PIN, then new, then confirm.
4. Lock, reboot, verify new PIN works and old PIN fails.

## EEPROM persistence

1. Change PIN to `5678`.
2. Power-cycle (Wokwi: stop & start simulation).
3. Boot log shows `EEPROM: layout OK` (not `formatted to defaults`).
4. New PIN still unlocks.

## Edge cases

- **Idle timeout in `ENTER_PASSWORD`:** 15 s of no input → returns to
  `IDLE`, buffer cleared.
- **Backspace (`*`)**: clears entire buffer (documented UX choice).
- **`millis()` wrap:** synthetic test in `test/test_lockout_wrap.cpp`
  forces a near-wrap deadline; lockout still expires correctly.
- **EEPROM corruption:** if `EEPROM_MAGIC` is missing, firmware
  re-formats to defaults and warns via `EEPROM: formatted to defaults`.

## Off-target unit tests (`env:native`)

- `test_auth_constant_time` — `AuthManager::constantTimeEquals` returns
  the right boolean and identical iteration count for any mismatch index.
- `test_auth_lockout` — N wrong PINs flip `isLockedOut()` exactly at N==
  `MAX_FAILED_ATTEMPTS`.
- `test_fsm_basic` — fake managers, drive happy-path inputs, assert
  state transitions match expectations.
