/**
 * @file    main.cpp
 * @brief   Firmware entry point.  Stays deliberately thin: composes the
 *          subsystem managers, hands them to the FSM, then ticks.
 *
 * The "composition root" pattern — build all dependencies at startup, inject
 * by reference — is what lets us unit-test the FSM and AuthManager off-target
 * without bringing real hardware drivers along.
 */
#include <Arduino.h>

#include "config.h"
#include "logger.h"
#include "state_machine.h"
#include "keypad_manager.h"
#include "lcd_manager.h"
#include "auth_manager.h"
#include "servo_manager.h"
#include "alarm_manager.h"
#include "eeprom_manager.h"

namespace {

// Globals are unavoidable on Arduino (setup/loop have no closure), but we
// keep them in an anonymous namespace so they don't leak symbols.  Order of
// declaration also defines order of construction — EEPROM first because
// AuthManager pulls from it during begin().
EepromManager  g_eeprom;
KeypadManager  g_keypad;
LcdManager     g_lcd;
AuthManager    g_auth(g_eeprom);
ServoManager   g_servo;
AlarmManager   g_alarm;
Fsm            g_fsm(g_keypad, g_lcd, g_auth, g_servo, g_alarm);

}  // namespace

void setup() {
    logger::init(SERIAL_BAUD);
    LOG_INFO("BOOT", "firmware starting");

    g_eeprom.begin();
    g_keypad.begin();
    g_lcd.begin();
    g_auth.begin();
    g_servo.begin();
    g_alarm.begin();

    g_fsm.begin();
}

void loop() {
    // Single super-loop.  Every subsystem must be non-blocking; the loop
    // period on UNO sits around 1-2 ms, plenty for a human keypress poll.
    g_fsm.tick();
    g_servo.tick();
    g_alarm.tick();
}
