#include <Arduino.h>
#include <Servo.h>

#include "servo_manager.h"
#include "pins.h"
#include "config.h"
#include "logger.h"

namespace {
Servo g_servo;
}

ServoManager::ServoManager() = default;

void ServoManager::begin() {
    g_servo.attach(pins::SERVO_SIGNAL);
    writeAngle(cfg::SERVO_ANGLE_LOCKED);
    locked_ = true;
    LOG_INFO("SERVO", "init locked");
}

void ServoManager::writeAngle(uint8_t deg) {
    g_servo.write(deg);
    moving_      = true;
    moveStartMs_ = millis();
}

void ServoManager::lock() {
    if (locked_) return;
    writeAngle(cfg::SERVO_ANGLE_LOCKED);
    locked_ = true;
    LOG_INFO("SERVO", "lock");
}

void ServoManager::unlock() {
    if (!locked_) return;
    writeAngle(cfg::SERVO_ANGLE_UNLOCKED);
    locked_ = false;
    LOG_INFO("SERVO", "unlock");
}

void ServoManager::tick() {
    if (!moving_) return;
    if (millis() - moveStartMs_ >= cfg::SERVO_TRAVEL_MS) {
        moving_ = false;
    }
}
