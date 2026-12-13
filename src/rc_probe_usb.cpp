#include <Arduino.h>
#include <DigiKeyboard.h>
#include "rc_probe.h"

namespace {
constexpr uint8_t DRIVE_PIN = 0;
constexpr uint8_t SENSE_PIN = 2;
constexpr uint16_t START_DELAY_MS = 15000;

struct ProbeIO {
    bool read() const { return digitalRead(SENSE_PIN) == HIGH; }
    void drive(bool high) const { digitalWrite(DRIVE_PIN, high ? HIGH : LOW); }
    uint32_t now() const { return static_cast<uint32_t>(micros()); }
    void service() const { DigiKeyboard.update(); }
};

ProbeIO probe;
uint8_t samplesTaken = 0;

// Emit numeric data only: no shortcuts, commands, modifiers, or window switching.
// Use HID key codes for digits, space, and Enter, independent of Cyrillic letters.
void emitUnsigned(uint32_t value) {
    uint8_t digits[10];
    uint8_t length = 0;
    do {
        digits[length++] = static_cast<uint8_t>(value % 10);
        value /= 10;
    } while (value != 0);

    while (length != 0) {
        const uint8_t digit = digits[--length];
        DigiKeyboard.sendKeyStroke(digit == 0 ? 39 : 29 + digit);
    }
}

void emitField(uint32_t value) {
    DigiKeyboard.sendKeyStroke(44); // Space
    emitUnsigned(value);
}
} // namespace

void setup() {
    pinMode(SENSE_PIN, INPUT);
    digitalWrite(SENSE_PIN, LOW); // disable pull-up; never drive P2
    digitalWrite(DRIVE_PIN, LOW);
    pinMode(DRIVE_PIN, OUTPUT);
    // Let Windows enumerate the HID keyboard and the owner focus Notepad.
    DigiKeyboard.delay(START_DELAY_MS);
}

void loop() {
    if (samplesTaken >= rc_probe::SAMPLE_COUNT) {
        DigiKeyboard.update();
        return;
    }

    probe.drive(false);
    DigiKeyboard.delay(rc_probe::SETTLE_MS);
    const auto charge = rc_probe::measureEdge(probe, true);
    DigiKeyboard.delay(rc_probe::SETTLE_MS);
    const auto discharge = rc_probe::measureEdge(probe, false);

    // Sender is low during output. Never send text on P1/UART.
    ++samplesTaken;
    emitUnsigned(samplesTaken);
    emitField(charge.elapsedUs);
    emitField(static_cast<uint8_t>(charge.status));
    emitField(discharge.elapsedUs);
    emitField(static_cast<uint8_t>(discharge.status));
    DigiKeyboard.sendKeyStroke(40); // Enter

    if (samplesTaken == rc_probe::SAMPLE_COUNT) {
        DigiKeyboard.delay(rc_probe::SETTLE_MS);
        pinMode(DRIVE_PIN, INPUT); // both measurement pins high impedance at end
        digitalWrite(DRIVE_PIN, LOW);
    }
}
