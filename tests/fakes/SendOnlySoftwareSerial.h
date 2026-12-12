#pragma once
#include <Arduino.h>
#include <array>
#include <cassert>
#include <algorithm>
#include <vector>
extern std::vector<std::array<uint8_t, 43>> transmittedPackets;
extern unsigned long serialBaud;
class SendOnlySoftwareSerial {
public:
    explicit SendOnlySoftwareSerial(uint8_t pin) { assert(pin == 1); }
    void begin(unsigned long baud) { serialBaud = baud; }
    size_t write(const uint8_t *bytes, size_t count) {
        assert(count == 43);
        std::array<uint8_t, 43> packet;
        std::copy(bytes, bytes + count, packet.begin());
        transmittedPackets.push_back(packet);
        return count;
    }
};
