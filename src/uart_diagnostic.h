#pragma once
#include <stdint.h>
#include "level_logic.h"

namespace uart_diagnostic {

constexpr uint8_t PACKET_SIZE = 43;
constexpr uint8_t LEVEL_OFFSET = 11;
constexpr uint8_t CHECKSUM_OFFSET = 42;

struct Phase {
    bool transmit;
    uint8_t level;
};

// One-shot sequence. Time is measured after setup, not from USB insertion.
// Silence leaves the TX line idle high (not a physical cable disconnect).
constexpr uint32_t END_MS = 600000UL;

inline Phase phaseAt(uint32_t elapsedMs) {
    if (elapsedMs < 90000UL)  return {true, 60};
    if (elapsedMs < 180000UL) return {true, 0};
    if (elapsedMs < 270000UL) return {true, 60};
    if (elapsedMs < 330000UL) return {true, 125};
    if (elapsedMs < 390000UL) return {true, 60};
    if (elapsedMs < 510000UL) return {false, 0};
    if (elapsedMs < END_MS)   return {true, 60};
    return {true, 0};
}

inline void setLevel(uint8_t (&packet)[PACKET_SIZE], uint8_t level) {
    packet[LEVEL_OFFSET] = level;
    packet[CHECKSUM_OFFSET] = level_logic::packetChecksum(packet);
}

} // namespace uart_diagnostic
