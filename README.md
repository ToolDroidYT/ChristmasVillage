# Christmas Village

Arduino Uno firmware for a light-controlled miniature Christmas village. In the dark, the house lights turn on, the gazebo and tree run LED patterns, a passive buzzer plays four Christmas melodies, and a 16×2 I2C LCD shows an animated greeting. In daylight, the LEDs and LCD turn off and the music pauses. The servo module exists in the repository but is currently disabled in `src/main.cpp`.

## Hardware and wiring

The target is an **Arduino Uno (ATmega328P, 5 V logic)**. The firmware uses 11 direct GPIO LED channels; it does not use a shift register. See [the complete pin map and wiring notes](docs/WIRING.md) before connecting power. A wiring diagram will be added later; the pin map is the current reference.

| Part                        | Uno pins                  |
| --------------------------- | ------------------------- |
| House LED channels          | D12, D11                  |
| Gazebo LED channels         | D10, D7, D6, D5           |
| Christmas tree LED channels | D4, D3, D2, A1, A2        |
| Passive buzzer              | D8                        |
| LDR voltage divider         | A0                        |
| 16×2 I2C LCD                | A4/SDA, A5/SCL            |
| Servo                       | D9 reserved; **disabled** |

Use a series resistor for **each LED**, including LEDs that share a GPIO channel. Check both the current per pin and the Uno's total current against the actual LED and resistor choices. Never connect an LED directly across a GPIO pin and GND. All modules must share GND.

## Build and upload

1. Install [PlatformIO Core](https://docs.platformio.org/en/latest/core/installation/index.html) (`pio`) and connect an Uno by USB.
2. From the repository root, run `pio run -e uno` to build.
3. Run `pio run -e uno -t upload` to upload. If no port is detected, check `pio device list` and your board's USB driver/permissions.
4. Run `pio device monitor -b 9600` to see the startup I2C scan and selected LCD address. Close the monitor before another program uses the serial port.

The optional `pnpm` scripts in `package.json` wrap these commands; there are no JavaScript dependencies and `pnpm install` is unnecessary. `pnpm flash` uploads and then opens a blocking monitor. The build configuration and library versions are in [`platformio.ini`](platformio.ini).

## What to expect

The A0 light reading is sampled every 50 ms. With the documented divider orientation, a reading at or below **450** enters night mode; a reading at or above **550** returns to day mode. The gap between thresholds prevents rapid switching near the boundary. On either change, the 11 LED channels flicker on or off in sequence for about 2.7 seconds. At night, house channels stay on; the gazebo cycles through steady, chase, alternating, and random-pair patterns, while the tree cycles through steady, blink, spiral, and random patterns. The buzzer pauses in daylight and resumes its place in the melody queue at night.

The LCD scans the I2C bus on startup, preferring an address in `0x20`–`0x27`. At night it lights up and displays an animated `X-Mas` face over `Hamster Village!`; during the day it clears both lines and turns off the backlight. The scan and selected address are printed at 9600 baud. If no I2C device responds, the firmware reports that and continues without the LCD.

## Repository guide

| Path                                                            | Purpose                                                     |
| --------------------------------------------------------------- | ----------------------------------------------------------- |
| `src/main.cpp`                                                  | Setup and nonblocking update loop                           |
| `src/light_sensor/`, `src/leds/`, `src/buzzer/`, `src/display/` | Active firmware modules                                     |
| `src/servo/`                                                    | Servo implementation, currently disabled in the entry point |
| `include/`                                                      | Module interfaces and generated melody data                 |
| `assets/christmas-midi/`                                        | Source MIDI files and attribution links                     |
| `tools/`                                                        | MIDI/TTML conversion utilities                              |
| `docs/WIRING.md`                                                | Full pin map, connection details, and electrical checks     |

The generated `include/buzzer/christmas_melodies.h` is built from the MIDI files with `python3 tools/build_christmas_melodies.py`. See [the melody README](assets/christmas-midi/README.md) for the source order and regeneration steps. The TTML tools are optional utilities; the active firmware does not display lyrics.

## Troubleshooting

| Symptom        | Check                                                                                        |
| -------------- | -------------------------------------------------------------------------------------------- |
| No night mode  | A0 divider orientation, shared GND, and actual A0 reading relative to the 450/550 thresholds |
| LEDs stay off  | Darkness at the LDR, LED polarity, each branch's resistor, and the documented GPIO map       |
| No LCD display | 5 V/GND, A4/A5, I2C addresses in the 9600-baud monitor, and LCD contrast                     |
| No music       | A **passive** buzzer on D8 and GND; music runs only in night mode                            |
| Upload fails   | Correct Uno/USB port, USB driver/permissions, and any open serial monitor                    |

There is no automated test suite. `pio run -e uno` verifies the firmware build; behavior and electrical loading still need checking on the assembled hardware. `pio test -e uno` is not a validation step for this repository because it has no test firmware and may attempt to upload to a connected board.

## License and release notes

The project's original code and documentation are licensed under [MIT](LICENSE), copyright 2026 ToolDroidYT. The bundled MIDI files and melody note data generated from them have separate provenance and are **not covered by the project MIT license**. Confirm their redistribution terms before publishing the repository; see [their source list](assets/christmas-midi/README.md). The pending wiring diagram should be checked against [the pin map](docs/WIRING.md) before adding it.
