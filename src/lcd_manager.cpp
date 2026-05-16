#include <Arduino.h>
#include <LiquidCrystal.h>
#include <string.h>

#include "lcd_manager.h"
#include "pins.h"
#include "config.h"

namespace {
LiquidCrystal g_lcd(pins::LCD_RS, pins::LCD_EN,
                    pins::LCD_D4, pins::LCD_D5,
                    pins::LCD_D6, pins::LCD_D7);

// Spinner animation glyphs.  Four states keep memory cost trivial.
const char kSpinner[4] = {'|', '/', '-', '\\'};
}  // namespace

LcdManager::LcdManager() = default;

void LcdManager::begin() {
    g_lcd.begin(cfg::LCD_COLS, cfg::LCD_ROWS);
    g_lcd.clear();
}

void LcdManager::writeLine(uint8_t row, const char* text) {
    // Pad to LCD_COLS so leftover chars from a longer previous line are
    // overwritten with spaces.  Cheaper than calling clear() each draw.
    char padded[cfg::LCD_COLS + 1];
    memset(padded, ' ', cfg::LCD_COLS);
    padded[cfg::LCD_COLS] = '\0';

    if (text) {
        size_t n = strnlen(text, cfg::LCD_COLS);
        memcpy(padded, text, n);
    }

    if (strncmp(padded, cache_[row], cfg::LCD_COLS) == 0) {
        return;   // already on-screen; skip the I/O
    }
    memcpy(cache_[row], padded, cfg::LCD_COLS + 1);

    g_lcd.setCursor(0, row);
    g_lcd.print(padded);
}

void LcdManager::show(const char* line1, const char* line2) {
    writeLine(0, line1);
    writeLine(1, line2);
}

void LcdManager::showMaskedInput(const char* heading, uint8_t count) {
    char masked[cfg::LCD_COLS + 1];
    memset(masked, ' ', cfg::LCD_COLS);
    masked[cfg::LCD_COLS] = '\0';
    for (uint8_t i = 0; i < count && i < cfg::LCD_COLS; ++i) masked[i] = '*';
    show(heading, masked);
}

void LcdManager::tickSpinner(const char* heading) {
    const uint32_t now = millis();
    if (now - lastSpinnerMs_ < 150) return;
    lastSpinnerMs_ = now;
    spinnerIdx_ = (spinnerIdx_ + 1) & 0x03;

    char line2[cfg::LCD_COLS + 1] = "Booting    ";
    line2[8] = kSpinner[spinnerIdx_];
    show(heading, line2);
}
