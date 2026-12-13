#include "uart_code_scan.h"
#include <cassert>
#include <cstdio>

int main() {
    using namespace uart_code_scan;
    const uint8_t expected[] = {0, 255, 254, 253, 127, 128, 153, 120, 121, 122, 123, 124, 125, 126};
    static_assert(COUNT == sizeof(expected), "Unexpected candidate count");
    static_assert(END_MS == 900000UL, "Unexpected test duration");
    assert(codeAt(0) == 60);
    assert(codeAt(START_MS - 1) == 60);
    for (uint8_t index = 0; index < COUNT; ++index) {
        const uint32_t start = START_MS + index * SLOT_MS;
        assert(codeAt(start) == expected[index]);
        assert(codeAt(start + TEST_MS - 1) == expected[index]);
        assert(codeAt(start + TEST_MS) == 60);
        assert(codeAt(start + SLOT_MS - 1) == 60);
    }
    assert(codeAt(END_MS) == 0);
    assert(codeAt(UINT32_MAX) == 0);
    std::puts("UART code scan: all tests passed");
}
