#include <Arduino.h>
#include <SendOnlySoftwareSerial.h>
#include <CapacitiveSensor.h>
#include <EEPROM.h>
#include "level_logic.h"

using namespace level_logic;

constexpr uint8_t SENDER_PIN = 0;
constexpr uint8_t SENSOR_PIN = 2;
constexpr uint8_t AUTOCAL_PIN = 3;
constexpr unsigned long TIMEOUT_MS = 500;

byte packet[] = {0xFA, 0x29, 0x03, 0x00, 0x00, 0x00, 0x00, 0x14, 0x9A, 0x00, 0x00, 0x00, 0x03, 0x77, 0x72, 0x71, 0x03, 0x00, 0x6C, 0x4C, 0x3B, 0x03, 0x2F, 0x15, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x21, 0x00, 0x00, 0x03, 0xE8, 0x00, 0x2c, 0x02, 0x6D, 0x37, 0xD2, 0x00};
static_assert(sizeof(packet) == 43, "Unexpected UART packet size");

int32_t minimumReading = DEFAULT_MIN;
int32_t maximumReading = DEFAULT_MAX;
int32_t previousReading = -1;
bool calibrationRunning = false;
bool calibrationFailed = false;
TimeoutConfirmation fullConfirmation;

CapacitiveSensor sensor(SENDER_PIN, SENSOR_PIN);
SendOnlySoftwareSerial outSerial(1);

void sendPacket(uint8_t value) {
    packet[11] = value;
    packet[42] = packetChecksum(packet);
#ifndef DEBUG
    outSerial.write(packet, sizeof(packet));
#else
    // Debug is text-only; disconnect P1 from the humidifier main board.
    outSerial.print("Packet: ");
    outSerial.println(static_cast<long>(value));
#endif
}

void readCalibration() {
    int32_t storedMin;
    int32_t storedMax;
    uint32_t storedChecksum;
    EEPROM.get(0, storedMin);
    EEPROM.get(4, storedMax);
    EEPROM.get(8, storedChecksum);
    if (validStoredCalibration(storedMin, storedMax, storedChecksum)) {
        minimumReading = storedMin;
        maximumReading = storedMax;
    }
}

void writeCalibration() {
    EEPROM.put(0, minimumReading);
    EEPROM.put(4, maximumReading);
    EEPROM.put(8, calibrationChecksum(minimumReading, maximumReading));
}

void setup() {
    sensor.set_CS_AutocaL_Millis(0xFFFFFFFFUL);
    sensor.set_CS_Timeout_Millis(TIMEOUT_MS);
    outSerial.begin(9600);
    pinMode(AUTOCAL_PIN, INPUT_PULLUP);

    if (digitalRead(AUTOCAL_PIN) != LOW) {
        readCalibration();
        return;
    }

    // Preserve the upstream calibration-entry indication.
    for (uint8_t index = 0; index < 68; ++index) {
        sendPacket(120);
        delay(100);
    }

    Baseline baseline;
    for (uint8_t index = 0; index < BASELINE_SAMPLES; ++index) {
        if (!baseline.add(sensor.capacitiveSensorRaw(SAMPLE_COUNT))) {
            calibrationFailed = true;
            return;
        }
        sendPacket(120);
        delay(100);
    }

    if (!baseline.minimum(minimumReading)) {
        calibrationFailed = true;
        return;
    }

    // The measured minimum may exceed the old default maximum.
    maximumReading = provisionalMaximum(minimumReading);
    calibrationRunning = true;
}

void loop() {
    if (calibrationFailed) {
        // Request an empty tank rather than advertise a usable level.
        // Power-cycle to retry; the previous EEPROM calibration is untouched.
        sendPacket(0);
        delay(100);
        return;
    }

    const int32_t raw = sensor.capacitiveSensorRaw(SAMPLE_COUNT);
    const bool fullConfirmed = fullConfirmation.observe(raw);

    if (calibrationRunning) {
        if (raw == TIMEOUT && fullConfirmed) {
            int32_t candidateMaximum;
            if (calibratedMaximum(previousReading, minimumReading, candidateMaximum)) {
                maximumReading = candidateMaximum;
                writeCalibration();
                calibrationRunning = false;
            } else {
                calibrationFailed = true;
            }
        } else if (raw != TIMEOUT && !validReading(raw)) {
            calibrationFailed = true;
        }
    }

    const uint8_t value = (calibrationFailed || (raw == TIMEOUT && !fullConfirmed)) ? 0 :
        levelForReading(raw, minimumReading, maximumReading, calibrationRunning);
    // Keep the last finite sample across a burst of timeouts for calibration.
    if (raw != TIMEOUT)
        previousReading = validReading(raw) ? raw : -1;
    sendPacket(value);

#ifdef DEBUG
    outSerial.print("raw=");
    outSerial.print(static_cast<long>(raw));
    outSerial.print(" value=");
    outSerial.print(static_cast<long>(value));
    outSerial.print(" calibrating=");
    outSerial.print(static_cast<long>(calibrationRunning));
    outSerial.print(" failed=");
    outSerial.print(static_cast<long>(calibrationFailed));
    outSerial.print(" min=");
    outSerial.print(static_cast<long>(minimumReading));
    outSerial.print(" max=");
    outSerial.println(static_cast<long>(maximumReading));
#endif
    delay(100);
}
