/**
 * @file    alarm_manager.h
 * @brief   Buzzer + LED indicator orchestration.
 *
 * Models three discrete cues so the FSM never has to know the underlying
 * tone/pattern details:
 *   - chirp()      : single short beep (key feedback / state ack)
 *   - denied()     : double low beep, red LED solid for a beat
 *   - alarm()      : alternating tone + red LED strobe until clear() is called
 *   - granted()    : green LED solid + cheerful chirp
 *
 * tick() drives the alarm strobe non-blocking.
 */
#ifndef ALARM_MANAGER_H
#define ALARM_MANAGER_H

#include <stdint.h>

class AlarmManager {
public:
    AlarmManager();
    void begin();
    void tick();

    void chirp();
    void granted();
    void denied();
    void alarm();   // latches on until clear()
    void clear();

    bool isAlarming() const { return alarming_; }

private:
    enum class Cue : uint8_t { NONE, CHIRP, GRANTED, DENIED, ALARM } cue_ = Cue::NONE;
    bool     alarming_   = false;
    uint32_t cueStart_   = 0;
    uint32_t lastToggle_ = 0;
    bool     toneOn_     = false;
};

#endif  // ALARM_MANAGER_H
