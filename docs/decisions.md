# Decisions

Everything we've settled, so we don't revisit it. Newest entries at the bottom of each section. When a decision changes, mark the old entry as superseded and link to the new one rather than deleting it.

## Decided

| Date | Decision | Why | Details |
| --- | --- | --- | --- |
| 2026-12-09 | Sense the door with a standard magnet and reed switch. | Proven, cheap, draws almost no power. | [README](../README.md#what-we-know) |
| 2026-12-09 | Battery life of at least 1 year; longer is better, and battery life may drive other choices. | Core goal. | [README](../README.md#what-drives-battery-life) |
| 2026-12-09 | A hub or gateway between the sensor and the LAN is acceptable. | Opens up low-power radios (Thread, Zigbee, BLE). | [Radio options](radio-options.md) |
| 2026-12-09 | Several sensors, house-wide, across floors. Mesh networking matters. | Deployment target. | [Radio options](radio-options.md#why-mesh-matters) |
| 2026-12-09 | Hardware: an off-the-shelf dev board plus parts, or a hacked or reflashed commercial sensor. No custom PCB for now. | Faster to iterate. | [README](../README.md#to-explore) |
| 2026-12-09 | Power from a coin cell. | The sensor must be small. | [Battery options](battery-options.md) |
| 2026-12-09 | Wi-Fi ruled out. | A coin cell can't supply Wi-Fi's peak current, and the cost per event is too high. | [Radio options](radio-options.md#comparison-rough-to-be-checked) |
| 2026-12-09 | Full health report once an hour, including battery voltage under load. No fast heartbeat. | Battery trend warns of a dying battery well ahead; network and hardware failures show up after 2 to 3 missed reports. | [README](../README.md#observability-to-explore) |
| 2026-12-09 | Firmware updates are wired only (e.g. USB). | Avoids over-the-air update cost and complexity. | [README](../README.md#what-we-know) |
| 2026-12-09 | ~~Thread is the leading candidate radio, with Zigbee as the fallback.~~ **Recorded in error (corrected 2026-12-11):** this was an inference, never decided. Thread versus Zigbee is an open question. | | [Radio options](radio-options.md#thread-or-zigbee) |
| 2026-12-10 | Sensors answer on-demand pings with a full health report, in addition to the hourly report. | Observability. Costs battery through polling, or through CSL if available. | [Waking a sleeping sensor](waking-a-sleeping-sensor.md) |
| 2026-12-10 | No Wake-on-LAN equivalent exists for Thread or Zigbee; dedicated wake-up receivers are not pursued. | Listening costs about as much as transmitting; wake-up receivers don't fit our hardware approach. Confirmed by the user on 2026-12-11. | [Waking a sleeping sensor](waking-a-sleeping-sensor.md) |
| 2026-12-11 | ESP32-C6 and ESP32-H2 boards are acceptable for prototyping. Final hardware is chosen later. | We're prototyping firmware, protocol, CSL and observability. Sleep current only matters for final hardware. | [README](../README.md#esp32-findings) |
| 2026-12-11 | Prototype on Zigbee. Whether the final sensor uses Thread or Zigbee is still open. | User's choice. Zigbee is mature for coin-cell contact sensors, suits the hack path, and avoids depending on unconfirmed eero features (CSL, credential access). | [Radio options](radio-options.md#thread-or-zigbee) |
| 2026-12-11 | Prototype stack: a Zigbee USB coordinator, Zigbee2MQTT, and a Mosquitto MQTT broker. No Home Assistant for now. | Standalone, exposes device health (last seen, battery, link quality) out of the box, and MQTT keeps the deferred "what consumes the data" decision open. Home Assistant can subscribe to the same broker later. | [Radio options](radio-options.md#prototype-stack) |
| 2026-12-11 | Run Zigbee2MQTT and Mosquitto in Docker. The host is most likely macOS. | User's choice. | [Radio options](radio-options.md#prototype-stack) |
| 2026-12-21 | First step: a Zigbee smoke test between the two TinyC6 boards, with one board pinging the other. | User's choice. A first end-to-end Zigbee test that needs no extra hardware. | [Zigbee smoke test](smoke-test.md) |
| 2026-12-21 | Include a 2-wire reed switch in the smoke test, wired to board B (the switch board). | User's choice. Exercises the real sensing part end to end: a magnet pass shows up on board A. | [Zigbee smoke test](smoke-test.md#reed-switch) |
| 2026-12-21 | First smoke-test run keeps the example's stock Toggle behaviour for the reed switch. Sending On on close and Off on open comes later. | User's choice. Least code for the first run. | [Zigbee smoke test](smoke-test.md#reed-switch) |
| 2026-12-21 | Firmware toolchain: ESP-IDF v5.5.6 cloned in `~/repos`, compiler tools in `~/lib/espressif`, and ESP-IDF's Python packages in a uv-made Python 3.13 venv (PyPI only, not ESP-IDF's `install.sh`). Python 3.15 may be revisited. | Version the Zigbee SDK recommends; the user's layout for clones and tools; no Python packages outside uv. | [Zigbee smoke test](smoke-test.md#toolchain) |

## Deferred

Things we've chosen not to decide yet. Don't push on these until the trigger is met.

| Date | Topic | Decide when |
| --- | --- | --- |
| 2026-12-09 | What on the LAN consumes the state and health data. Options in [Home automation platforms](home-automation-platforms.md). | The user brings it back up. |
| 2026-12-09 | Which coin cell (CR2032, CR2450, CR2477). | We have power measurements from a prototype. |
| 2026-12-11 | Final hardware (chip and board). | Prototyping is done and sleep current has been measured. |
