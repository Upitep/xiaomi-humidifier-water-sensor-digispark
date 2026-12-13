# UART bench results — CJXJSQ04ZM

Owner report, 2026-12-14 (local chat date). Diagnostic firmware commit b42717fece81d7c6999debf5b2683c1548590d60. Real device, not host simulation. No physical separation was tested in this sequence.

| Phase | Sent code | Observed display / app | Fan | Notes |
| --- | --- | --- | --- | --- |
| 1 | 60 | 50% | Running | |
| 2 | 0 | 0%, red bucket icon | Stopped with air drying disabled | With drying enabled, fan stopping is not assured |
| 3 | 60 | 50% | Running again | |
| 4 | 125 | Display 99%, app 104% | Running | Several audible warnings, approximately three |
| 5 | 60 | 50% | Running | |
| 6 | No packets for scheduled 120 seconds | 50% unchanged | Running | No observed change |
| 7 | 60 | 50% unchanged | Running | No observed change |
| 8 | 0 | 0%, red bucket icon | Stopped | |

## Conclusions and limitations

- The existing 43-byte packet at 9600 baud is accepted by this device. Codes 0 and 60 cause the expected empty/half-level transitions and automatic fan recovery under tested conditions. Code 125 causes a high-water audible warning. The observed points are consistent with app percentage = code * 100 / 120, but rounding and intermediate points are not established. Display caps at 99% at code 125 in this test. Preserve code 125 for now.
- Silence is NOT a safe stop command: the device retained the previous 50% value and kept running throughout the two-minute silence phase. Do not equate loss of UART with tank removal. A stuck or unpowered replacement may leave the main board running on stale data. Continuous zero packets can stop the fan when drying is disabled; they do not prove a distinct tank-removal notification or stop in all modes.
- No separate tank-detached notification was reported in this experiment. The original controller's mechanism remains unknown. Actual sensor measurement, electrical input protection, tank separation and the behavior of pins 4/5 remain unverified.
- Do not use a fixed-level emulator unattended or in normal operation. Do not intentionally remove the powered upper block.
- Next: characterize detached/empty/filled sensor signatures in a controlled diagnostic setup. Investigate documented protocol fields or verified captured frames for distinct separation status; do not blindly mutate unknown fields. Consider watchdog recovery and actively transmitting zero on invalid readings, while recognizing that a watchdog does not solve power loss or a broken UART and that persistent sensor timeout can look like full.
- Reference: [MIoT spec zhimi.humidifier.ca4](https://home.miot-spec.com/spec/zhimi.humidifier.ca4) exposes separate fault (SIID 2 PIID 2) and water-level (SIID 2 PIID 7) properties; this is the application API, not a mapping of the sensor UART bytes.

## Owner clarification and manual cross-check

The owner confirms that the original controller also reported >100% during overflow (exact value and distinction from normal MAX not recalled), and emitted audible warnings when filling. Air drying is an intended user-selectable function, not a bug. The [CJXJSQ04ZM manual](https://device.report/manual/8900122), Control panel, Adding water and Air-drying mode sections, describes the flashing indicator above 100%, audible overfill warning, and about eight hours of drying below 10% when enabled (automatic stop below 10% when disabled). Preserve these stock behaviors; do not clamp 125 to 120. Verify the actual response to 120 and nearby codes. The manual does not specify the sensor UART values or physical electrode threshold.

A second bench experiment varies only the known level byte; see [UART code scan](uart-code-scan.ru.md). Candidate codes are hypotheses, not a decoded separation command.
