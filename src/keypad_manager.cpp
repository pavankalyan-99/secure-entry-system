#include <Arduino.h>
#include <Keypad.h>

#include "keypad_manager.h"
#include "pins.h"
#include "config.h"
#include "logger.h"

namespace {

// 4x4 layout.  '*' = backspace, '#' = enter/confirm in our convention; both
// also participate in the admin unlock sequence.
const char kKeymap[4][4] = {
    {'1','2','3','A'},
    {'4','5','6','B'},
    {'7','8','9','C'},
    {'*','0','#','D'},
};

// The Keypad library is uncomfortable with const, so we copy the pin arrays
// into mutable byte arrays at construction time.
byte rowPins[4] = {pins::KEYPAD_ROWS[0], pins::KEYPAD_ROWS[1],
                   pins::KEYPAD_ROWS[2], pins::KEYPAD_ROWS[3]};
byte colPins[4] = {pins::KEYPAD_COLS[0], pins::KEYPAD_COLS[1],
                   pins::KEYPAD_COLS[2], pins::KEYPAD_COLS[3]};

// makeKeymap wants a non-const char*.  The library will not mutate it.
Keypad g_kp(makeKeymap((char*)kKeymap), rowPins, colPins, 4, 4);

}  // namespace

KeypadManager::KeypadManager() = default;

void KeypadManager::begin() {
    g_kp.setDebounceTime(cfg::KEYPAD_DEBOUNCE_MS);
    LOG_INFO("KEYPAD", "ready");
}

char KeypadManager::getKey() {
    char k = g_kp.getKey();
    if (k != NO_KEY && k != 0) {
        LOG_DEBUG("KEYPAD", "press");
        return k;
    }
    return 0;
}
