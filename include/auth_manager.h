/**
 * @file    auth_manager.h
 * @brief   Credential storage, verification, and lockout policy.
 *
 * Owns *all* knowledge of the stored PIN.  Other subsystems never see the
 * cleartext: they hand in a candidate buffer and receive a boolean.  Keeping
 * the secret behind a single facade makes it trivial to swap the comparison
 * for a constant-time hash + salt later without touching the FSM.
 *
 * Lockout state lives here too because failure counts and the lockout deadline
 * are properties of the credential, not the UI.
 */
#ifndef AUTH_MANAGER_H
#define AUTH_MANAGER_H

#include <stdint.h>
#include "config.h"

class EepromManager;

enum class AuthResult : uint8_t {
    OK,
    WRONG,
    LOCKED,
};

class AuthManager {
public:
    explicit AuthManager(EepromManager& eeprom);

    void begin();   // loads PIN from EEPROM, falling back to default

    // Buffered input API.  The FSM pushes one character per keypress;
    // AuthManager tracks length so the LCD layer never has to.
    void   pushDigit(char c);
    void   resetBuffer();
    uint8_t bufferLength() const { return bufLen_; }
    bool    bufferFull()  const { return bufLen_ >= cfg::PASSWORD_LENGTH; }

    // Compare the buffer against the stored secret.  Increments failure
    // counter on miss and returns LOCKED once MAX_FAILED_ATTEMPTS is hit.
    AuthResult verifyBuffer();

    // Replace the stored secret.  Caller is responsible for confirming the
    // user typed the same digits twice; this method does not double-check.
    bool changePassword(const char* newPin);

    // Lockout introspection.
    bool isLockedOut() const;
    uint32_t lockoutRemainingMs() const;
    void   resetFailures();

private:
    // Constant-time compare to deny PIN-length timing leaks.  Even on a 4-byte
    // PIN this is essentially free, and shipping a textbook strcmp() in an
    // auth path would be the kind of detail an interviewer flags.
    static bool constantTimeEquals(const char* a, const char* b, uint8_t len);

    EepromManager& eeprom_;
    char    storedPin_[cfg::PASSWORD_LENGTH + 1] = {0};
    char    buffer_[cfg::PASSWORD_LENGTH + 1]    = {0};
    uint8_t bufLen_         = 0;
    uint8_t failureCount_   = 0;
    uint32_t lockoutUntilMs_ = 0;
};

#endif  // AUTH_MANAGER_H
