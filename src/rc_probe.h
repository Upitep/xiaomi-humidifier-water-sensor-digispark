#pragma once
#include <stdint.h>

namespace rc_probe {

constexpr uint32_t TIMEOUT_US = 300000UL;
constexpr uint32_t FAST_POLL_US = 200UL;
constexpr uint16_t SETTLE_MS = 1000;
constexpr uint8_t SAMPLE_COUNT = 12;

enum class EdgeStatus : uint8_t {
    Reached = 0,
    Timeout = 1,
    AlreadyAtTarget = 2
};

struct EdgeReading {
    uint32_t elapsedUs;
    EdgeStatus status;
};

// IO contract: read() senses an input without enabling pull-up;
// drive() changes only the sender output; now() is a wrapping us counter;
// service() handles the transport without changing either measurement pin.
template <typename IO>
EdgeReading measureEdge(IO& io, bool targetHigh) {
    const bool initialHigh = io.read();
    const uint32_t startedAt = io.now();
    io.drive(targetHigh);
    if (initialHigh == targetHigh)
        return {0, EdgeStatus::AlreadyAtTarget};

    for (;;) {
        const uint32_t elapsed = io.now() - startedAt;
        if (elapsed >= TIMEOUT_US)
            return {TIMEOUT_US, EdgeStatus::Timeout};
        if (io.read() == targetHigh)
            return {elapsed, EdgeStatus::Reached};
        // Observe small disconnected capacitances before polling USB.
        // USB interrupts and digital I/O overhead still affect accuracy.
        if (elapsed >= FAST_POLL_US)
            io.service();
    }
}

} // namespace rc_probe
