/**
 * @file    state_machine.h
 * @brief   Top-level Finite State Machine for the access control system.
 *
 * Design notes
 * ------------
 * The FSM is intentionally explicit (enum + switch) instead of table-driven.
 * For 10 states with ~20 transitions the table approach buys little, and the
 * switch form is far easier to step through in gdb/avr-gdb.  Each state has
 * three entry points:
 *   - onEnter()  : one-shot side effects (LCD repaint, servo move, log line)
 *   - onTick()   : non-blocking poll, called every loop()
 *   - onExit()   : cleanup (clears buffer, etc.)
 *
 * Transitions are funnelled through Fsm::transitionTo() so every state change
 * is logged and the entry hook always runs.  This is the property that makes
 * the FSM debuggable: a single grep of the serial trace tells you the full
 * lifecycle.
 */
#ifndef STATE_MACHINE_H
#define STATE_MACHINE_H

#include <stdint.h>

class KeypadManager;
class LcdManager;
class AuthManager;
class ServoManager;
class AlarmManager;

// Order matters only insofar as SYSTEM_BOOT must be the zero-init default,
// so a zeroed Fsm struct boots cleanly.
enum class SystemState : uint8_t {
    SYSTEM_BOOT = 0,
    IDLE,
    ENTER_PASSWORD,
    VERIFY_PASSWORD,
    ACCESS_GRANTED,
    ACCESS_DENIED,
    LOCKED_OUT,
    ADMIN_MODE,
    CHANGE_PASSWORD,
    ALARM_TRIGGERED,
};

const char* stateName(SystemState s);

class Fsm {
public:
    Fsm(KeypadManager& kp,
        LcdManager&    lcd,
        AuthManager&   auth,
        ServoManager&  servo,
        AlarmManager&  alarm);

    void begin();
    void tick();   // called every loop()

    SystemState currentState() const { return state_; }

private:
    void transitionTo(SystemState next);
    void onEnter(SystemState s);
    void onExit(SystemState s);

    // Per-state handlers.  Kept private and small; anything substantial lives
    // in the subsystem managers so this file stays readable.
    void tickBoot();
    void tickIdle();
    void tickEnterPassword();
    void tickVerifyPassword();
    void tickAccessGranted();
    void tickAccessDenied();
    void tickLockedOut();
    void tickAdminMode();
    void tickChangePassword();
    void tickAlarmTriggered();

    KeypadManager& kp_;
    LcdManager&    lcd_;
    AuthManager&   auth_;
    ServoManager&  servo_;
    AlarmManager&  alarm_;

    SystemState state_      = SystemState::SYSTEM_BOOT;
    uint32_t    stateEnter_ = 0;   // millis() snapshot on entry
    uint8_t     lockoutCount_ = 0; // consecutive lockouts → alarm escalation

    // CHANGE_PASSWORD sub-flow needs to remember whether we are capturing the
    // old PIN, the new PIN, or the confirmation.  Keeping it here rather than
    // a nested FSM avoids a second dispatcher for a 3-step linear flow.
    enum class ChangeStep : uint8_t { OLD, NEW, CONFIRM } changeStep_ = ChangeStep::OLD;
    char newPasswordBuffer_[8] = {0};
};

#endif  // STATE_MACHINE_H
