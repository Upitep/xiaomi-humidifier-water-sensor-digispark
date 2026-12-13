#pragma once
#include <stdint.h>

namespace uart_code_scan {
// Hypotheses, not known status codes. Only byte 11 is varied.
constexpr uint8_t candidates[] = {0, 255, 254, 253, 127, 128, 153, 120, 121, 122, 123, 124, 125, 126};
constexpr uint8_t COUNT = sizeof(candidates) / sizeof(candidates[0]);
constexpr uint32_t START_MS = 60000UL;
constexpr uint32_t TEST_MS = 40000UL;
constexpr uint32_t RECOVERY_MS = 20000UL;
constexpr uint32_t SLOT_MS = TEST_MS + RECOVERY_MS;
constexpr uint32_t END_MS = START_MS + COUNT * SLOT_MS;

inline uint8_t codeAt(uint32_t elapsed) {
    if (elapsed < START_MS)
        return 60;
    if (elapsed >= END_MS)
        return 0;
    const uint32_t offset = elapsed - START_MS;
    const uint8_t index = static_cast<uint8_t>(offset / SLOT_MS);
    return offset % SLOT_MS < TEST_MS ? candidates[index] : 60;
}
} // namespace uart_code_scan
