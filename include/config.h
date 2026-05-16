/**
 * @file    config.h
 * @brief   Compile-time configuration for the access control firmware.
 *
 * All tunable parameters live here so reviewers and maintainers have a
 * single place to look.  Anything that is genuinely a per-build constant
 * (timeouts, retry counts, EEPROM layout version) belongs in this file;
 * pin mappings live in pins.h to keep wiring separate from policy.
 */
#ifndef CONFIG_H
#define CONFIG_H

#include <stdint.h>

namespace cfg {

// ---- Authentication policy --------------------------------------------------
// PASSWORD_LENGTH is a fixed-width PIN.  Variable-length PINs are possible but
// complicate masking, EEPROM layout, and timing-side-channel mitigation, so we
// keep this constant for portfolio clarity.
constexpr uint8_t  PASSWORD_LENGTH        = 4;

// Maximum consecutive failed attempts before we trigger the lockout state.
// Three is the classic ATM-style default; tune per threat model.
constexpr uint8_t  MAX_FAILED_ATTEMPTS    = 3;

// Lockout duration (ms).  We use uint32_t throughout for millis() math to
// avoid the 16-bit rollover pitfalls common on AVR.
constexpr uint32_t LOCKOUT_DURATION_MS    = 30000UL;   // 30 s

// Once granted, the lock auto-relocks after this window.
constexpr uint32_t ACCESS_GRANTED_HOLD_MS = 5000UL;    // 5 s

// Idle screen returns after this much inactivity in input states.
constexpr uint32_t INPUT_TIMEOUT_MS       = 15000UL;   // 15 s

// Alarm latches on after lockout if the attacker keeps hammering keys.
constexpr uint8_t  ALARM_TRIGGER_COUNT    = 2;         // lockouts before alarm

// ---- Defaults --------------------------------------------------------------
// First-boot factory PIN.  Written to EEPROM if the magic header is missing.
// Operator MUST change this through ADMIN_MODE on first deployment.
constexpr char     DEFAULT_PASSWORD[PASSWORD_LENGTH + 1] = "1234";
constexpr char     ADMIN_UNLOCK_SEQUENCE[]               = "*#";

// ---- Servo geometry --------------------------------------------------------
constexpr uint8_t  SERVO_ANGLE_LOCKED     = 0;
constexpr uint8_t  SERVO_ANGLE_UNLOCKED   = 90;
constexpr uint16_t SERVO_TRAVEL_MS        = 400;       // mech. settle time

// ---- LCD geometry ----------------------------------------------------------
constexpr uint8_t  LCD_COLS               = 16;
constexpr uint8_t  LCD_ROWS               = 2;

// ---- Keypad debounce -------------------------------------------------------
// 25 ms is a comfortable margin above typical membrane bounce (5–10 ms) and
// short enough to feel responsive.
constexpr uint16_t KEYPAD_DEBOUNCE_MS     = 25;

// ---- EEPROM layout ---------------------------------------------------------
// Magic number lets us detect uninitialised / corrupted EEPROM and fall back
// to defaults.  Bump LAYOUT_VERSION when the on-disk format changes so old
// devices can migrate or wipe safely.
constexpr uint16_t EEPROM_MAGIC           = 0xA5C3;
constexpr uint8_t  EEPROM_LAYOUT_VERSION  = 1;

constexpr uint16_t EEPROM_ADDR_MAGIC      = 0;
constexpr uint16_t EEPROM_ADDR_VERSION    = 2;
constexpr uint16_t EEPROM_ADDR_PASSWORD   = 3;
constexpr uint16_t EEPROM_ADDR_FAIL_COUNT = 16;
constexpr uint16_t EEPROM_ADDR_LOG_HEAD   = 18;
constexpr uint16_t EEPROM_ADDR_LOG_RING   = 20;
constexpr uint8_t  EVENT_LOG_CAPACITY     = 16;        // ring-buffer slots

// ---- Logging ---------------------------------------------------------------
// Compile-time log level lets release builds drop verbose strings, reclaiming
// flash and SRAM.  All log macros use F() so literals stay in flash.
#ifndef LOG_LEVEL
#define LOG_LEVEL 3   // 0=off 1=err 2=warn 3=info 4=debug
#endif

}  // namespace cfg

#endif  // CONFIG_H
