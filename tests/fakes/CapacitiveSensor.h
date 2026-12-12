#pragma once
#include <Arduino.h>
#include <cassert>
#include <deque>
extern std::deque<int32_t> sensorReadings;
class CapacitiveSensor {
public:
    CapacitiveSensor(uint8_t sender, uint8_t receiver) { assert(sender == 0 && receiver == 2); }
    void set_CS_AutocaL_Millis(unsigned long) {}
    void set_CS_Timeout_Millis(unsigned long) {}
    long capacitiveSensorRaw(uint8_t samples) {
        assert(samples == 232 && !sensorReadings.empty());
        const auto result = sensorReadings.front();
        sensorReadings.pop_front();
        return result;
    }
};
