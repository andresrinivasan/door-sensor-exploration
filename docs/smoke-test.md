# Zigbee smoke test

The first hands-on test: two TinyC6 boards talking over Zigbee, with one board pinging the other.

## Plan

Decided 2026-12-21: before building the prototype stack, run a Zigbee smoke test between the two [TinyC6 boards](../README.md#boards-on-hand), with one board pinging the other. No Zigbee2MQTT or external coordinator is needed: one board forms the network as coordinator and the other joins it.

Proposed stages (not yet agreed):

1. **Always on.** Flash Espressif's paired examples from `esp-zigbee-sdk` (v2.x, in `examples/home_automation_devices/`, ESP-IDF 5.2 or later). Pressing the button on one board toggles the LED on the other. This proves the toolchain, flashing, network formation and binding. Details in [Stage 1 details](#stage-1-details).
2. **Ping with timing.** The coordinator sends a ZCL Read Attributes request to the other board's Basic cluster on a timer and logs the round-trip time and LQI.
3. **Sleepy end device.** Rebuild the target as a sleepy end device (based on the SDK's light-sleep example) and set its poll interval. Ping latency should rise to roughly one poll interval. This exercises the [on-demand ping](waking-a-sleeping-sensor.md) mechanism directly. Log on the coordinator side, because the ESP32-C6's USB Serial/JTAG link drops when the chip goes into light sleep.

## Toolchain

Decided 2026-12-21, installed and working on the user's Mac (Apple Silicon):

- **ESP-IDF v5.5.6** at `~/repos/esp-idf`. This is the version `esp-zigbee-sdk` recommends. Submodules were fetched with `--depth 1`, because `esp32-wifi-lib`'s full history runs to gigabytes.
- **esp-zigbee-sdk** at `~/repos/esp-zigbee-sdk`.
- **Compiler tools** (RISC-V GCC, GDB, OpenOCD, ROM ELFs) in `~/lib/espressif`, installed with `tools/idf_tools.py install --targets=esp32c6`.
- **Python:** a uv venv at `~/lib/espressif/python_env/idf5.5_py3.13_env`, using uv-managed Python 3.13. Packages come from `tools/requirements/requirements.core.txt`, constrained by Espressif's `espidf.constraints.v5.5.txt`, from PyPI only. Adding Espressif's own index (`dl.espressif.com/pypi`) breaks uv's resolution, because uv takes each package from the first index that has it, and Espressif's index only has older `esptool` versions. ESP-IDF's `install.sh` isn't used for Python, because it builds its own pip venv. Python 3.15 may be revisited later.
- **Host tools** from Homebrew: cmake, ninja, dfu-util, ccache.

Every shell that builds or flashes starts with:

```bash
export IDF_TOOLS_PATH=~/lib/espressif IDF_PYTHON_ENV_PATH=~/lib/espressif/python_env/idf5.5_py3.13_env && . ~/repos/esp-idf/export.sh
```

Boards, checked with `esptool.py chip_id`:

| Board | Role | Chip | Base MAC (also its USB serial number) |
| --- | --- | --- | --- |
| A | `on_off_light`, coordinator | ESP32-C6 (QFN40) rev v0.2 | `90:64:9b:8f:18:c8` |
| B | `on_off_switch`, end device, reed switch | not checked yet | |

Progress:

- 2026-12-21: board A flashed with [firmware/board-a-light](../firmware/board-a-light/), the stock `on_off_light` example plus the TinyC6 changes above. After a reset it boots cleanly, rejoins its own stored network (PAN ID `0xafa5`) and logs `Network(0xafa5) is open for 180 seconds`. The bootloader warns that the image header says 2 MB of flash while the chip has 8 MB. That's harmless for now, and setting `CONFIG_ESPTOOLPY_FLASHSIZE_8MB=y` fixes it.

## Stage 1 details

Checked against `esp-zigbee-sdk` on 2026-12-21.

| Board | Example | Zigbee role | What it does |
| --- | --- | --- | --- |
| A | `on_off_light` | Coordinator | Forms the network, keeps it open for joining for 180 s, and switches its RGB LED when it gets On/Off commands. |
| B | `on_off_switch` | End device (`CONFIG_ZB_ZED=y`, sleep disabled) | Joins, finds the light by its On/Off cluster, binds to it, and sends Toggle when BOOT is pressed. The coordinator answers each Toggle with a ZCL Default Response, so this is already a round trip. |

The example README calls the switch a router, but its `sdkconfig.defaults` builds it as an end device.

TinyC6 changes (pins from the [Arduino variant](https://github.com/espressif/arduino-esp32/blob/master/variants/um_tinyc6/pins_arduino.h)):

- **Light LED:** the example drives a WS2812 on GPIO 8 (`CONFIG_GPIO_LED_ON_DEVKIT`). The TinyC6's RGB data pin is GPIO 23, so set that in `menuconfig`. Its power is switched by GPIO 22 (`RGB_PWR`), which the example never touches, so add a few lines to drive GPIO 22 high before `light_driver_init()`. Without that, the LED probably stays dark even though everything else works.
- **Switch button:** the example uses GPIO 9 (`CONFIG_GPIO_BOOT_ON_DEVKIT`), which is the ESP32-C6's BOOT strapping pin, so the TinyC6's BOOT button should work as is.

Procedure, per board: `idf.py set-target esp32c6`, `idf.py -p PORT erase-flash` (clears stored Zigbee network data), then `idf.py -p PORT flash monitor`. Flash the light first, then the switch within 180 s. If the window closes, reset the light. On macOS the boards show up as `/dev/cu.usbmodem*`, so plug them in one at a time to tell the ports apart.

Pass: the switch logs `Bound HA light device successfully`. Each BOOT press logs `Sent ZCL On/Off Toggle request` followed by `Received ZCL Default Response with status(0x00)`, and the light logs `Set On/Off: 1` or `0`. The log timestamps give a rough round-trip time (about 70 to 80 ms in Espressif's sample output).

## Reed switch

Decided 2026-12-21: the user's 2-wire magnetic reed switch goes on **board B** (the `on_off_switch` board, which plays the sensor). A magnet pass sends a Zigbee command, and board A logs it and switches its LED.

Wiring: one lead to **GPIO 2** (silkscreen `2`, also `A1`), the other to **GND**. A reed switch has no polarity. No resistor is needed, because the switch driver turns on the chip's internal pull-up. The pin reads low while the switch is closed.

Why GPIO 2:

- It's not a strapping pin. GPIO 9 (BOOT) would work electrically, but a magnet sitting on the switch at reset would put the board into download mode. The ESP32-C6's other strapping pins are 4, 5, 8 and 15.
- The TinyC6 doesn't use it for anything else. On board, 4 is battery sense, 10 is USB power detect, 12 and 13 are USB, and 22 and 23 are the RGB LED.
- It's a low-power (LP) GPIO, so it can wake the chip from deep sleep later on.
- 0 and 1 are avoided because they double as the 32 kHz crystal pins.

Firmware: set `CONFIG_GPIO_BOOT_ON_DEVKIT=2` in board B's `menuconfig`. After that the BOOT button no longer sends commands. This assumes a normally-open switch, which closes when the magnet is near. If it's normally closed, everything below happens when the magnet moves away instead.

Driver behaviour to know (checked in `examples/utils/switch_driver`): the interrupt is level-triggered and only re-armed 200 ms after each event. While the switch stays closed, it sends a Toggle every 200 ms or so. So a quick magnet pass gives one toggle, but holding the magnet there makes the LED flicker. Fine for a first test. Decided 2026-12-21: the first run keeps this stock Toggle behaviour. Later, the firmware will send On when the switch closes and Off when it opens, which maps directly onto door closed and open.

