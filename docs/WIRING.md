# Wiring and pin map

This is the connection reference for the current firmware. A wiring diagram is planned; verify it against this table when it is added. Pin assignments come from the active source files. The servo's D9 assignment exists in code but its initialization and updates are commented out in `src/main.cpp`.

The intended assembly has 3 house LEDs, 8 gazebo LEDs, and 15 tree LEDs: **26 LEDs on 11 GPIO channels**. It also needs one resistor per LED branch, an LDR and fixed divider resistor, a passive buzzer, a 16×2 I2C LCD, and a common 5 V/GND reference. LED colors, forward voltages, and exact resistor values are not recorded in this repository.

## Uno connections

| Function         | Uno pin | Connect to                          | Firmware behavior                      |
| ---------------- | ------- | ----------------------------------- | -------------------------------------- |
| House channel 1  | D12     | 2 house LED branches                | Active HIGH                            |
| House channel 2  | D11     | 1 house LED branch                  | Active HIGH                            |
| Gazebo channel 1 | D10     | 2 gazebo LED branches               | Active HIGH                            |
| Gazebo channel 2 | D7      | 2 gazebo LED branches               | Active HIGH                            |
| Gazebo channel 3 | D6      | 2 gazebo LED branches               | Active HIGH                            |
| Gazebo channel 4 | D5      | 2 gazebo LED branches               | Active HIGH                            |
| Tree channel 1   | D4      | 3 tree LED branches                 | Active HIGH                            |
| Tree channel 2   | D3      | 3 tree LED branches                 | Active HIGH                            |
| Tree channel 3   | D2      | 3 tree LED branches                 | Active HIGH                            |
| Tree channel 4   | A1      | 3 tree LED branches                 | Active HIGH; A1 used as digital output |
| Tree channel 5   | A2      | 3 tree LED branches                 | Active HIGH; A2 used as digital output |
| Passive buzzer   | D8      | Buzzer positive; negative to GND    | `tone()` output in darkness            |
| Light sensor     | A0      | Midpoint of LDR/resistor divider    | Analog input                           |
| LCD SDA          | A4/SDA  | LCD SDA                             | I2C data                               |
| LCD SCL          | A5/SCL  | LCD SCL                             | I2C clock                              |
| LCD power        | 5V, GND | LCD VCC, GND                        | 5 V module supply                      |
| Servo (inactive) | D9      | Signal only if enabling servo later | No active output now                   |

House channels are ordered D12 then D11; gazebo channels D10, D7, D6, D5; tree channels D4, D3, D2, A1, A2. The pattern code switches **channels**, so all LEDs on one channel light together. Gazebo alternating mode treats D10/D7 as one pair and D6/D5 as the other. D0/D1 are left for USB serial; D13 is unused by this firmware.

## Connection details

**LED branches:** Each listed LED branch needs its own series resistor. For direct, active-HIGH wiring, connect `Uno output → resistor → LED anode (+) → LED cathode (−) → GND`. A resistor shared by parallel LEDs does not control each LED's current independently. The original project notes mention 220 Ω, 100 Ω, 1 kΩ, and 2 kΩ, but do not tie values to specific LEDs. Choose values using the actual LED forward voltage and desired current. With multiple LEDs on one pin, add their branch currents and check the pin and board limits; use external drivers and a suitable supply if the direct GPIO load is too high. Do not connect several LED branches to a pin just because their count appears in the table.

**Light sensor:** Connect `5V → LDR → A0 → fixed resistor → GND`. The code assumes readings **fall** as the environment gets darker. With the divider reversed, night/day detection will be reversed. The resistor value is not specified in the firmware; select it for the LDR's actual light range, then tune `darkThreshold` and `lightThreshold` in `src/light_sensor/light_sensor.cpp` if needed. The current thresholds are 450 and 550 on the Uno's 0–1023 ADC scale.

**LCD:** Connect its `VCC → 5V`, `GND → GND`, `SDA → A4`, and `SCL → A5`. The firmware scans addresses 1–126 at boot, prefers the first responding address in `0x20`–`0x27`, and otherwise uses the first responding device. If another I2C device is present, check the serial log to confirm the selected address belongs to the LCD. The display is configured as 16 columns by 2 rows; adjust the module's contrast control if the backlight is on but text is invisible.

**Buzzer:** Use a **passive** buzzer or piezo element between D8 and GND. An active buzzer has its own oscillator and will not reproduce the programmed note frequencies. If the buzzer module needs more current than a GPIO can provide, drive it through an appropriate transistor circuit.

**Power and ground:** The Uno, LCD, sensor divider, buzzer, and any external LED supply must share a ground reference. Never feed an external LED supply into an Uno GPIO pin. Disconnect power while changing connections. If a servo is enabled later, verify its power requirements separately; do not assume the Uno 5 V pin can supply it along with all LEDs.

## Bring-up checks

1. Inspect polarity and resistor placement on every LED branch before applying power.
2. Build and upload the firmware, then open a 9600-baud serial monitor. Confirm the expected LCD address is reported.
3. Cover the LDR. After a reading crosses 450, the LED power-up sequence should run, the LCD backlight should turn on, and the buzzer should play.
4. Illuminate the LDR. After a reading crosses 550, the LED power-down sequence should run, the LCD should clear and dim, and the music should pause.
5. If the thresholds do not suit the assembled divider, measure A0 under both lighting conditions and adjust them in the sensor source file.

The LED counts and resistor choices describe the intended assembly, not a measured load. Hardware operation has not been confirmed by a build alone.
