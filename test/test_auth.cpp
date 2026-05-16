/**
 * Native (host) unit tests for AuthManager.
 *
 * These tests are intentionally framework-free so they can run with a bare
 * host toolchain.  Build with: `pio test -e native`.
 *
 * The Arduino dependency is faked via a stub `millis()`; the EEPROM is
 * replaced with an in-memory map.
 */
#ifdef NATIVE_BUILD

#include <cassert>
#include <cstdint>
#include <cstring>
#include <cstdio>

// ---- Arduino stubs ----------------------------------------------------------
static uint32_t g_now = 0;
extern "C" uint32_t millis() { return g_now; }

// Stub the EepromManager interface used by AuthManager.
struct EepromManager {
    char pin[8] = "1234";
    void readPassword(char* out)            { strcpy(out, pin); }
    void writePassword(const char* p)       { strncpy(pin, p, 8); }
    void appendEvent(int)                   {}
};

// Pull in AuthManager source directly so we don't need linker tricks.
#include "../include/config.h"
#include "../include/auth_manager.h"
#include "../src/auth_manager.cpp"

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { \
    std::fprintf(stderr, "FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); \
    ++failures; } } while (0)

int main() {
    EepromManager eeprom;
    AuthManager auth(eeprom);
    auth.begin();

    // Correct PIN
    for (char c : {'1','2','3','4'}) auth.pushDigit(c);
    CHECK(auth.verifyBuffer() == AuthResult::OK);

    // Wrong PIN trips denial but not lockout
    for (char c : {'9','9','9','9'}) auth.pushDigit(c);
    CHECK(auth.verifyBuffer() == AuthResult::WRONG);

    // 3 strikes engage lockout
    for (char c : {'9','9','9','9'}) auth.pushDigit(c);
    auth.verifyBuffer();
    for (char c : {'9','9','9','9'}) auth.pushDigit(c);
    CHECK(auth.verifyBuffer() == AuthResult::LOCKED);
    CHECK(auth.isLockedOut());

    // Time travel past lockout
    g_now += cfg::LOCKOUT_DURATION_MS + 1;
    CHECK(!auth.isLockedOut());

    // PIN rotation
    CHECK(auth.changePassword("5678"));
    for (char c : {'5','6','7','8'}) auth.pushDigit(c);
    auth.resetFailures();
    CHECK(auth.verifyBuffer() == AuthResult::OK);

    if (failures == 0) std::printf("all tests passed\n");
    return failures ? 1 : 0;
}

#endif  // NATIVE_BUILD
