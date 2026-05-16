#include "logger.h"

namespace logger {

void init(uint32_t baud) {
    Serial.begin(baud);
    // Most AVR boards reset on Serial open; native USB boards may not have
    // the host enumerated yet.  We don't block on Serial — log lines emitted
    // before the host is ready are simply discarded.
}

static void prefix(const __FlashStringHelper* level,
                   const __FlashStringHelper* tag) {
    Serial.print('[');
    Serial.print(millis());
    Serial.print(F("] "));
    Serial.print(level);
    Serial.print(' ');
    Serial.print(tag);
    Serial.print(F(": "));
}

void emit(const __FlashStringHelper* level,
          const __FlashStringHelper* tag,
          const __FlashStringHelper* msg) {
    prefix(level, tag);
    Serial.println(msg);
}

void emit(const __FlashStringHelper* level,
          const __FlashStringHelper* tag,
          const char* msg) {
    prefix(level, tag);
    Serial.println(msg);
}

void emitKV(const __FlashStringHelper* level,
            const __FlashStringHelper* tag,
            const __FlashStringHelper* key,
            long value) {
    prefix(level, tag);
    Serial.print(key);
    Serial.print('=');
    Serial.println(value);
}

}  // namespace logger
