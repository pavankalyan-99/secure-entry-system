#include <Arduino.h>
#include <EEPROM.h>
#include <string.h>

#include "eeprom_manager.h"
#include "logger.h"

namespace {

template <typename T>
void readBlob(uint16_t addr, T& out) {
    uint8_t* p = reinterpret_cast<uint8_t*>(&out);
    for (size_t i = 0; i < sizeof(T); ++i) p[i] = EEPROM.read(addr + i);
}

template <typename T>
void writeBlob(uint16_t addr, const T& in) {
    const uint8_t* p = reinterpret_cast<const uint8_t*>(&in);
    for (size_t i = 0; i < sizeof(T); ++i) EEPROM.update(addr + i, p[i]);
}

}  // namespace

void EepromManager::begin() {
    uint16_t magic = 0;
    readBlob(cfg::EEPROM_ADDR_MAGIC, magic);

    uint8_t version = 0;
    version = EEPROM.read(cfg::EEPROM_ADDR_VERSION);

    if (magic != cfg::EEPROM_MAGIC || version != cfg::EEPROM_LAYOUT_VERSION) {
        formatDefaults();
        formatted_ = true;
        LOG_WARN("EEPROM", "formatted to defaults");
    } else {
        readBlob(cfg::EEPROM_ADDR_LOG_HEAD, logHead_);
        if (logHead_ >= cfg::EVENT_LOG_CAPACITY) logHead_ = 0;
        LOG_INFO("EEPROM", "layout OK");
    }
    appendEvent(EventCode::BOOT);
}

void EepromManager::formatDefaults() {
    writeBlob(cfg::EEPROM_ADDR_MAGIC,   cfg::EEPROM_MAGIC);
    EEPROM.update(cfg::EEPROM_ADDR_VERSION, cfg::EEPROM_LAYOUT_VERSION);

    for (uint8_t i = 0; i < cfg::PASSWORD_LENGTH; ++i) {
        EEPROM.update(cfg::EEPROM_ADDR_PASSWORD + i,
                      static_cast<uint8_t>(cfg::DEFAULT_PASSWORD[i]));
    }

    uint16_t zero = 0;
    writeBlob(cfg::EEPROM_ADDR_FAIL_COUNT, zero);
    writeBlob(cfg::EEPROM_ADDR_LOG_HEAD,   zero);

    for (uint8_t i = 0; i < cfg::EVENT_LOG_CAPACITY; ++i) {
        EEPROM.update(cfg::EEPROM_ADDR_LOG_RING + i, 0);
    }
    logHead_ = 0;
    appendEvent(EventCode::EEPROM_FORMATTED);
}

void EepromManager::readPassword(char* out) {
    for (uint8_t i = 0; i < cfg::PASSWORD_LENGTH; ++i) {
        out[i] = static_cast<char>(EEPROM.read(cfg::EEPROM_ADDR_PASSWORD + i));
    }
    out[cfg::PASSWORD_LENGTH] = '\0';
}

void EepromManager::writePassword(const char* pin) {
    for (uint8_t i = 0; i < cfg::PASSWORD_LENGTH; ++i) {
        EEPROM.update(cfg::EEPROM_ADDR_PASSWORD + i,
                      static_cast<uint8_t>(pin[i]));
    }
}

void EepromManager::appendEvent(EventCode code) {
    EEPROM.update(cfg::EEPROM_ADDR_LOG_RING + logHead_,
                  static_cast<uint8_t>(code));
    logHead_ = (logHead_ + 1) % cfg::EVENT_LOG_CAPACITY;
    writeBlob(cfg::EEPROM_ADDR_LOG_HEAD, logHead_);
}
