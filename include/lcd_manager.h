/**
 * @file    lcd_manager.h
 * @brief   Display abstraction.
 *
 * Centralising all LCD writes here lets us:
 *   - rate-limit redraws (flicker prevention),
 *   - swap the underlying driver (parallel ↔ I2C) without touching the FSM,
 *   - track the displayed string so we can avoid redundant clear() calls,
 *     which on a 16x2 HD44780 take ~1.5 ms each.
 */
#ifndef LCD_MANAGER_H
#define LCD_MANAGER_H

#include <stdint.h>

class LcdManager {
public:
    LcdManager();
    void begin();

    // Replace the entire screen.  Both lines may be nullptr → blank.
    // Skips the I/O entirely if neither line has changed since the last call.
    void show(const char* line1, const char* line2 = nullptr);

    // Show the input line as masking stars; keeps the heading line stable.
    // count is the number of characters captured so far.
    void showMaskedInput(const char* heading, uint8_t count);

    // Tiny progress / spinner glyph for boot animation.  Non-blocking.
    void tickSpinner(const char* heading);

private:
    void writeLine(uint8_t row, const char* text);

    char  cache_[2][17] = {{0}, {0}};   // last-rendered text (+NUL)
    uint8_t spinnerIdx_ = 0;
    uint32_t lastSpinnerMs_ = 0;
};

#endif  // LCD_MANAGER_H
