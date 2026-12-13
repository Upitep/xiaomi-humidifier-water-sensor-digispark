# Agent instructions

## Scope
This fork adapts the upstream Digispark water-level sensor firmware to a Smartmi Evaporative Humidifier 2 CJXJSQ04ZM with a digital display and separate XG221013K sensor module. Hardware compatibility and repaired-device behavior are not yet verified. Keep upstream master intact until reviewed and tested.

## Hardware
- Blue MicroUSB Digispark ATtiny85 clone, Micronucleus 1.6; PlatformIO environment `digispark-tiny`.
- P0: capacitive sender; P2: TP sensor input; measured 1002–1003 kOhm resistor between P0 and P2.
- P1: TX-only UART, 9600 baud, to original connector pin 3. Pin 1 is expected +5 V (verify before power-on), pin 2 GND. Pins 4/5 unused by replacement; isolate old electronics.
- P3: active-low calibration input sampled at startup. White service loop to GND, cut after successful initial calibration with power disconnected; reconnect for subsequent calibration. Never connect USB and humidifier supply simultaneously.
- Retain original connector and electrode contacts; plan to remove U1, R3/R4/R5 and isolate TP. Verify all isolation and supply voltage before power-on. Ground jumper from connector pin 2 to ground electrode, separate ground wire to Digispark.
- Wire colors: red +5 V, gray ground, yellow UART, green TP, white calibration loop. AWG24; short TP lead without mechanical strain.
- Passive sensor measured about 1 nF empty, up to 60 nF near full and apparent 146 nF when water bridges probes; the last reading is not a reliable pure capacitance value.

## Firmware constraints
- Preserve the 43-byte UART packet, water-level byte 11, XOR checksum byte 42 and 9600 baud unless evidence supports a change.
- Existing `SAMPLES_NUMBER=1000` truncates to 232 in the uint8_t CapacitiveSensor API. Make 232 explicit to preserve existing behavior.
- Fix calibration error checking per sample, reject invalid calibration ranges and EEPROM values, use INPUT_PULLUP on P3. Avoid arithmetic overflow and division by zero.
- Timeout (-2) is not uniquely proof of full water level; retain the legacy full code only after three consecutive timeouts; document the remaining ambiguity and investigate with real measurements before further changes. Do not claim dry-run protection until tested on hardware.
- Original EEPROM uses three 32-bit values at offsets 0, 4, 8. Keep format compatible where possible.
- Original build reported 4076/6012 bytes flash and 130/512 bytes static RAM. Verify new AVR build and host tests; distinguish host tests from hardware tests.

## Hardware acceptance
Calibrate with fully assembled lower tank and drum, water just below sensor holes, then slowly fill via normal inlet using premeasured volumes. Do not overfill. Confirm display behavior, monotonic level, empty-tank stop, restart persistence and recovery from faults before final potting. Protect electronics from water, do not handle powered exposed circuitry. Repeat calibration after coating cures. Keep service loop accessible.

Do not change wiring or calibrate on assumptions about the display variant. Record measured data and unresolved questions in the repository.

## Tank removal / input protection
Owner previously removed the powered upper assembly to wash/refill the tank. The upstream author's repair report associates this with failures. Do not assume the stock separation indication survives the modification. See `docs/electrode-protection.md` for a proposed series 1 kOhm TP resistor (not yet validated) and the safety limitations. Unplug before removing the upper assembly until hardware protection and behavior are qualified.

## UART diagnostics branch
The `feature/uart-protocol-diagnostics` branch adds a one-shot binary UART generator (`digispark-tiny-uart-test`), separate from production and text debug firmware. See `docs/uart-protocol-diagnostics.ru.md`. It must never be treated as a water sensor or used unattended. Do not invent unknown packet fields or infer physical tank detection from serial silence alone.

## High impedance sensing branch
UART investigation closed on the owner's unit: 0–120 for level, 125 overflow, 127 detached (matching stock open-input 105% and flashing tank). See docs/uart-detached-test-results.md. New experimental branch provides standalone high-impedance RC probe, P0 drives through 1 MOhm, P2 stays input without pull-up. See docs/rc-probe.ru.md. Never connect this USB HID diagnostic to the humidifier harness or powered equipment. No thresholds, production algorithm, EEPROM changes or hardware protection claims before measured distributions. Keep master and fix/firmware-stability unchanged.
