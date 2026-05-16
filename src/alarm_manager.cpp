#include <Arduino.h>

#include "alarm_manager.h"
#include "pins.h"
#include "logger.h"

AlarmManager::AlarmManager() = default;

void AlarmManager::begin() {
    pinMode(pins::BUZZER,    OUTPUT);
    pinMode(pins::LED_GREEN, OUTPUT);
    pinMode(pins::LED_RED,   OUTPUT);
    digitalWrite(pins::BUZZER,    LOW);
    digitalWrite(pins::LED_GREEN, LOW);
    digitalWrite(pins::LED_RED,   LOW);
}

void AlarmManager::chirp() {
    cue_      = Cue::CHIRP;
    cueStart_ = millis();
    tone(pins::BUZZER, 2200, 40);
}

void AlarmManager::granted() {
    cue_      = Cue::GRANTED;
    cueStart_ = millis();
    digitalWrite(pins::LED_GREEN, HIGH);
    digitalWrite(pins::LED_RED,   LOW);
    tone(pins::BUZZER, 1800, 120);
    LOG_INFO("ALARM", "granted cue");
}

void AlarmManager::denied() {
    cue_      = Cue::DENIED;
    cueStart_ = millis();
    digitalWrite(pins::LED_GREEN, LOW);
    digitalWrite(pins::LED_RED,   HIGH);
    tone(pins::BUZZER, 400, 200);
    LOG_INFO("ALARM", "denied cue");
}

void AlarmManager::alarm() {
    cue_        = Cue::ALARM;
    cueStart_   = millis();
    lastToggle_ = millis();
    alarming_   = true;
    toneOn_     = false;
    LOG_WARN("ALARM", "ALARM latched");
}

void AlarmManager::clear() {
    cue_      = Cue::NONE;
    alarming_ = false;
    noTone(pins::BUZZER);
    digitalWrite(pins::LED_GREEN, LOW);
    digitalWrite(pins::LED_RED,   LOW);
}

void AlarmManager::tick() {
    const uint32_t now = millis();

    // Auto-clear short cues so the FSM doesn't have to track them.
    if (cue_ == Cue::GRANTED && now - cueStart_ > 800) {
        digitalWrite(pins::LED_GREEN, LOW);
        cue_ = Cue::NONE;
    }
    if (cue_ == Cue::DENIED && now - cueStart_ > 600) {
        digitalWrite(pins::LED_RED, LOW);
        cue_ = Cue::NONE;
    }

    if (alarming_ && now - lastToggle_ >= 250) {
        lastToggle_ = now;
        toneOn_     = !toneOn_;
        digitalWrite(pins::LED_RED, toneOn_ ? HIGH : LOW);
        if (toneOn_) tone(pins::BUZZER, 1500); else tone(pins::BUZZER, 900);
    }
}
