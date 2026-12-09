# door-sensor-exploration

Working notes for designing a battery-powered door sensor. This file is a scratchpad for now and will be split into proper docs later.

## Goal

A small door sensor that reports whether a door is open or closed, makes that state available on the LAN with low latency, is fully observable, and runs for a very long time on a coin cell.

## What we know

- **Sensing:** a standard magnet and reed switch, the same kind used in commercial alarm and smart home sensors.
- **Output:** a binary open/closed state, available on the LAN.
- **Battery life:** at least 1 year. Longer is better, and we're willing to let that drive the other design decisions.
- **Power source: coin cell.** The sensor must be small. That rules out AA and CR123A sizes. Which coin cell is deferred until we've measured power use on a prototype. Prototypes run from a bench supply or power profiler.
- **Firmware updates are wired only** (e.g. USB). The sensor never needs to receive anything over the air.
- **Health reporting is hourly.** A full health report once an hour, including battery voltage, so a battery running down is seen weeks ahead rather than discovered when the sensor dies.
- **Hub or gateway is fine.** The sensor doesn't need to join the LAN directly, so low-power radios (Zigbee, Thread, BLE, sub-GHz) are on the table.
- **Deployment:** several sensors, house-wide, across multiple floors. Range and mesh networking matter. With Zigbee and Thread, mains-powered devices (plugs, bulbs, the hub) act as mesh routers, so battery sensors only need to reach the nearest one.
- **Home network: eero Pro 7.** eero's recent models include a built-in Thread border router (to be confirmed for this model and how it's set up). That makes Thread the leading candidate, since the hub we need may already be in the house.
- **Hardware approach:** either an off-the-shelf dev board plus parts, or a hacked or reflashed commercial sensor. No custom PCB for now.
- **Usage:** about 10 door openings per day, so about 20 state changes (open plus close).
- **Latency:** low. A state change should reach the LAN quickly.
- **Observability:** full monitoring. We want to know the sensor is alive and healthy, not just its last state. What that means in detail is still to be explored (see below).

### What these choices imply

- **Wi-Fi is out.** A coin cell can't supply the 300 mA or more that Wi-Fi draws at peak, and the cost per event is too high anyway.
- **Door events barely matter for battery life.** At 20 per day they cost almost nothing on Zigbee, Thread, or BLE. Battery life is set by sleep current, heartbeats, and (on Zigbee or Thread) how often the sensor checks in with its parent router for incoming messages.
- **Low latency is cheap in the sensor-to-hub direction.** The reed switch fires an interrupt and the radio sends at once, so delivery typically takes tens of milliseconds. Latency only costs battery in the other direction (hub to sensor), because a sleeping sensor only hears messages when it wakes up and polls.
- **Sleep current is now almost the whole battery budget.** Hourly reports and no over-the-air updates remove the two big transmit costs. What's left is the current drawn while asleep, so that's where design effort goes.
- **Polling the parent router can be very slow.** With nothing to send to the sensor, it only checks in often enough to stay on the network. That can match the hourly report.
- **Hardwired updates need care.** USB-to-serial chips and regulators on dev boards can draw more in sleep than the radio chip itself. The update port should draw nothing from the battery when not plugged in, or be a bare programming header (e.g. SWD).
- **Failures other than the battery take up to a few hours to notice.** With hourly reports, a sensor that drops off the network shows up after 2 to 3 missed reports. Besides hardware failure, the likely causes are network ones: a mesh router unplugged (e.g. a smart plug) or a failed rejoin. The sensor can watch for these itself and rejoin right away.

## What drives battery life

The reed switch itself uses almost no power. Battery life comes down to:

1. **Sleep current.** The device spends more than 99.9% of its time asleep. A 10 µA sleep current alone uses about 88 mAh per year, which is 40% of a CR2032. Getting to 1 to 3 µA matters.
2. **Heartbeats and health reports.** These carry the observability data. Their interval is the main trade-off.
3. **Parent polling (Zigbee and Thread).** A sleeping sensor wakes up now and then to ask its parent router for queued messages. It only needs to poll often if we want to send it commands, configuration, or firmware updates.
4. **Cost per event.** Each state change wakes the radio, sends a message, and goes back to sleep. Negligible at our event rate.
5. **Battery self-discharge.** About 1% per year for lithium coin cells.

### Reed switch wiring trap

If the switch sits closed for most of the day (for example, magnet present and door closed) and current runs through a pull-up resistor while it's closed, that current flows nonstop. Through a 100 kΩ pull-up at 3 V, that's 30 µA, which by itself can outweigh everything else. Ways around it:

- Choose a normally-open or normally-closed switch so that it sits open in the common state.
- Use a very high-value pull-up (1 MΩ or more), keeping noise in mind.
- Turn the pull-up on only briefly to sample the switch, and wake on edge interrupts.

### Radio options (rough, to be checked)

| Radio | Needs a hub or gateway? | Cost per event | Typical sleep | Status |
| --- | --- | --- | --- | --- |
| Zigbee | Yes, a coordinator (e.g. USB stick plus Zigbee2MQTT or ZHA) | Very low | ~1 to 5 µA | Strong candidate. Mesh, mature, and what most commercial coin-cell sensors use. |
| Thread / Matter | Yes, a border router | Very low | ~1 to 5 µA | Strong candidate. Mesh, IPv6 to the LAN, newer ecosystem. |
| BLE | Yes, one or more BLE-to-LAN bridges (e.g. ESP32 or Raspberry Pi) | Very low (broadcast advertisements) | ~1 to 3 µA | Possible. No mesh, so house-wide coverage needs several bridges. Latency depends on how often bridges scan. |
| Sub-GHz (433/868/915 MHz, LoRa) | Yes, a custom gateway | Low, but high-power transmit peaks are hard on a coin cell | ~1 µA | Weak fit. Range we don't need; mostly custom-built. |
| Wi-Fi | No | High | ~5 to 20 µA | Ruled out by the coin cell. |

### Coin cell options

| Battery | Capacity | Size (diameter x thickness) | Notes |
| --- | --- | --- | --- |
| CR2032 | ~220 mAh | 20 x 3.2 mm | Most common; used by most commercial sensors |
| CR2450 | ~600 mAh | 24.5 x 5.0 mm | About 3x the capacity for a slightly bigger case |
| CR2477 | ~1000 mAh | 24.5 x 7.7 mm | About 4.5x the capacity; thicker |

Coin cells have high internal resistance. Transmit bursts make the voltage sag, especially when cold or near end of life. A capacitor of 100 µF or more across the cell smooths that out. Plan on usable capacity being about 80% of the rated figure.

### Back-of-envelope estimate

Zigbee or Thread on a CR2032 (~180 mAh usable). Assumes about 50 µC per transmission including wake-up. These numbers must be confirmed by measurement.

| Item | Assumption | Per year |
| --- | --- | --- |
| Sleep | 2 µA | ~17.5 mAh |
| Door events | 20/day | ~0.1 mAh |
| Health report | hourly | ~0.1 mAh |
| Parent polling | hourly | ~0.1 mAh |
| Self-discharge | ~1%/year | ~2 mAh |
| **Total** | | **~20 mAh, about 9 years** |

At this point sleep current sets the battery life: each extra 1 µA of sleep current costs about 8.8 mAh per year. At 10 µA, the same CR2032 lasts about 2 years. On a CR2450 everything is about 3x longer, though past about 10 years battery shelf life becomes the limit.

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

- [ ] What does "on the LAN" mean in practice? MQTT, HTTP, Home Assistant, Matter, something else? (Deferred for now.) Also where observability data lands: Home Assistant history, Prometheus and Grafana, something else?
- [ ] eero app: is there a Thread section in settings, and does it show the network details (network name, channel, PAN ID, network key) needed to join our own sensor?
- [ ] How many eero units are there, and where (one per floor)? These are the likely Thread routers the sensors attach to.
- [ ] Any other mains-powered Thread or Zigbee devices (smart plugs, bulbs) that could act as mesh routers?
- [ ] Which smart home platform, if any, is in use: Alexa, Apple Home, Google Home, Home Assistant? This bears on Matter versus plain IPv6.
- [ ] Is there a µA-capable power profiler on hand (e.g. Nordic PPK2, Joulescope), or do we need to get one?
- [ ] Latency target in numbers: under 1 second, under 250 ms?
- [ ] Which coin cell: CR2032 for the smallest case, or CR2450 or CR2477 for 3x to 4.5x the battery life? (Deferred until prototype measurements.)
- [ ] Is a few hours acceptable for noticing a sensor that has dropped off the network? If not, the sensor could send an extra report as soon as it rejoins after losing its parent.
- [ ] Indoor only, or also unheated or outdoor spaces? Cold reduces coin cell capacity and worsens voltage sag.
- [ ] Security needs: encryption, authentication, tamper detection?

## To explore

- [ ] Confirm the eero Pro 7's Thread border router: is it enabled, can we get the Thread network credentials (the eero app may show them), and do the eero nodes act as Thread routers around the house?
- [ ] Thread path, two ways to get data onto the LAN:
  - **Matter:** the sensor is a standard Matter contact sensor, read by a Matter controller (Alexa, Apple Home, Google Home, or Home Assistant). Interoperable, but our health data would need custom Matter attributes, and not every controller shows those.
  - **Plain IPv6:** Thread devices have IPv6 addresses, so custom firmware can send UDP or CoAP messages through the border router straight to a server on the LAN. Full control over the health data, and no Matter controller needed. Need to confirm the eero routes this traffic between Thread and the LAN.
- [ ] Zigbee stays as the fallback. It would need its own coordinator (e.g. a USB stick plus Zigbee2MQTT), since any Zigbee radio in the eero is tied to Alexa rather than open to us.
- [ ] Dev board path: compare low-power boards (nRF52840, ESP32-C6, EFR32MG24 based) on real deep-sleep current. Many dev boards waste tens to hundreds of µA on regulators, USB chips, and LEDs, which can matter more than the chip itself.
- [ ] Hack path: survey commercial Zigbee or Thread contact sensors that can be reflashed with open firmware, or used as-is through an open hub (e.g. Zigbee2MQTT). Compare battery type, reported battery life, and what health data they already expose.
- [ ] Measure real per-transmission charge and sleep current on the shortlisted hardware (needs a µA-capable power profiler, e.g. Nordic PPK2 or Joulescope).
- [ ] Reed switch type and wiring that keeps standby current near zero.
- [ ] Define the exact fields in the hourly health report.
- [ ] Check how long Zigbee and Thread let a sleeping sensor go between polls before the parent drops it from the network (the end-device or child timeout), and whether it can be set to an hour or more.
- [ ] How to wire the USB or programming port so it draws nothing from the battery when unplugged.
