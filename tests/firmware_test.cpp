#include <Arduino.h>
#include <CapacitiveSensor.h>
#include <SendOnlySoftwareSerial.h>
#include <EEPROM.h>
#include "level_logic.h"
#include <cassert>
#include <cstdio>

using namespace level_logic;
std::deque<int32_t> sensorReadings;
std::vector<std::array<uint8_t, 43>> transmittedPackets;
unsigned long serialBaud = 0;
FakeEEPROM EEPROM;
static bool calibrationJumper = false;
static bool pullupConfigured = false;

extern int32_t minimumReading, maximumReading, previousReading;
extern bool calibrationRunning, calibrationFailed;
extern TimeoutConfirmation fullConfirmation;
void setup();
void loop();

void pinMode(uint8_t pin, uint8_t mode) {
    assert(pin == 3 && mode == INPUT_PULLUP);
    pullupConfigured = true;
}
int digitalRead(uint8_t pin) {
    assert(pin == 3 && pullupConfigured);
    return calibrationJumper ? LOW : HIGH;
}
void delay(unsigned long) {}

static void reset(bool jumper) {
    minimumReading = DEFAULT_MIN;
    maximumReading = DEFAULT_MAX;
    previousReading = -1;
    calibrationRunning = calibrationFailed = false;
    fullConfirmation = TimeoutConfirmation{};
    calibrationJumper = jumper;
    pullupConfigured = false;
    serialBaud = 0;
    sensorReadings.clear();
    transmittedPackets.clear();
    EEPROM.writes = 0;
}
static void assertLastPacket(uint8_t value) {
    assert(!transmittedPackets.empty());
    const auto &packet = transmittedPackets.back();
    const std::array<uint8_t, 43> original = {
        0xFA, 0x29, 0x03, 0x00, 0x00, 0x00, 0x00, 0x14, 0x9A, 0x00,
        0x00, 0x00, 0x03, 0x77, 0x72, 0x71, 0x03, 0x00, 0x6C, 0x4C,
        0x3B, 0x03, 0x2F, 0x15, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00,
        0x00, 0x21, 0x00, 0x00, 0x03, 0xE8, 0x00, 0x2c, 0x02, 0x6D,
        0x37, 0xD2, 0x00
    };
    uint8_t checksum = 0xA0;
    for (size_t i = 0; i < 42; ++i) {
        assert(packet[i] == (i == 11 ? value : original[i]));
        checksum ^= packet[i];
    }
    assert(packet[42] == checksum);
}
static void measure(int32_t raw, uint8_t expected) {
    sensorReadings.push_back(raw);
    loop();
    assert(sensorReadings.empty());
    assertLastPacket(expected);
}
static void confirmTimeout(uint8_t expected) {
    measure(TIMEOUT, 0);
    measure(TIMEOUT, 0);
    measure(TIMEOUT, expected);
}
static void enterCalibration(int32_t raw = 3000) {
    reset(true);
    sensorReadings.assign(BASELINE_SAMPLES, raw);
    setup();
    assert(serialBaud == 9600 && calibrationRunning && !calibrationFailed);
    assert(sensorReadings.empty());
    assert(transmittedPackets.size() == 100);
    assertLastPacket(120);
}

int main() {
    EEPROM.bytes.fill(0xFF);
    reset(false);
    setup();
    assert(serialBaud == 9600 && pullupConfigured && !calibrationRunning);
    assert(minimumReading == DEFAULT_MIN && maximumReading == DEFAULT_MAX);
    measure(6000, 60);
    measure(-1, 0);
    // Model a contact transient, detached low readings and a reattached full tank.
    // These are synthetic inputs, not evidence of actual sensor signatures.
    measure(TIMEOUT, 0);
    measure(100, 0);
    measure(6000, 60);
    measure(100, 0);
    confirmTimeout(125);
    measure(6000, 60);
    assert(EEPROM.writes == 0);

    enterCalibration();
    assert(minimumReading == 3050);
    measure(3050, 24);
    measure(9000, 120);
    measure(TIMEOUT, 0);
    measure(9000, 120);
    assert(calibrationRunning && EEPROM.writes == 0);
    confirmTimeout(125);
    assert(!calibrationRunning && !calibrationFailed && EEPROM.writes == 3);
    const auto saved = EEPROM.bytes;
    reset(false);
    setup();
    assert(minimumReading == 3050 && maximumReading == 8950);
    measure(6000, 60);

    reset(true);
    sensorReadings = {3000, TIMEOUT};
    setup();
    assert(calibrationFailed && EEPROM.writes == 0);
    loop();
    assertLastPacket(0);
    assert(EEPROM.bytes == saved);

    enterCalibration();
    confirmTimeout(0);
    assert(calibrationFailed && EEPROM.writes == 0 && EEPROM.bytes == saved);

    enterCalibration();
    measure(3100, 24);
    confirmTimeout(0);
    assert(calibrationFailed && EEPROM.writes == 0 && EEPROM.bytes == saved);

    enterCalibration(10000);
    assert(validRange(minimumReading, maximumReading));
    measure(12000, 39);
    measure(-1, 0);
    assert(calibrationFailed && EEPROM.bytes == saved);

    EEPROM.put(0, int32_t(6000));
    EEPROM.put(4, int32_t(6000));
    EEPROM.put(8, calibrationChecksum(6000, 6000));
    reset(false);
    setup();
    assert(minimumReading == DEFAULT_MIN && maximumReading == DEFAULT_MAX);
    std::puts("Firmware simulation: all tests passed");
}
