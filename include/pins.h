/**
 * @file    pins.h
 * @brief   Single source of truth for hardware pin assignments.
 *
 * Keep wiring decisions out of business logic.  Anything that has to change
 * when you swap boards or shields should be expressed here.
 */
#ifndef PINS_H
#define PINS_H

#include <stdint.h>

namespace pins {

// ---- Keypad (4x4 matrix) ---------------------------------------------------
// Rows are driven outputs, columns are inputs with pull-ups.  Numbering is
// physical-to-Arduino-pin mapping.
constexpr uint8_t KEYPAD_ROWS[4] = {9, 8, 7, 6};
constexpr uint8_t KEYPAD_COLS[4] = {5, 4, 3, 2};

// ---- LCD (parallel 4-bit mode) ---------------------------------------------
// RS, E, D4, D5, D6, D7 — matches stock LiquidCrystal wiring.
constexpr uint8_t LCD_RS = A0;
constexpr uint8_t LCD_EN = A1;
constexpr uint8_t LCD_D4 = A2;
constexpr uint8_t LCD_D5 = A3;
constexpr uint8_t LCD_D6 = 12;
constexpr uint8_t LCD_D7 = 13;

// ---- Actuators / indicators ------------------------------------------------
constexpr uint8_t SERVO_SIGNAL = 10;   // PWM-capable
constexpr uint8_t BUZZER       = 11;   // PWM-capable
constexpr uint8_t LED_GREEN    = A4;   // ACCESS_GRANTED indicator
constexpr uint8_t LED_RED      = A5;   // ACCESS_DENIED / ALARM indicator

}  // namespace pins

#endif  // PINS_H
