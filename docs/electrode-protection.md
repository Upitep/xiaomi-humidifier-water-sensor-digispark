# Electrode protection and tank removal

## Use case and evidence

The owner previously lifted the powered upper assembly, washed/refilled the lower tank, then replaced it. The original controller reported upper-unit separation and stopped the fan, resuming after reassembly. The repaired unit has not yet been tested for these behaviors. It is not established whether the original separation indication is encoded by the sensor UART or handled by an independent mechanism. Do not invent a protocol field or claim that zero water level reproduces this indication.

- [Upstream author's repair report (2025-08-10)](https://mwitkow.me/posts/2025-08-10-repairing-smartmi-humidifier-water-sensor-issues/) associates powered removal of the upper unit with sensor failures; not a controlled root-cause analysis.
- [Microchip capacitive sensing ESD guidance](https://onlinedocs.microchip.com/oxy/GUID-A518B1F1-10E8-4226-B503-D32F3BD7FD4C-en-US-1/GUID-85C409F7-2A32-4A0F-93B7-4E5C9648FC8E.html) recommends series resistance and provision for a low-capacitance TVS.
- [CapacitiveSensor source](https://github.com/PaulStoffregen/CapacitiveSensor/blob/master/CapacitiveSensor.cpp): SenseOneCycle briefly drives the receive pin low and high, not merely high-impedance input. The original 1 MOhm resistor between P0 and P2 does not limit current between P2 and the electrode.

## Hardware candidate, not qualified

```text
P0 --- 1 MOhm ---+--- P2 (Digispark)
                |
                +--- 1 kOhm --- TP electrode (green)
GND -------------------------------- ground electrode
```

Add a provisional 1 kOhm series resistor close to P2, **between the P2/1 MOhm junction and TP**, not in place of the 1 MOhm. If the external electrode is held at GND while P2 drives high, nominal 5 V / 1 kOhm = 5 mA (ignoring other impedances). This provides current limiting but is not a qualified ESD barrier. With 60 nF, the added resistor produces a 60 us RC time constant, potentially affecting the library's 10 us discharge phase and calibration. Measure before final potting; no assumption that the added resistor is transparent. A low-leakage, low-capacitance ESD clamp could be evaluated later, with verified voltage rating and leakage budget. Do not add a generic TVS or large capacitor without testing. The original module's D1 footprint function is not proven.

## Firmware candidate

Require three consecutive raw timeouts before reporting full (125) or saving calibration. First two report 0; any finite reading resets the timeout counter immediately. The normal UART frame is unchanged. The controller does not latch a contact transient in ordinary operation. A persistent timeout still looks like full: neither this change nor the series resistor establishes true dry-run protection. A genuine full tank can take longer to report. Confirm the response experimentally.

## Safe validation

Follow the manufacturer instruction to disconnect power before cleaning/handling. Do not deliberately hot-plug exposed electronics or short electrodes. Test initial attachment, low/empty tank, full tank, and restart/re-attachment with power disconnected, using a fully enclosed and dry upper assembly. Verify the app's separation status using non-invasive observation only if safe operation is established; do not infer a hot-removal guarantee from host simulations. Record sensor raw distributions for detached, empty and filled states in a controlled diagnostic setup without the main board receiving diagnostic text. If distributions overlap, software alone cannot distinguish the states reliably. Before any future powered-removal qualification, establish appropriate input protection and an independent tank-presence mechanism or verified protocol behavior. Until then, unplug before removing the top, and do not leave the modified device unattended.
