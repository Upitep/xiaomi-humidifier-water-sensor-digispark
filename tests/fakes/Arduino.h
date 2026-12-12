#pragma once
#include <stdint.h>
#include <stddef.h>
using byte = uint8_t;
constexpr uint8_t LOW = 0, HIGH = 1, INPUT_PULLUP = 2;
void pinMode(uint8_t pin, uint8_t mode);
int digitalRead(uint8_t pin);
void delay(unsigned long milliseconds);
