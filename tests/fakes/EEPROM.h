#pragma once
#include <Arduino.h>
#include <array>
#include <cassert>
#include <cstring>
struct FakeEEPROM {
    std::array<uint8_t, 12> bytes;
    unsigned writes = 0;
    template<typename T> T &get(int address, T &value) {
        assert(address >= 0 && static_cast<size_t>(address) + sizeof(T) <= bytes.size());
        std::memcpy(&value, bytes.data() + address, sizeof(T));
        return value;
    }
    template<typename T> const T &put(int address, const T &value) {
        assert(address >= 0 && static_cast<size_t>(address) + sizeof(T) <= bytes.size());
        std::memcpy(bytes.data() + address, &value, sizeof(T));
        ++writes;
        return value;
    }
};
extern FakeEEPROM EEPROM;
