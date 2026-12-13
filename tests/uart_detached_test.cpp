#include "uart_detached_test.h"
#include <cassert>
#include <cstdio>

static void check(uint32_t time, bool transmit, uint8_t level) {
    const auto phase = uart_detached_test::phaseAt(time);
    assert(phase.transmit == transmit);
    assert(phase.level == level);
}

int main() {
    static_assert(uart_detached_test::END_MS == 480000UL, "Expected eight minutes");
    check(0, true, 60);
    check(59999, true, 60);
    check(60000, true, 127);
    check(239999, true, 127);
    check(240000, false, 0);
    check(359999, false, 0);
    check(360000, true, 127);
    check(419999, true, 127);
    check(420000, true, 60);
    check(479999, true, 60);
    check(480000, true, 0);
    check(UINT32_MAX, true, 0);
    uint8_t packet[uart_diagnostic::PACKET_SIZE] = {};
    uart_diagnostic::setLevel(packet, uart_detached_test::DETACHED_CODE);
    assert(packet[11] == 127);
    assert(packet[42] == (0xA0 ^ 127));
    std::puts("UART detached test: all tests passed");
}
