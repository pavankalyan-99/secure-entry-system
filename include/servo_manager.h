/**
 * @file    servo_manager.h
 * @brief   Non-blocking lock actuator control.
 *
 * The Servo library itself does the PWM; this wrapper hides the geometry and
 * adds a "movement settle" timer so callers know when it's safe to consider
 * the lock fully thrown.  No delay() ever — callers poll isMoving().
 */
#ifndef SERVO_MANAGER_H
#define SERVO_MANAGER_H

#include <stdint.h>

class ServoManager {
public:
    ServoManager();
    void begin();

    void lock();
    void unlock();
    void tick();   // call every loop() to clear the moving flag

    bool isLocked()  const { return locked_; }
    bool isMoving()  const { return moving_; }

private:
    void writeAngle(uint8_t deg);

    bool     locked_      = true;
    bool     moving_      = false;
    uint32_t moveStartMs_ = 0;
};

#endif  // SERVO_MANAGER_H
