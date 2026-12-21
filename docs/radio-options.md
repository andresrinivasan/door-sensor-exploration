# Radio options

Which radio and network the door sensor uses to get its state and health data onto the LAN. Thread and Zigbee are both live options and are still to be decided. BLE is possible; sub-GHz is a weak fit; Wi-Fi is ruled out.

## Home network

- **The home LAN runs on an eero Pro 7.** Per [eero's Thread article](https://eero.com/support/articles/what-is-thread), the Pro 7 is a **Thread 1.3 border router**, so the hub a Thread sensor needs is already in the house.
- **eero units act as Thread routers**, so they can be parents for sleeping sensors and extend the Thread mesh around the house.
- **Thread credentials:** eero doesn't display the raw Thread network credentials. Instead it syncs them to the phone's (iOS or Android) Thread credential store, where apps can read them with permission. Syncing is on by default (Settings > Advanced networking > Thread).
- **CSL:** eero doesn't document CSL support (see [Waking a sleeping sensor](waking-a-sleeping-sensor.md)). It's likely, because OpenThread (the usual Thread stack) enables the CSL transmitter by default for Thread 1.2 and later, but unconfirmed until we test it.
- **Zigbee:** any Zigbee radio in the eero is tied to Alexa rather than open to us, so Zigbee would need its own coordinator.

## Comparison (rough, to be checked)

| Radio | Needs a hub or gateway? | Cost per event | Typical sleep | Status |
| --- | --- | --- | --- | --- |
| Thread / Matter | Yes, a border router (the eero Pro 7) | Very low | ~1 to 5 µA | Live option. Mesh, IPv6 to the LAN, and the border router is already in the house. |
| Zigbee | Yes, a coordinator (e.g. USB stick plus Zigbee2MQTT or ZHA) | Very low | ~1 to 5 µA | Live option. Mesh, mature, and what most commercial coin-cell sensors use. Needs a coordinator. |
| BLE | Yes, one or more BLE-to-LAN bridges (e.g. ESP32 or Raspberry Pi) | Very low (broadcast advertisements) | ~1 to 3 µA | Possible. No mesh, so house-wide coverage needs several bridges. Latency depends on how often bridges scan. |
| Sub-GHz (433/868/915 MHz, LoRa) | Yes, a custom gateway | Low, but high-power transmit peaks are hard on a coin cell | ~1 µA | Weak fit. Range we don't need; mostly custom-built. |
| Wi-Fi | No | High | ~5 to 20 µA | Ruled out. A coin cell can't supply the 300 mA or more that Wi-Fi draws at peak, and the cost per event is too high anyway. |

## Thread or Zigbee

**Prototyping uses Zigbee** (decided 2026-12-11). The choice for the final sensor is still open.

The case for Thread:

- **The hub is already there.** The eero Pro 7 is a Thread border router, and eero units relay for Thread.
- **Direct to the LAN.** Thread devices have IPv6 addresses, so firmware can send reports straight to a LAN server without a translating coordinator.
- **CSL makes fast pings cheap** (Thread 1.2 and later). Zigbee only has polling.

The case for Zigbee:

- **More mature for this exact device.** Most coin-cell contact sensors sold today are Zigbee, and their battery behaviour is well proven.
- **Better fit for the hack path.** Many cheap Zigbee contact sensors are supported by Zigbee2MQTT, and some can be reflashed.
- **Full control, no eero dependency.** A Zigbee USB coordinator is cheap, and we own the whole network.
- **Thread's advantages are unconfirmed.** eero doesn't document CSL, the Thread credentials have to come off the phone, and CSL on ESP32 has no examples. Any of these could fall through.

## Prototype stack

Decided 2026-12-11:

- **Zigbee coordinator:** a USB stick or network-attached coordinator (e.g. Sonoff ZBDongle, SMLIGHT SLZB-06). Model not yet chosen.
- **Zigbee2MQTT:** runs the Zigbee network and publishes device state and health to MQTT. Its web UI shows devices, last seen, battery, link quality, and a network map. Custom health fields need a Zigbee2MQTT external converter (a small device definition file).
- **Mosquitto:** the MQTT broker.
- **Hosting:** Zigbee2MQTT and Mosquitto run in Docker, most likely on macOS. Docker Desktop on macOS can't pass USB devices into containers, so a USB coordinator plugged into the Mac won't be visible to Zigbee2MQTT. A network-attached coordinator avoids this.
- **No Home Assistant for now.** It can subscribe to the same broker later without changing the sensor.

Sensor firmware on ESP32-C6 or ESP32-H2 boards uses Espressif's Zigbee SDK.

## Smoke test

The first Zigbee test between the two TinyC6 boards is in [Zigbee smoke test](smoke-test.md).

## Why mesh matters

There are several sensors, house-wide, across multiple floors. With Thread and Zigbee, mains-powered devices (eero units, smart plugs, bulbs) act as mesh routers, so each battery sensor only needs to reach the nearest one and can transmit at low power. BLE has no mesh for this use, so it would need a bridge within range of every sensor.

## Thread: two ways to get data onto the LAN

- **Matter:** the sensor is a standard Matter contact sensor, read by a Matter controller (Alexa, Apple Home, Google Home, or Home Assistant). Interoperable, but our health data would need custom Matter attributes, and not every controller shows those.
- **Plain IPv6:** Thread devices have IPv6 addresses, so custom firmware can send UDP or CoAP messages through the border router straight to a server on the LAN. Full control over the health data, and no Matter controller needed. Need to confirm the eero routes this traffic between Thread and the LAN.

## Open questions

- [ ] Thread or Zigbee for the final sensor? Prototyping uses Zigbee. (See [Thread or Zigbee](#thread-or-zigbee).)
- [ ] Is eero credential sync turned on? How do we get those credentials from the phone onto our own sensor firmware (e.g. through a Matter commissioning flow, or an app such as Home Assistant's that can read the phone's Thread credentials)?
- [ ] How many eero units are there, and where (one per floor)? These are the likely Thread routers the sensors attach to.
- [ ] Any other mains-powered Thread or Zigbee devices (smart plugs, bulbs) that could act as mesh routers?
- [ ] Which smart home platform, if any, is in use: Alexa, Apple Home, Google Home, Home Assistant? This bears on Matter versus plain IPv6.

## To explore

- [ ] Test whether the eero Pro 7 actually serves a CSL sensor (no eero documentation says so). Also check whether it appears on the [Thread Group certified products list](https://www.threadgroup.org/What-is-Thread/Certified-Products).
- [ ] Confirm the eero routes plain IPv6 (UDP or CoAP) traffic between the Thread network and the LAN.
- [ ] Check how long Thread and Zigbee let a sleeping sensor go between polls before the parent drops it from the network (the child or end-device timeout), and whether it can be set to an hour or more.
