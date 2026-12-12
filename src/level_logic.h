#pragma once
#include <stdint.h>
#include <limits.h>

namespace level_logic {

// CapacitiveSensor accepts uint8_t; upstream's 1000 actually meant 232.
constexpr uint8_t SAMPLE_COUNT = 232;
constexpr uint8_t BASELINE_SAMPLES = 32;
constexpr int32_t HYSTERESIS = 50;
constexpr int32_t MIN_SPAN = 50;
constexpr int32_t DEFAULT_MIN = 3000;
constexpr int32_t DEFAULT_MAX = 9000;
constexpr int32_t TIMEOUT = -2;
constexpr uint8_t FULL_CONFIRM_SAMPLES = 3;

// A single timeout can be a transient during electrode contact changes.
// This is debounce only: a persistent fault can still look like a full tank.
struct TimeoutConfirmation {
    uint8_t consecutive = 0;
    bool observe(int32_t raw) {
        if (raw != TIMEOUT) {
            consecutive = 0;
            return false;
        }
        if (consecutive < FULL_CONFIRM_SAMPLES)
            ++consecutive;
        return consecutive == FULL_CONFIRM_SAMPLES;
    }
};
// Arithmetic bound, not a physical sensor limit. Keeps sum and mapping in int32_t.
constexpr int32_t MAX_RAW = INT32_MAX / 120;

inline bool validReading(int32_t raw) {
    return raw >= 0 && raw <= MAX_RAW;
}

inline bool validRange(int32_t minimum, int32_t maximum) {
    return minimum > 0 && maximum <= MAX_RAW &&
           maximum > minimum && maximum - minimum >= MIN_SPAN;
}

struct Baseline {
    int32_t sum = 0;
    uint8_t count = 0;
    bool failed = false;

    bool add(int32_t raw) {
        if (failed || count >= BASELINE_SAMPLES || !validReading(raw)) {
            failed = true;
            return false;
        }
        sum += raw;
        ++count;
        return true;
    }

    bool minimum(int32_t &result) const {
        if (failed || count != BASELINE_SAMPLES || sum <= 0)
            return false;
        const int32_t candidate = sum / BASELINE_SAMPLES + HYSTERESIS;
        if (!validRange(candidate, MAX_RAW))
            return false;
        result = candidate;
        return true;
    }
};

inline int32_t provisionalMaximum(int32_t minimum) {
    if (validRange(minimum, DEFAULT_MAX))
        return DEFAULT_MAX;
    const int32_t candidate = minimum + (DEFAULT_MAX - DEFAULT_MIN);
    return candidate <= MAX_RAW ? candidate : MAX_RAW;
}

inline bool calibratedMaximum(int32_t previous, int32_t minimum, int32_t &maximum) {
    if (!validReading(previous) || previous < HYSTERESIS)
        return false;
    const int32_t candidate = previous - HYSTERESIS;
    if (!validRange(minimum, candidate))
        return false;
    maximum = candidate;
    return true;
}

// The original protocol treats a timeout as full. This is ambiguous in hardware.
inline uint8_t levelForReading(int32_t raw, int32_t minimum, int32_t maximum, bool calibrating) {
    if (!validRange(minimum, maximum))
        return 0;
    if (raw == TIMEOUT)
        return 125;
    if (!validReading(raw))
        return 0;
    const uint8_t floor = calibrating ? 24 : 0;
    if (raw <= minimum)
        return floor;
    if (raw >= maximum)
        return 120;
    const int32_t mapped = (raw - minimum) * 120 / (maximum - minimum);
    return mapped < floor ? floor : static_cast<uint8_t>(mapped);
}

inline uint32_t calibrationChecksum(int32_t minimum, int32_t maximum) {
    // Match the original AVR 32-bit EEPROM representation without signed overflow.
    return (static_cast<uint32_t>(minimum) + static_cast<uint32_t>(maximum)) ^ UINT32_C(123456789);
}

inline bool validStoredCalibration(int32_t minimum, int32_t maximum, uint32_t checksum) {
    return validRange(minimum, maximum) && checksum == calibrationChecksum(minimum, maximum);
}

inline uint8_t packetChecksum(const uint8_t *packet) {
    uint8_t checksum = 0xA0;
    for (uint8_t index = 0; index < 42; ++index)
        checksum ^= packet[index];
    return checksum;
}

} // namespace level_logic
