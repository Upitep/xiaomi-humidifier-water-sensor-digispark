#include <Arduino.h>
#include <SendOnlySoftwareSerial.h>
#include "uart_diagnostic.h"
#ifdef UART_CODE_SCAN
#include "uart_code_scan.h"
#elif defined(UART_DETACHED_TEST)
#include "uart_detached_test.h"
#endif

using namespace uart_diagnostic;

constexpr uint8_t TX_PIN = 1;
constexpr unsigned long BAUD = 9600;
uint8_t packet[PACKET_SIZE] = {0xFA, 0x29, 0x03, 0x00, 0x00, 0x00, 0x00, 0x14, 0x9A, 0x00, 0x00, 0x00, 0x03, 0x77, 0x72, 0x71, 0x03, 0x00, 0x6C, 0x4C, 0x3B, 0x03, 0x2F, 0x15, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x21, 0x00, 0x00, 0x03, 0xE8, 0x00, 0x2c, 0x02, 0x6D, 0x37, 0xD2, 0x00};
SendOnlySoftwareSerial uart(TX_PIN);
uint32_t startedAt = 0;
bool sequenceFinished = false;

void setup() {
    // No sensor, calibration jumper, EEPROM or USB serial are used.
    uart.begin(BAUD);
    startedAt = static_cast<uint32_t>(millis());
}

void loop() {
    const uint32_t elapsed = static_cast<uint32_t>(millis()) - startedAt;
#ifdef UART_CODE_SCAN
    if (elapsed >= uart_code_scan::END_MS)
        sequenceFinished = true;
    const Phase phase = {true, uart_code_scan::codeAt(sequenceFinished ? uart_code_scan::END_MS : elapsed)};
#elif defined(UART_DETACHED_TEST)
    if (elapsed >= uart_detached_test::END_MS)
        sequenceFinished = true;
    const Phase phase = uart_detached_test::phaseAt(sequenceFinished ? uart_detached_test::END_MS : elapsed);
#else
    if (elapsed >= END_MS)
        sequenceFinished = true;
    const Phase phase = phaseAt(sequenceFinished ? END_MS : elapsed);
#endif
    if (phase.transmit) {
        setLevel(packet, phase.level);
        uart.write(packet, sizeof(packet));
    }
    // Same inter-packet pause as the upstream sensor firmware.
    delay(100);
}
