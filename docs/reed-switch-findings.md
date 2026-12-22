# Reed switch findings

Results from a first reed switch bench test, and two suggested corrections to the battery estimate. Nothing here changes a decision.

## Bench test (2026-12-21)

- **Setup:** one TinyC6 (Adafruit 6561) with a 2-wire reed switch between GPIO 2 and GND, using the chip's internal pull-up. No radio. The sketch is [reed_test.ino](../experiments/reed_test/reed_test.ino).
- **Result:** it works. The LED is green with no magnet and turns blue when the magnet is close.
- **This switch is normally open:** it closes when the magnet is near.
- **Not measured yet:** the distances at which it closes and opens, contact bounce, and current.

## Suggested correction 1: count the reed switch's current

The [battery estimate](../README.md#back-of-envelope-estimate) has no line for the pull-up current. With a normally-open switch and the magnet on the door, the switch is closed whenever the door is shut, so that current flows nearly all day.

| Case (3 V, 60 s polling, CR2032 with 180 mAh usable) | Added per year | Estimated life |
| --- | --- | --- |
| Current estimate, no reed current | 0 | ~8 years |
| Internal pull-up, 45 kΩ typical (~67 µA) | ~584 mAh | ~3.5 months |
| External 100 kΩ (30 µA) | ~263 mAh | ~7.5 months |
| External 1 MΩ (3 µA) | ~26 mAh | ~3.7 years |
| External 4.7 MΩ (~0.6 µA) | ~5.6 mAh | ~6.4 years |
| External 10 MΩ (0.3 µA) | ~2.6 mAh | ~7 years |

These are calculated, not measured, and assume the door is always shut. The 45 kΩ figure is from the [ESP32-C6 datasheet](https://documentation.espressif.com/esp32-c6_datasheet_en.pdf), Table 5-4.

Two of the fixes under [Reed switch wiring trap](../README.md#reed-switch-wiring-trap) need a change:

- **"1 MΩ or more":** at 1 MΩ the pull-up still draws more than the 2 µA budgeted for the sleeping chip.
- **"Turn the pull-up on only briefly, and wake on edge interrupts":** these don't work together. With the pull-up off, an open switch leaves the pin floating, so there is no reliable edge to wake the chip. Sampling on a timer would work, but adds delay.

**Suggestion:** use a switch that is open while the magnet is near (normally closed, or Form B). A changeover (Form C) switch may also work. The normally-open switch is fine for the smoke test.

**Fallback, if we keep a normally-open switch:** use a large external pull-up, around 4.7 MΩ.

- **Turn the internal pull-up off in firmware.** Left on, it works in parallel with the external resistor and still draws ~67 µA.
- **Higher values pick up noise more easily,** so keep the wires short and consider a small capacitor from the pin to GND.
- **10 MΩ is marginal on the ESP32-C6.** The datasheet allows up to 50 nA of pin leakage, which would drop 0.5 V across 10 MΩ. That leaves about 2.5 V at the pin, against a 2.25 V minimum for a high level on a 3 V supply, and the margin shrinks as the battery sags.

## Suggested correction 2: slow polling may lose pings on Zigbee

[Waking a sleeping sensor](waking-a-sleeping-sensor.md) says the parent holds a message until the sensor's next listening window. On Zigbee, the parent only holds it for a limited time, which depends on the stack and its settings:

- Microchip's stack [keeps or drops a message](https://onlinedocs.microchip.com/oxy/GUID-1DD68C79-8AC2-497D-A1BB-49D92D3FDAB8-en-US-5/GUID-F10F3EE4-47CD-48DA-976F-3178D0854597.html) based on when it expects the next poll.
- One TI user's coordinator was [set to expire messages after 30 seconds](https://e2e.ti.com/support/wireless-connectivity/zigbee-thread-group/zigbee-and-thread/f/zigbee-thread-forum/1080757/cc2652r-coordinator-dropping-inaccessible-devices).

So the 30 s and 60 s rows in the polling table may need repeated pings or a longer hold time. We haven't checked the limit in Espressif's stack or in Zigbee2MQTT coordinators.

**Suggestion:** in stage 3 of the [smoke test](smoke-test.md), raise the poll interval in steps (5, 10, 30, 60 s) and record how many pings are answered.

## Open questions

- [ ] At what distances does the switch close and open?
- [ ] Which normally-closed or changeover reed switch would suit the final sensor?
- [ ] How long do Espressif's Zigbee stack and the chosen coordinator hold a message for a sleeping device?
