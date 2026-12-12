#include "level_logic.h"
#include <cassert>
#include <cstdio>

using namespace level_logic;

static void testBaseline() {
    Baseline baseline;
    int32_t minimum = -1;
    assert(!baseline.minimum(minimum));
    for (uint8_t index = 0; index < BASELINE_SAMPLES; ++index)
        assert(baseline.add(3000));
    assert(baseline.minimum(minimum));
    assert(minimum == 3050);

    // Upstream mistakenly accepted a negative reading after positive samples.
    Baseline failed;
    assert(failed.add(3000));
    assert(!failed.add(TIMEOUT));
    assert(!failed.add(3000));
    assert(!failed.minimum(minimum));

    Baseline zero;
    Baseline extreme;
    for (uint8_t index = 0; index < BASELINE_SAMPLES; ++index) {
        assert(zero.add(0));
        assert(extreme.add(MAX_RAW));
    }
    assert(!zero.minimum(minimum));
    assert(!extreme.minimum(minimum));
}

static void testRange() {
    assert(validRange(DEFAULT_MIN, DEFAULT_MAX));
    assert(!validRange(0, 9000));
    assert(!validRange(3000, 3000));
    assert(!validRange(3000, 2999));
    assert(!validRange(3000, 3049));
    assert(validRange(3000, 3050));
    assert(!validRange(3000, INT32_MAX));
    assert(!validRange(INT32_MIN, INT32_MAX));

    int32_t maximum = -1;
    assert(!calibratedMaximum(-1, 3050, maximum));
    assert(!calibratedMaximum(3100, 3050, maximum));
    assert(!calibratedMaximum(3149, 3050, maximum));
    assert(calibratedMaximum(3150, 3050, maximum));
    assert(maximum == 3100);
    assert(calibratedMaximum(9000, 3050, maximum));
    assert(maximum == 8950);

    assert(provisionalMaximum(3050) == DEFAULT_MAX);
    assert(validRange(10000, provisionalMaximum(10000)));
    assert(validRange(MAX_RAW - MIN_SPAN, provisionalMaximum(MAX_RAW - MIN_SPAN)));
}

static void testMapping() {
    assert(levelForReading(0, 3000, 9000, false) == 0);
    assert(levelForReading(3000, 3000, 9000, false) == 0);
    assert(levelForReading(3000, 3000, 9000, true) == 24);
    assert(levelForReading(3500, 3000, 9000, true) == 24);
    assert(levelForReading(6000, 3000, 9000, false) == 60);
    assert(levelForReading(9000, 3000, 9000, false) == 120);
    assert(levelForReading(10000, 3000, 9000, false) == 120);
    assert(levelForReading(TIMEOUT, 3000, 9000, false) == 125); // legacy, not safe fault detection
    assert(levelForReading(-1, 3000, 9000, true) == 0);
    assert(levelForReading(4000, 3000, 3000, false) == 0);
    assert(levelForReading(INT32_MAX, 3000, 9000, false) == 0);
    assert(levelForReading(MAX_RAW - 1, 1, MAX_RAW, false) == 119);
    uint8_t previous = 0;
    for (int32_t raw = 0; raw <= 10000; ++raw) {
        const uint8_t current = levelForReading(raw, 3000, 9000, false);
        assert(current >= previous);
        previous = current;
    }
}

static void testChecksums() {
    const uint32_t checksum = calibrationChecksum(3000, 9000);
    assert(checksum == (UINT32_C(12000) ^ UINT32_C(123456789)));
    assert(validStoredCalibration(3000, 9000, checksum));
    assert(!validStoredCalibration(3000, 9000, checksum ^ 1));
    assert(!validStoredCalibration(5000, 5000, calibrationChecksum(5000, 5000)));
    assert(!validStoredCalibration(-1, 9000, calibrationChecksum(-1, 9000)));
    assert(!validStoredCalibration(3000, INT32_MAX, calibrationChecksum(3000, INT32_MAX)));
    uint8_t packet[43] = {};
    assert(packetChecksum(packet) == 0xA0);
    packet[0] = 0xFA;
    packet[11] = 125;
    assert(packetChecksum(packet) == (0xA0 ^ 0xFA ^ 125));
    packet[42] = 0xFF;
    assert(packetChecksum(packet) == (0xA0 ^ 0xFA ^ 125));
}

static void testTimeoutConfirmation() {
    TimeoutConfirmation confirmation;
    assert(!confirmation.observe(TIMEOUT));
    assert(!confirmation.observe(TIMEOUT));
    assert(!confirmation.observe(3000));
    assert(!confirmation.observe(TIMEOUT));
    assert(!confirmation.observe(TIMEOUT));
    assert(confirmation.observe(TIMEOUT));
    for (unsigned index = 0; index < 300; ++index)
        assert(confirmation.observe(TIMEOUT));
    assert(!confirmation.observe(-1));
    assert(!confirmation.observe(TIMEOUT));
}

int main() {
    testTimeoutConfirmation();
    testBaseline();
    testRange();
    testMapping();
    testChecksums();
    std::puts("Water-level logic: all tests passed");
}
