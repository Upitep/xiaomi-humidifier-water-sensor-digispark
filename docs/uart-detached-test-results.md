# Third UART bench experiment — sustained detached state

Owner report for CJXJSQ04ZM, diagnostic firmware commit f285c19c4f13da4574c03bd452d9e0b2f7ebbfd7, environment digispark-tiny-uart-detached. Air drying enabled as specified in the experiment; the final zero-code behavior is consistent with that setting. No physical separation was performed; this is a UART emulation test.

| Time | Input | Display | Mi Home level | Fan | Reported observation |
| --- | --- | --- | --- | --- | --- |
| 00:00 | 60 | 50% | 50% | Running | Normal operation |
| 01:00 | 127 | Flashing tank icon | 105% | Stopped | Водяной бачок отделен от вентилятора |
| 02:00 | 127, reopened Mi Home device page | Flashing tank icon | 105% | Stopped | No repeated notification |
| 03:30 | 127, sustained | Flashing tank icon | 105% | Stopped | No repeated notification |
| 04:00 | UART silence | Flashing tank icon | 105% | Stopped | No repeated notification |
| 06:00 | 127 resumed | Flashing tank icon | 105% | Stopped | No repeated notification |
| 07:00 | 60 | 50% | 50% | Running | Normal operation restored |
| 08:00 | 0 | Flashing red tank icon | 0% | Running | Consistent with air drying |

## Confirmed on the tested unit

- Code 127 generates the distinct detached-tank indication and stops the fan even in the drying-enabled test. Code 0 does not override drying. The main controller, not Digispark, handles these states.
- The owner observed a single separation notification on entry to the state; repeated 127 frames and the scheduled pause/resumption did not generate additional notifications. A new detached event after returning to code 60 has not been tested in this third sequence.
- Code 60 automatically restores normal operation after detached state. No power cycle or manual restart was reported.
- Silence for two minutes preserves the last detached state, just as the first experiment preserved the last normal state. Silence is not a safe stop or an unknown-level command.
- Mi Home displayed 105% throughout, including after reopening the device page. Sustained transmission and the two-minute pause did not reproduce the remembered dash.

## Protocol decision and remaining work

Use codes 0–120 for level, 125 for overflow, and 127 for detached state in the proposed future firmware. These are tested outgoing UART values, not proof of the complete original sensor protocol. Retain the main controller's native air-drying behavior.

The missing-level display in Mi Home remains an open presentation/protocol question. Inspecting the actual plugin or raw MIoT values is more informative than blindly changing unidentified UART fields. The original controller's UART traffic has not been captured. A remembered dash may be a separate state or a frontend presentation of unavailable data; neither is established.

Physical detachment detection, actual sensor calibration, input protection, and fail-safe behavior remain unverified. Keep firmware changes for sensor classification separate from the protocol emulator. Do not remove the powered upper block or use fixed-level diagnostic firmware unattended.

CI for this diagnostic firmware: [run 49171197751](https://github.com/Upitep/xiaomi-humidifier-water-sensor-digispark/actions/runs/49171197751), completed successfully.
