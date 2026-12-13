# UART level-code scan — CJXJSQ04ZM

Owner report from the second bench experiment, firmware commit 68849b1e8dd3df28f518cc38f2aa3b73ee426be6. The original 43-byte UART frame was used; only byte 11 and the XOR checksum were changed. Each candidate ran for 40 seconds, followed by 20 seconds of code 60. The results below are owner observations, not a capture of original controller traffic.

| Time | Code (decimal) | Hex | App water level | Fan | Reported status / sound |
| --- | ---: | --- | ---: | --- | --- |
| 00:00 | 60 | 3C | 50% | Running | |
| 01:00 | 0 | 00 | 0% | Stopped | Недостаточный объем воды |
| 02:00 | 255 | FF | 212% | Stopped | Водяной бачок отделен от вентилятора |
| 03:00 | 254 | FE | 211% | Stopped | Водяной бачок отделен от вентилятора |
| 04:00 | 253 | FD | 210% | Stopped | Водяной бачок отделен от вентилятора |
| 05:00 | 127 | 7F | 105% | Stopped | Водяной бачок отделен от вентилятора |
| 06:00 | 128 | 80 | 106% | Stopped | Водяной бачок отделен от вентилятора |
| 07:00 | 153 | 99 | 127% | Stopped | Водяной бачок отделен от вентилятора |
| 08:00 | 120 | 78 | 100% | Running | Водяной бачок отделен от вентилятора |
| 09:00 | 121 | 79 | 100% | Running | No change |
| 10:00 | 122 | 7A | 101% | Running | |
| 11:00 | 123 | 7B | 102% | Running | |
| 12:00 | 124 | 7C | 103% | Running | |
| 13:00 | 125 | 7D | 104% | Running | Audible warning |
| 14:00 | 126 | 7E | 105% | Running | Audible warning |

## Interpretation

- Byte 11 alone can induce the distinct stock tank-separated indication and stop the fan on the tested CJXJSQ04ZM. Codes 127, 128, 153, 253, 254, and 255 all produced that response. The smallest tested code producing it was 127; adjacent code 126 produced overfill sound while the fan continued running. A threshold of >=127 is strongly suggested, not established for every byte value.
- All reported percentages match integer truncation of code * 100 / 120. Codes 126 and 127 both display 105% in the app but cause different control behavior. Therefore the percentage shown in the app is not sufficient to classify the condition.
- Proposed emission policy: normal level 0–120, overfill 125 (126 also works), tank separated 127. 127 is a convenient tested candidate with the lowest observed over-range percentage, not a claim that the factory controller sends precisely 127. Reserve 121–124 and other codes for now. Do not silently clamp the separation code to 120.
- The separation message was still reported at code 120 while the fan was running. This could be a delayed/sticky notification or status propagation; exact message-clear timing is not known. Separate active status from notification history in future testing. Individual recovery intervals were not separately reported. The actual drying toggle during this second run was not explicitly reported; the zero-code fan stop does not establish behavior with drying enabled. Do not claim that 127 overrides drying until confirmed.
- Existing stock drying behavior is intentional and should remain under the main controller's control. The first bench experiment established that silence for two minutes is not a stop command.
- No physical separation or sensor measurements are established by this protocol test. The next design problem is reliable distinction between detached electrodes, attached empty tank, partially filled tank, overflow and electrical faults. A single timeout must not be blindly equated with detachment. Preserve independent sensor classification and protocol encoding. Test real signatures and safe recovery before activating a detachment classifier in production.
- No need to brute-force unknown packet bytes to obtain the observed tank-separated state. This does not establish other functions of connector pins 4/5 or the original 48-byte frames.
- Candidate firmware remains unqualified for unattended operation or powered tank removal. Keep the assembly enclosed, follow the manufacturer's power-off instruction for removal/filling/cleaning, and resolve input protection independently of this protocol finding.
