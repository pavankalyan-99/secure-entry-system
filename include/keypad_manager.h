/**
 * @file    keypad_manager.h
 * @brief   HAL wrapper around the 4x4 matrix keypad.
 *
 * The third-party Keypad library is fine for hobby code but exposes a blocking
 * API and a single global keymap.  We wrap it so the rest of the firmware
 * sees a tiny, testable surface: poll(), getKey(), available().
 *
 * Debouncing is delegated to the library (which uses millis() internally),
 * keeping this manager strictly non-blocking.
 */
#ifndef KEYPAD_MANAGER_H
#define KEYPAD_MANAGER_H

#include <stdint.h>

class KeypadManager {
public:
    KeypadManager();
    void begin();

    // Returns 0 ('\0') when no key is pending, else the ASCII character.
    // Single-shot: each press is reported exactly once.
    char getKey();

    // True if a key was captured but not yet consumed.  Mostly used in tests.
    bool available() const { return pending_ != 0; }

private:
    char pending_ = 0;
};

#endif  // KEYPAD_MANAGER_H
