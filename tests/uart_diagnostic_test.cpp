#include "uart_diagnostic.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>

using namespace uart_diagnostic;

static void assertPhase(uint32_t elapsed, bool transmit, uint8_t level) {
    const Phase phase = phaseAt(elapsed);
    assert(phase.transmit == transmit);
    assert(phase.level == level);
}

int main() {
    assertPhase(0, true, 60);
    assertPhase(89999, true, 60);
    assertPhase(90000, true, 0);
    assertPhase(179999, true, 0);
    assertPhase(180000, true, 60);
    assertPhase(269999, true, 60);
    assertPhase(270000, true, 125);
    assertPhase(329999, true, 125);
    assertPhase(330000, true, 60);
    assertPhase(389999, true, 60);
    assertPhase(390000, false, 0);
    assertPhase(509999, false, 0);
    assertPhase(510000, true, 60);
    assertPhase(599999, true, 60);
    assertPhase(600000, true, 0);
    assertPhase(UINT32_MAX, true, 0);
    uint8_t packet[PACKET_SIZE] = {0xFA, 0x29, 0x03, 0x00, 0x00, 0x00, 0x00, 0x14, 0x9A, 0x00, 0x00, 0x00, 0x03, 0x77, 0x72, 0x71, 0x03, 0x00, 0x6C, 0x4C, 0x3B, 0x03, 0x2F, 0x15, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x21, 0x00, 0x00, 0x03, 0xE8, 0x00, 0x2c, 0x02, 0x6D, 0x37, 0xD2, 0x00};
    for (uint8_t level : {uint8_t(0), uint8_t(60), uint8_t(125)}) {
        setLevel(packet, level);
        assert(packet[11] == level);
        uint8_t checksum = 0xA0;
        for (uint8_t i = 0; i < 42; ++i)
            checksum ^= packet[i];
        assert(packet[42] == checksum);
    }
    std::puts("UART diagnostic sequence: all tests passed");
}
