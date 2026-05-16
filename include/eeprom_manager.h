/**
 * @file    eeprom_manager.h
 * @brief   Persistent storage for credentials and a small event log.
 *
 * Why a wrapper rather than EEPROM.put/get at call sites?
 *   - Versioned header (magic + layout version) so we can detect a virgin
 *     chip and reformat to defaults.
 *   - Wear-aware: EEPROM.update() only writes changed bytes.  We expose
 *     writeBytes() which preserves that property for the password slot.
 *   - The event log is a fixed-capacity ring buffer; the head pointer is
 *     persisted so power loss does not lose recent events.
 *
 * The ATmega328P EEPROM is rated for ~100k writes per cell, plenty for our
 * workload (PIN change is rare, log writes are at most a few per access).
 */
#ifndef EEPROM_MANAGER_H
#define EEPROM_MANAGER_H

#include <stdint.h>
#include "config.h"

enum class EventCode : uint8_t {
    BOOT             = 0x01,
    ACCESS_GRANTED   = 0x02,
    ACCESS_DENIED    = 0x03,
    PIN_CHANGED      = 0x04,
    LOCKOUT_STARTED  = 0x05,
    ALARM_TRIGGERED  = 0x06,
    EEPROM_FORMATTED = 0x07,
};

class EepromManager {
public:
    void begin();

    // Returns true if EEPROM held a valid layout, false if defaults were
    // freshly written.  The FSM uses this to surface a "factory PIN" warning.
    bool wasFormatted() const { return formatted_; }

    void readPassword(char* out);     // out must be PASSWORD_LENGTH + 1
    void writePassword(const char* pin);

    void appendEvent(EventCode code);

private:
    void formatDefaults();

    bool   formatted_ = false;
    uint16_t logHead_ = 0;
};

#endif  // EEPROM_MANAGER_H
