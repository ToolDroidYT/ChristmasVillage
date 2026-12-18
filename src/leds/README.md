# No-IC LED wiring

The LED groups use Arduino Uno GPIO directly; no 74HC595 is required. All
groups are active HIGH and share GND. Use a series resistor for each LED
branch.

| LED group | GPIO | LEDs |
| --- | --- | ---: |
| House 1 | D12 | 2 |
| House 2 | D11 | 1 |
| Gazebo 1–4 | D10, D7, D6, D5 | 2 each |
| Tree 1–5 | D4, D3, D2, A1, A2 | 3 each |

The light sensor remains on A0, buzzer on D8, LCD SDA/SCL on A4/A5, and the
disabled servo is assigned D9. In daylight the LEDs are off. In darkness the
houses stay on while gazebo groups chase and tree groups alternate.

The supplied wiring notes call for 220 Ω, 100 Ω, 1 kΩ, and 2 kΩ resistors
depending on the LED branch. Confirm each branch and current limits against
the actual LEDs and wiring before powering the circuit.

Firmware is split by LED group: `house.cpp` controls the house lights,
`christmas_tree.cpp` controls tree patterns, and `gazebo.cpp` controls gazebo
patterns. `leds.cpp` coordinates their shared day/night enable state.
