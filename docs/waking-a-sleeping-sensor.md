# Waking a sleeping sensor

Why there's no Wake-on-LAN equivalent for a battery-powered Thread or Zigbee sensor, and what we can do instead to answer on-demand pings.

## Why Wake-on-LAN doesn't carry over

Wake-on-LAN works because a computer's network card stays powered and listening while the rest of the machine sleeps. When the "magic packet" arrives, the card wakes the computer.

A radio can't do that cheaply. **Listening costs about as much as transmitting.** A Thread or Zigbee radio draws roughly 5 mA while its receiver is on, depending on the chip. A CR2032 (~220 mAh) with the receiver left on would be flat in about 2 days.

So a sleeping sensor is deaf. Its receiver is off, and nothing can reach it until it turns the receiver back on.

## What low-power protocols do instead: listen on a schedule

Every low-power protocol uses the same workaround. The sensor's parent router holds any message for the sensor until the sensor's next listening window. That buffered message is the closest thing to a magic packet. The protocols differ in how they schedule the window:

| Method | How it works | Ping response time | Cost |
| --- | --- | --- | --- |
| Polling (Zigbee and Thread) | The sensor wakes on a timer and asks its parent "anything for me?" | Up to one poll interval | Each poll is a short transmit plus a short listen |
| Thread CSL (Coordinated Sampled Listening, Thread 1.2 and later) | The sensor and its parent agree on a schedule. The sensor turns its receiver on very briefly at each scheduled moment, and the parent sends exactly then. | Up to one CSL period, often configured around 0.5 to 1 s | No transmit needed to check for messages, and each listen is very short |
| BLE | The sensor listens briefly at a fixed connection interval, or just after it advertises | Up to one interval | Similar trade-off to polling |

CSL is the nearest equivalent to Wake-on-LAN. Both the sensor (CSL receiver) and its parent router (CSL transmitter) must support it.

## Dedicated wake-up receivers

True wake-up radios do exist. A wake-up receiver is a separate, very simple radio that draws microwatts and listens only for a specific wake pattern, then powers up the main radio. Examples include low-frequency wake-up receiver chips with a range of a few metres, and Wi-Fi's 802.11ba wake-up radio standard.

None are part of Thread or Zigbee, and none fit a dev-board or hacked-sensor build, so we're not pursuing them.

## What this means for the door sensor

- On-demand pings always have a worst-case response time, set by the polling interval or CSL period.
- That response time is paid for in battery. See the polling table in the [README](../README.md#back-of-envelope-estimate).
- If both the eero and the sensor hardware support CSL, we can get responses of about a second for much less battery than polling every second.
- CSL support status:
  - **eero Pro 7 (parent):** a Thread 1.3 router. eero doesn't document CSL, but OpenThread enables the CSL transmitter by default for Thread 1.2 and later, so support is likely. Needs testing.
  - **ESP32-C6 and ESP32-H2 (sensor):** ESP-IDF has a CSL receiver option (`CONFIG_OPENTHREAD_CSL_ENABLE`), but there's no example and little sign of use. Fine for prototyping. Their sleep current is a factor for final hardware (see [ESP32 findings](../README.md#esp32-findings)).
