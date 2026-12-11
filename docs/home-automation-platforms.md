# Home automation platforms

What on the LAN could consume the door sensor's state and health data. This is background for a deferred decision (see [decisions](decisions.md#deferred)). Nothing here is chosen yet.

The prototype stack (Zigbee coordinator, Zigbee2MQTT, Mosquitto) publishes everything to MQTT, so any option below that reads MQTT can be added later without changing the sensor.

## What we need from it

- **Show open/closed state** with low latency.
- **Keep history** of state and health data (battery voltage, link quality, resets, and so on).
- **Alert** on missed hourly reports, low or falling battery, and weak links.
- **Trigger an on-demand ping** and show the report that comes back.
- **Handle our custom health fields**, not just a standard contact sensor.
- **Run locally**, with no dependence on a cloud service.

## Options

### Full home automation platforms

| Platform | What it is | How it gets our data | Fit |
| --- | --- | --- | --- |
| Home Assistant | Open-source, local-first platform written in Python. Runs on a Raspberry Pi, mini PC, VM, or Docker. Very large integration library and community. | MQTT (Zigbee2MQTT can announce devices to it automatically), or its own built-in Zigbee support (ZHA). Also a Matter and Thread controller. | Strong. Dashboards, history, automations and notifications built in. Custom fields show up as extra sensors. |
| openHAB | Open-source, local platform written in Java. More configuration-driven than Home Assistant. | MQTT, or its own Zigbee binding. | Good. Similar capabilities; smaller community and steeper setup. |
| Domoticz | Lightweight open-source platform written in C++. | MQTT, or a Zigbee2MQTT plugin. | Adequate. Light on resources, but a dated interface and a smaller ecosystem. |
| Hubitat Elevation | Commercial hub with Zigbee and Z-Wave radios built in. Runs locally. | Its own Zigbee radio; custom devices need Groovy drivers. MQTT only through community add-ons. | Weak for us. Replaces our Zigbee stack rather than using it, and custom health data needs custom drivers. |

### Consumer ecosystems

Apple Home, Google Home, Amazon Alexa (which owns the eero's Zigbee radio), and Samsung SmartThings. All can show a contact sensor, mostly through Matter or their own hubs. None is a good fit for our health data: they show standard device types, keep little history, and offer limited alerting on device health. SmartThings and Alexa also lean on the cloud. These may matter later as an extra place to see door state, not as the main consumer.

### Building blocks instead of a platform

| Tool | What it is | Fit |
| --- | --- | --- |
| Zigbee2MQTT web UI | Already in the prototype stack. Shows devices, state, last seen, battery, link quality, and a network map. Can send requests to a device. | Enough for early prototyping. No long-term history or alerting. |
| Node-RED | Visual flow-based programming tool. Reads and writes MQTT. Often used alongside Home Assistant. | Good for custom logic, such as alerting on missed reports or scheduling pings. Not a dashboard or history store on its own. |
| InfluxDB or Prometheus, plus Grafana | Time-series database plus dashboards and alerting. Data comes from MQTT through a bridge (e.g. Telegraf for InfluxDB, an MQTT exporter for Prometheus). | Strongest fit for observability: long-term history, trends (battery decline, link quality), and flexible alerts. No home automation features. |

## Likely shapes

These are the combinations that seem to fit, for when the decision comes up:

1. **Zigbee2MQTT web UI only.** Simplest. Fine while one sensor is on the bench.
2. **Home Assistant on MQTT.** One place for state, history, dashboards and alerts, and room to grow into other home automation.
3. **Grafana stack on MQTT.** Best observability, no home automation. Suits a project focused on monitoring the sensors themselves.
4. **Home Assistant plus Grafana stack**, both reading the same broker. Home Assistant for day-to-day use, Grafana for deep health monitoring.

## Open questions

- [ ] Beyond this sensor, do you want home automation (automations, other devices), or just monitoring of these sensors?
- [ ] Where should alerts go (phone notification, email, something else)?
- [ ] How long should health history be kept?
