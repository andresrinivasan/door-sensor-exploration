# door-sensor-exploration

Working notes for designing a battery-powered door sensor. This file is a scratchpad for now and will be split into proper docs later. Everything settled so far is in the [decision log](docs/decisions.md).

## Goal

A small door sensor that reports whether a door is open or closed, makes that state available on the LAN with low latency, is fully observable, and runs for a very long time on a coin cell.

## What we know

- **Sensing:** a standard magnet and reed switch, the same kind used in commercial alarm and smart home sensors.
- **Output:** a binary open/closed state, available on the LAN.
- **Battery life:** at least 1 year. Longer is better, and we're willing to let that drive the other design decisions.
- **Power source: coin cell.** The sensor must be small. That rules out AA and CR123A sizes. Which coin cell is deferred until we've measured power use on a prototype. See [Battery options](docs/battery-options.md).
- **Firmware updates are wired only** (e.g. USB). Over the air, the sensor only has to receive small requests such as a ping.
- **On-demand health reports.** Besides the hourly report, we can ping a sensor at any time and get a full report back.
- **Health reporting is hourly.** A full health report once an hour, including battery voltage, so a battery running down is seen weeks ahead rather than discovered when the sensor dies.
- **Hub or gateway is fine.** The sensor doesn't need to join the LAN directly, so low-power radios (Zigbee, Thread, BLE, sub-GHz) are on the table. See [Radio options](docs/radio-options.md).
- **Deployment:** several sensors, house-wide, across multiple floors. Range and mesh networking matter. With Zigbee and Thread, mains-powered devices (plugs, bulbs, the hub) act as mesh routers, so battery sensors only need to reach the nearest one.
- **Home network: eero Pro 7,** a Thread 1.3 border router. eero units also act as Thread routers. Thread and Zigbee are both live options. See [Radio options](docs/radio-options.md).
- **Hardware approach:** either an off-the-shelf dev board plus parts, or a hacked or reflashed commercial sensor. No custom PCB for now.
- **Usage:** about 10 door openings per day, so about 20 state changes (open plus close).
- **Latency:** low. A state change should reach the LAN quickly.
- **Observability:** full monitoring. We want to know the sensor is alive and healthy, not just its last state. What that means in detail is still to be explored (see below).

### What these choices imply

- **Wi-Fi is out.** A coin cell can't supply its peak current (see [Radio options](docs/radio-options.md)).
- **Door events barely matter for battery life.** At 20 per day they cost almost nothing on Zigbee, Thread, or BLE. Battery life is set by sleep current, heartbeats, and (on Zigbee or Thread) how often the sensor checks in with its parent router for incoming messages.
- **Low latency is cheap in the sensor-to-hub direction.** The reed switch fires an interrupt and the radio sends at once, so delivery typically takes tens of milliseconds. Latency only costs battery in the other direction (hub to sensor), because a sleeping sensor only hears messages when it wakes up and polls.
- **Sleep current is now almost the whole battery budget.** Hourly reports and no over-the-air updates remove the two big transmit costs. What's left is the current drawn while asleep, so that's where design effort goes.
- **On-demand pings bring back polling cost.** A sleeping sensor can't hear a ping until it next wakes up and asks its parent router for queued messages. The polling interval is the worst-case ping response time, and polling more often costs battery (see the polling table below). This is now the second biggest battery lever after sleep current.
- **Hardwired updates need care.** USB-to-serial chips and regulators on dev boards can draw more in sleep than the radio chip itself. The update port should draw nothing from the battery when not plugged in, or be a bare programming header (e.g. SWD).
- **Failures other than the battery take up to a few hours to notice.** With hourly reports, a sensor that drops off the network shows up after 2 to 3 missed reports. Besides hardware failure, the likely causes are network ones: a mesh router unplugged (e.g. a smart plug) or a failed rejoin. The sensor can watch for these itself and rejoin right away.

## What drives battery life

The reed switch itself uses almost no power. Battery life comes down to:

1. **Sleep current.** The device spends more than 99.9% of its time asleep. A 10 µA sleep current alone uses about 88 mAh per year, which is 40% of a CR2032. Getting to 1 to 3 µA matters.
2. **Heartbeats and health reports.** These carry the observability data. Their interval is the main trade-off.
3. **Parent polling (Zigbee and Thread).** A sleeping sensor wakes up now and then to ask its parent router for queued messages. How often it polls sets how quickly it answers an on-demand ping.
4. **Cost per event.** Each state change wakes the radio, sends a message, and goes back to sleep. Negligible at our event rate.
5. **Battery self-discharge.** About 1% per year for lithium coin cells.

### Reed switch wiring trap

If the switch sits closed for most of the day (for example, magnet present and door closed) and current runs through a pull-up resistor while it's closed, that current flows nonstop. Through a 100 kΩ pull-up at 3 V, that's 30 µA, which by itself can outweigh everything else. Ways around it:

- Choose a normally-open or normally-closed switch so that it sits open in the common state.
- Use a very high-value pull-up (1 MΩ or more), keeping noise in mind.
- Turn the pull-up on only briefly to sample the switch, and wake on edge interrupts.

### Back-of-envelope estimate

Zigbee or Thread on a CR2032 (~180 mAh usable). Assumes about 50 µC per transmission including wake-up. These numbers must be confirmed by measurement.

| Item | Assumption | Per year |
| --- | --- | --- |
| Sleep | 2 µA | ~17.5 mAh |
| Door events | 20/day | ~0.1 mAh |
| Health report | hourly | ~0.1 mAh |
| Parent polling | every 60 s (placeholder, see below) | ~2.9 mAh |
| Self-discharge | ~1%/year | ~2 mAh |
| **Total** | | **~23 mAh, about 8 years** |

On-demand pings make the polling interval a real trade-off, assuming about 20 µC per poll:

| Poll interval (worst-case ping response) | Polling per year | CR2032 life |
| --- | --- | --- |
| 1 s | ~175 mAh | under 1 year |
| 5 s | ~35 mAh | ~3.3 years |
| 10 s | ~17.5 mAh | ~4.8 years |
| 30 s | ~5.8 mAh | ~7 years |
| 60 s | ~2.9 mAh | ~8 years |

Thread 1.2 added CSL (Coordinated Sampled Listening): instead of polling, the sensor listens briefly on a schedule agreed with its parent, so the parent knows exactly when to send. That can give responses within about a second at a much lower cost than 1 s polling, but the parent router (the eero) has to support it. See [Waking a sleeping sensor](docs/waking-a-sleeping-sensor.md) for why there's no Wake-on-LAN equivalent and how the options compare.

Apart from polling, sleep current sets the battery life: each extra 1 µA of sleep current costs about 8.8 mAh per year. At 10 µA, the same CR2032 lasts about 2 years. On a CR2450 everything is about 3x longer, though past about 10 years battery shelf life becomes the limit.

Commercial CR2032 sensors usually quote 1 to 2 years, well short of this estimate. The gap likely comes from higher sleep current, LEDs, high transmit power, frequent polling, and battery drained by repeatedly rejoining the network when a parent router disappears. Each of these is something we can control.

## Observability (to explore)

Goal: at any moment we can tell that each sensor is alive, its state is correct, its battery is fine, and its link is healthy, and we get an alert if any of that stops being true.

Candidate data, from the sensor:

- **State plus a sequence number** in every message, so the hub can spot lost messages. Repeating the current state in every heartbeat means a missed event corrects itself.
- **Battery voltage measured under load** (during transmit). A coin cell's resting voltage stays flat until it's nearly empty, so the voltage under load is the useful early warning.
- **Link health:** RSSI or LQI, which parent router it's using, transmit retries, failed sends, rejoin count.
- **Device health:** uptime, reset count and reason, firmware version, chip temperature.
- **Sensor health:** a running total of state changes (catches events lost in transit), and optionally a tamper switch for case opening.

On the hub or LAN side:

- Last-seen timestamp per sensor, with an alert after N missed heartbeats.
- Battery voltage trend and projected time until replacement.
- Link quality trend, so a weak or flapping link shows up before it fails.

Decided: one full health report per hour carrying all of the above. Battery trend covers the "suddenly dead" case. Network and hardware failures show up after 2 to 3 missed reports.

## Open questions

Radio and network questions are in [Radio options](docs/radio-options.md#open-questions), and battery questions are in [Battery options](docs/battery-options.md#open-questions).

- [ ] What on the LAN consumes the state and health data? (Deferred. Options in [Home automation platforms](docs/home-automation-platforms.md).)
- [ ] Is there a µA-capable power profiler on hand (e.g. Nordic PPK2, Joulescope), or do we need to get one?
- [ ] Latency target in numbers: under 1 second, under 250 ms?
- [ ] How quickly must an on-demand ping be answered: about a second, 10 seconds, a minute? This sets the polling interval.
- [ ] Is a few hours acceptable for noticing a sensor that has dropped off the network? If not, the sensor could send an extra report as soon as it rejoins after losing its parent.
- [ ] Security needs: encryption, authentication, tamper detection?

## To explore

Radio and network items are in [Radio options](docs/radio-options.md#to-explore).

- [ ] Dev board path: compare low-power boards on real sleep current with Thread running. Many dev boards waste tens to hundreds of µA on regulators, USB chips, and LEDs, which can matter more than the chip itself. See [ESP32 findings](#esp32-findings) under Hardware notes. Next candidates are nRF52840 or nRF54 (Nordic) and EFR32MG24 (Silicon Labs) boards, which are expected to sleep at around 1 to 3 µA with radio state kept. Those figures need checking.
- [ ] Hack path: survey commercial Zigbee or Thread contact sensors that can be reflashed with open firmware, or used as-is through an open hub (e.g. Zigbee2MQTT). Compare battery type, reported battery life, and what health data they already expose.
- [ ] Measure real per-transmission charge and sleep current on the shortlisted hardware (needs a µA-capable power profiler, e.g. Nordic PPK2 or Joulescope).
- [ ] Reed switch type and wiring that keeps standby current near zero.
- [ ] Define the exact fields in the hourly health report.
- [ ] How to wire the USB or programming port so it draws nothing from the battery when unplugged.

## Hardware notes

### ESP32 findings

- **Boards Adafruit sells with Thread:** Adafruit ESP32-C6 Feather (5933), Espressif ESP32-C6-DevKitC-1 (5672), UM TinyC6 (6561), Espressif ESP32-H2-DevKitM-1 (5715), and the ESP32-H2-MINI-1 module (5716).
- **CSL is supported in software:** ESP-IDF's OpenThread port has `CONFIG_OPENTHREAD_CSL_ENABLE` (off by default), and the default Thread version is 1.4. But Espressif publishes no CSL sleepy-device example, and no GitHub issues mention anyone using it, so expect to be early adopters.
- **Sleep current is high for a final design.** A Thread sleepy sensor has to use light sleep, which keeps the radio's network state. Deep sleep means rejoining the network on every wake, which costs far more.

| Measurement | Light sleep | Deep sleep | Source |
| --- | --- | --- | --- |
| ESP32-H2 chip (datasheet) | 25 µA | 7 µA | [Datasheet](https://documentation.espressif.com/esp32-h2_datasheet_en.pdf), Table 5-9 |
| ESP32-C6 chip (datasheet) | 35 µA | 7 µA | [Datasheet](https://documentation.espressif.com/esp32-c6_datasheet_en.pdf), Table 5-11 |
| Adafruit ESP32-C6 Feather (measured with PPK2) | 353 µA | 72 µA | [Adafruit guide](https://learn.adafruit.com/adafruit-esp32-c6-feather/low-power-use) |

| UM TinyC6 board (vendor claim, deep sleep only) | not stated | 20 µA rated, "as low as 10 µA" seen by testers | [Adafruit 6561](https://www.adafruit.com/product/6561#technical-details) |

On a CR2032 (~180 mAh usable), 25 µA lasts about 10 months and 353 µA lasts about 3 weeks, before counting any radio activity. This doesn't rule ESP32 out for prototyping, which is the current phase: the firmware, protocol, CSL, and observability work can all be done on an ESP32-C6 or ESP32-H2 board. Sleep current matters when we pick the final hardware, and these figures are the baseline for that comparison.

### Boards on hand

**Two Unexpected Maker TinyC6 boards** (as of 2026-12-21). From the [Adafruit product page](https://www.adafruit.com/product/6561#technical-details):

- ESP32-C6 (160 MHz RISC-V plus a 20 MHz low-power core), 8 MB flash, no PSRAM. 802.15.4 radio, so Zigbee and Thread both work.
- USB-C goes straight to the chip's own USB Serial/JTAG, with no separate USB-to-serial chip. That helps with the [wired-update sleep-current trap](#what-these-choices-imply).
- Onboard antenna plus a u.FL connector, which the vendor says can be switched in code.
- JST PH LiPo connector pads, a LiPo charger, a 700 mA 3.3 V regulator, and a VBAT voltage check. The VBAT check can be used for the battery-under-load reading in the hourly report. The charger is built for LiPo, not coin cells, so on a coin cell we'd power the board through 3V3 and bypass the charger.
- LEDs: a red power LED and an orange charge LED, which the vendor says switch off when there's no 5 V input, plus a 1010 RGB NeoPixel. The NeoPixel's data pin is GPIO 23 and its power is switched by GPIO 22, so firmware can turn it off completely. Battery sense is GPIO 4 and USB power detect (VBUS) is GPIO 10. Pins are from the [Arduino variant file](https://github.com/espressif/arduino-esp32/blob/master/variants/um_tinyc6/pins_arduino.h).
- 17 GPIO, 36.3 × 17.8 × 4.3 mm.

Light-sleep current with Zigbee running isn't published. We'll have to measure it.
