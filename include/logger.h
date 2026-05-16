/**
 * @file    logger.h
 * @brief   Thin Serial logging facade with compile-time level filtering.
 *
 * Why a custom facade and not Serial.print directly?
 *   1. Compile-time gating: setting LOG_LEVEL=0 strips every call site, so
 *      release builds don't pay flash for diagnostic strings.
 *   2. Consistency: all messages include a millisecond timestamp and tag.
 *   3. Flash-string friendly: callers pass F("...") literals which stay in
 *      progmem instead of being copied into our 2 KB of SRAM.
 *
 * The macros expand to nothing below their level, so the compiler eliminates
 * the entire log statement, arguments included.
 */
#ifndef LOGGER_H
#define LOGGER_H

#include <Arduino.h>
#include "config.h"

namespace logger {

void init(uint32_t baud);

// Internal -- prefer the macros below in application code.
void emit(const __FlashStringHelper* level,
          const __FlashStringHelper* tag,
          const __FlashStringHelper* msg);
void emit(const __FlashStringHelper* level,
          const __FlashStringHelper* tag,
          const char* msg);
void emitKV(const __FlashStringHelper* level,
            const __FlashStringHelper* tag,
            const __FlashStringHelper* key,
            long value);

}  // namespace logger

// Use F() macros so format strings live in flash.
#if LOG_LEVEL >= 1
#  define LOG_ERR(tag, msg)  ::logger::emit(F("ERR "), F(tag), F(msg))
#  define LOG_ERR_KV(t,k,v)  ::logger::emitKV(F("ERR "), F(t), F(k), (long)(v))
#else
#  define LOG_ERR(tag, msg)  do {} while (0)
#  define LOG_ERR_KV(t,k,v)  do {} while (0)
#endif

#if LOG_LEVEL >= 2
#  define LOG_WARN(tag, msg) ::logger::emit(F("WARN"), F(tag), F(msg))
#else
#  define LOG_WARN(tag, msg) do {} while (0)
#endif

#if LOG_LEVEL >= 3
#  define LOG_INFO(tag, msg) ::logger::emit(F("INFO"), F(tag), F(msg))
#  define LOG_INFO_KV(t,k,v) ::logger::emitKV(F("INFO"), F(t), F(k), (long)(v))
#else
#  define LOG_INFO(tag, msg) do {} while (0)
#  define LOG_INFO_KV(t,k,v) do {} while (0)
#endif

#if LOG_LEVEL >= 4
#  define LOG_DEBUG(tag, msg) ::logger::emit(F("DBG "), F(tag), F(msg))
#else
#  define LOG_DEBUG(tag, msg) do {} while (0)
#endif

#endif  // LOGGER_H
