#pragma once
#include "uart_diagnostic.h"

namespace uart_detached_test {

constexpr uint8_t DETACHED_CODE = 127;
constexpr uint32_t END_MS = 480000UL;

inline uart_diagnostic::Phase phaseAt(uint32_t elapsedMs) {
    if (elapsedMs < 60000UL)  return {true, 60};
    if (elapsedMs < 240000UL) return {true, DETACHED_CODE};
    if (elapsedMs < 360000UL) return {false, 0};
    if (elapsedMs < 420000UL) return {true, DETACHED_CODE};
    if (elapsedMs < END_MS)   return {true, 60};
    return {true, 0};
}
} // namespace uart_detached_test
