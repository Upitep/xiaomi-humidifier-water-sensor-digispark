#include "rc_probe.h"
#include <cassert>
#include <cstdio>

using namespace rc_probe;

struct FakeIO {
    uint32_t clock;
    uint32_t edgeAt;
    uint32_t crossingUs;
    bool initial;
    bool driven = false;
    bool target = false;
    bool neverCross = false;
    uint32_t serviceCalls = 0;

    FakeIO(uint32_t start, uint32_t crossing, bool initialHigh)
        : clock(start), edgeAt(start), crossingUs(crossing), initial(initialHigh) {}

    uint32_t now() { const uint32_t result = clock; clock += 5; return result; }
    bool read() const {
        return driven && !neverCross && (clock - edgeAt >= crossingUs) ? target : initial;
    }
    void drive(bool high) { driven = true; target = high; edgeAt = clock; }
    void service() { ++serviceCalls; }
};

int main() {
    FakeIO openInput(0, 15, false);
    auto reading = measureEdge(openInput, true);
    assert(reading.status == EdgeStatus::Reached && reading.elapsedUs <= 25);
    assert(openInput.serviceCalls == 0);

    FakeIO filled(0, 45000, true);
    reading = measureEdge(filled, false);
    assert(reading.status == EdgeStatus::Reached);
    assert(reading.elapsedUs >= 45000 && reading.elapsedUs <= 45010);
    assert(filled.serviceCalls > 0);

    FakeIO conductive(0, 0, false);
    conductive.neverCross = true;
    reading = measureEdge(conductive, true);
    assert(reading.status == EdgeStatus::Timeout && reading.elapsedUs == TIMEOUT_US);

    FakeIO alreadyLow(0, 0, false);
    reading = measureEdge(alreadyLow, false);
    assert(reading.status == EdgeStatus::AlreadyAtTarget && reading.elapsedUs == 0);

    FakeIO wrapped(UINT32_MAX - 100, 1000, false);
    reading = measureEdge(wrapped, true);
    assert(reading.status == EdgeStatus::Reached && reading.elapsedUs >= 1000 && reading.elapsedUs <= 1010);
    std::puts("RC probe: all tests passed");
}
