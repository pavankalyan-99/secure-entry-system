# Hardware Design

## Pin map (authoritative: `include/pins.h`)

| Function       | Arduino pin | Notes                          |
|----------------|-------------|--------------------------------|
| Keypad row 0–3 | D9, D8, D7, D6 | driven low, scan rows         |
| Keypad col 0–3 | D5, D4, D3, D2 | `INPUT_PULLUP`                |
| LCD RS         | A0          |                                |
| LCD EN         | A1          |                                |
| LCD D4–D7      | A2, A3, D12, D13 | 4-bit parallel mode        |
| Servo signal   | D10         | PWM-capable                    |
| Buzzer         | D11         | driven via `tone()`            |
| LED green      | A4          | 220 Ω series resistor          |
| LED red        | A5          | 220 Ω series resistor          |

## Wiring notes

- The keypad is the most pin-hungry peripheral; it intentionally consumes
  the lower digital pins because the Servo and Buzzer need PWM (D10/D11).
- LCD pins overflow into the analog header (A0–A3 used as digital). This
  is the standard trick for HD44780 + keypad coexistence on UNO.
- LEDs and resistors on A4/A5 leave I²C unused; a future revision can
  swap the parallel LCD for an I²C backpack and reclaim 6 pins.

## Power

- The SG-90 servo can draw ~600 mA peak during travel. Powering it from
  the UNO 5 V rail is fine for the simulator and bench testing, but a
  product build should drive it from a separate regulator and tie grounds.

## Bring-up checklist

1. Flash firmware; serial monitor at 115200.
2. Verify boot log:
   ```
   [12] INFO BOOT: firmware starting
   [22] INFO EEPROM: layout OK
   [25] INFO AUTH: credentials loaded
   ...
   ```
3. Press every keypad key; each press should emit `DBG KEYPAD: press`
   when `LOG_LEVEL=4`.
4. Press `#`, type `1234` (factory default), `#` → servo should travel
   from 0° to 90° and back after the hold timer.
