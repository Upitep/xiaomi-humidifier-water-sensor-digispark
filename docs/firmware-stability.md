# Firmware stability and hardware validation

Status: candidate firmware; not hardware-validated. The upstream implementation remains on master until review. This document distinguishes measured facts from assumptions.

## Changes

- Explicit 232 samples (the effective value of the original 1000 passed to an 8-bit parameter). No deliberate sensitivity change.
- Require all 32 baseline samples to be nonnegative and valid. Do not save an incomplete baseline.
- Guard arithmetic in the mapping and baseline sum; reject invalid calibration ranges. Require at least 50 raw counts between calibrated minimum and maximum, a conservative software guard based on the existing hysteresis, not a physical sensor specification.
- When the new minimum exceeds the default maximum, choose a provisional valid maximum; do not write it to EEPROM.
- Complete calibration only after a real valid preceding sample and three consecutive timeouts with sufficient range. The initial accumulated sum is no longer treated as a sample.
- On failed calibration, send level 0 until power-cycle and preserve the previous EEPROM contents. This replaces the upstream 75 failure indication. The actual display/stop response is unverified.
- Validate both EEPROM range and checksum. Invalid or absent EEPROM data falls back to upstream defaults (3000/9000); this is not a calibrated or guaranteed safe state.
- P3 uses INPUT_PULLUP, in addition to any external pull-up. Preserve calibration loop wiring.
- Preserve 43-byte UART frame, 9600 baud, byte 11 level and XOR checksum at byte 42. Preserve 12-byte EEPROM layout.
- Keep the upstream normal-operation timeout code (raw -2 -> 125) for compatibility, but require three consecutive timeout readings. The first two send 0; a finite sample resets confirmation immediately. A timeout does NOT uniquely identify a full tank. No reliable dry-run protection can be claimed from this firmware alone.

## Build and test

Production (default):
```sh
pio run -e digispark-tiny
pio run -e digispark-tiny -t upload
```

Host tests (C++11 compiler):
```sh
g++ -std=c++11 -Wall -Wextra -Werror -pedantic -fsanitize=undefined -Isrc tests/level_logic_test.cpp -o /tmp/level_logic_test
/tmp/level_logic_test
g++ -std=c++11 -Wall -Wextra -Werror -pedantic -fsanitize=undefined -Itests/fakes -Isrc src/main.cpp tests/firmware_test.cpp -o /tmp/firmware_test
/tmp/firmware_test
```

The CI workflow tests pure logic and simulates actual setup/loop against fake Arduino, sensor, UART and EEPROM interfaces, then compiles both firmware environments. Platform and library versions are pinned to the successful initial AVR build. It cannot verify the sensor, bootloader, wiring, display or motor protection.

## Diagnostic build

```sh
pio run -e digispark-tiny-debug
pio run -e digispark-tiny-debug -t upload
```

This firmware sends text on P1 instead of the binary humidifier protocol. Disconnect P1 from the main board; do not use it to operate the humidifier. Read P1 with a compatible 5 V TTL UART receiver (RX and common ground, 9600 baud); never use RS-232 voltage levels. Do not connect a second power supply or the USB cable while the humidifier powers the board. The MicroUSB connector is for programming, not a UART bridge. Debug output changes timing, so it is only a diagnostic aid.

## Bench and assembled-device validation

1. Unpowered: confirm connector pin numbering, TP isolated from old electronics, GND continuity, resistor value and no shorts. Confirm original controller and unused signal lines are isolated.
2. Verify supply voltage/polarity before connecting Digispark. Do not expose powered circuitry to water. Do not deliberately short TP to GND: the sensor library actively drives its receive pin during a measurement.
3. Before assembly, measure volumes for the sensor holes, normal MAX mark and intermediate levels with the drum installed; fill only through the intended inlet during live tests. Keep electronics enclosed and do not overfill.
4. With the P3/GND loop closed, run first calibration under supervision. Allow the startup indication and baseline acquisition to finish before adding water. The source sends 120 for the initial 68 packets and 32 baseline measurements, so the display may initially show full even when water is low. Exact digital-display behavior is not yet verified.
5. Increase water slowly, not beyond MAX. If no valid completion occurs by MAX, stop and investigate; do not add more water. Disconnect power before opening or cutting the loop. Isolate both loop ends individually.
6. Restart with P3 open. Check persistence, monotonic indication at known water volumes, and that actual empty/low tank stops the motor as intended. A full indication during a fault is a known limitation; do not run unattended until behavior is verified.
7. Protect/secure the electronics only after functional tests. Repeat calibration after coating cures and verify empty-tank behavior again.

## Measurements to collect

| Condition | Water volume (mL) | Raw reading (min/median/max) | Timeouts | Display | Motor state |
| --- | --- | --- | --- | --- | --- |
| Empty | | | | | |
| Just below holes | | | | | |
| 25% of usable fill | | | | | |
| 50% | | | | | |
| 75% | | | | | |
| At normal MAX | | | | | |
| Restart at half fill | | | | | |

Do not deliberately cause shorts or disconnect powered electrodes. Sensor raw counts are not capacitance in nF. The prior multimeter readings (~1 nF empty, ~60 nF near full and apparent ~146 nF when water bridges probes) are only preliminary observations. The third reading can be affected by conductivity.

Future work: characterize timeout frequency and the difference between physical empty and the minimum usable water level; decide whether a software-only discrimination is possible. Add filtering only after measuring noise and response latency.

See [electrode protection and tank removal](electrode-protection.md) for the next hardware validation stage.
