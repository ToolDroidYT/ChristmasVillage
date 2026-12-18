# HamsterVille

**Arduino-Based Interactive Christmas Village**

Final Project Documentation

## 1. Project Title

HamsterVille

## 2. Project Description

HamsterVille is a miniature Christmas village that combines handcrafted architecture, landscaping, and Arduino-controlled electronics. The model features two wooden houses, a gazebo, a central decorated Christmas tree, pathways, artificial plants, miniature presents, and hamster figures.

An Arduino Uno reads ambient light through a light-dependent resistor (LDR). When the surroundings become dark, the system activates decorative LED lighting, plays Christmas melodies through a passive buzzer, and illuminates an I²C LCD with a festive animated greeting. When sufficient light returns, the firmware disables the night-mode outputs.

The village uses independent lighting channels for the houses, gazebo, and Christmas tree. The firmware manages timed patterns and gradual flicker transitions without blocking the main control loop, allowing the sensor, lights, display, and sound to operate together.

## 3. Objectives of the Project

- Design and construct an attractive miniature Christmas village using accessible craft materials and integrated electronics.
- Implement an automatic day-and-night mode using ambient-light detection with an LDR.
- Control multiple LED groups independently to create coordinated, festive lighting effects.
- Provide an interactive experience through Christmas melodies and a 16×2 character LCD greeting.
- Apply Arduino programming, circuit assembly, wiring organization, and functional testing to integrate hardware and software into a working prototype.

**Project scope:** Automatic lighting, sound, and display are implemented in the current firmware. Motorized movement is outside the demonstrated scope because the servo feature is disabled.

## 4. List of Arduino Components and Sensors

The following inventory is reconstructed from the firmware, its wiring notes, and the development photographs.

| **Component**                  | **Quantity / connection**            | **Purpose**                                                                                       |
| ------------------------------ | ------------------------------------ | ------------------------------------------------------------------------------------------------- |
| Arduino Uno R3                 | 1 board                              | Central controller; runs the Arduino C++ firmware.                                                |
| Light-dependent resistor (LDR) | 1, A0                                | Detects changes in ambient light through a voltage divider.                                       |
| Fixed divider resistor         | 1, installed value unconfirmed       | Completes the LDR voltage divider; the diagram shows 10 kΩ as a reference value.                  |
| LEDs                           | 26 intended, on 11 GPIO channels     | Decorative lighting for both houses, gazebo, and tree.                                            |
| Series resistors               | 34 total in supplied wiring diagram  | Limit LED current; diagram specifies 4×100 Ω, 10×220 Ω, 10×1 kΩ, and 10×2 kΩ across 26 LED branches. |
| DFR0063 16 × 2 I²C LCD         | 1, A4/A5                             | Displays an animated festive greeting in night mode.                                              |
| Passive buzzer                 | 1, D8                                | Produces melodies using tone frequencies.                                                         |
| Breadboard and jumper wires    | As required                          | Connect the controller, sensor, and output branches.                                              |
| Power source                   | 9 V battery visible; USB alternative | Supplies the Uno through an appropriate power input.                                              |
| Servo motor (optional)         | D9 reserved                          | Firmware module exists, but initialization and updates are disabled.                              |

### LED group allocation

| **Structure**             | **Arduino pins**             | **LEDs** |
| ------------------------- | ---------------------------- | -------- |
| House channels            | D12 (2), D11 (1)             | 3        |
| Gazebo (4 groups)         | D10, D7, D6, D5 (2 each)     | 8        |
| Christmas tree (5 groups) | D4, D3, D2, A1, A2 (3 each)  | 15       |
| Total                     | 11 independent GPIO channels | 26       |

**Firmware basis:** [LED source and behavior](../../src/leds/README.md) and the [complete wiring notes](../WIRING.md). The design uses direct GPIO control; no 74HC595 is required. The LED counts describe the intended assembly; actual wiring and current draw have not been measured here.

## 5. Circuit Diagram

The pictorial wiring diagram shows the Arduino Uno R3, every LED branch, the light sensor voltage divider, the LCD, passive buzzer, USB power input, and common ground. It reflects the supplied LED wiring: no IC or extra capacitor, with resistor values matched to the reported inventory. Pin labels follow the current Uno firmware. Wire bridges represent crossings without an electrical connection.

![circuit diagram](images/circuit-diagram.png)

_Figure 1. HamsterVille complete pictorial wiring diagram with all active component connections._

[Editable SVG circuit diagram](images/circuit-diagram.svg).

Each parallel LED branch has its own current-limiting resistor in the supplied diagram. It assigns the 34 reported resistors as series chains across 26 branches; verify the physical wiring and summed currents before rebuilding. Arduino specifies 20 mA per I/O pin; also check port and total MCU limits. Use external drivers if necessary.

The Uno operates at 5 V logic. Use USB or the appropriate barrel-jack input for power; never connect a 9 V battery directly to the 5 V rail.

Reference: [Arduino Uno Rev3 technical specifications](https://store.arduino.cc/products/arduino-uno-rev3).

## 6. Explanation of Each Sensor and Its Function

### Light-dependent resistor (LDR)

The LDR is the only active sensor in the current firmware. Its resistance decreases as ambient light increases. Connected to 5 V with a fixed resistor to GND, it forms a voltage divider whose midpoint is read by analog pin A0. A lower reading indicates a darker environment; a higher reading indicates a brighter environment.

The Arduino samples the LDR once during setup and then at most once every 50 ms in the main loop using its 10-bit analog-to-digital converter (0–1023). Two thresholds provide hysteresis, reducing rapid switching near the decision boundary.

| **Raw ADC reading / condition** | **System response**                                                                                                   |
| ------------------------------- | --------------------------------------------------------------------------------------------------------------------- |
| ≤ 450 (dark)                    | LEDs enable with a sequential flicker transition; buzzer plays melodies; LCD backlight and animated greeting turn on. |
| 451–549 (transition band)       | Previous day/night state is retained.                                                                                 |
| ≥ 550 (bright)                  | LEDs switch off progressively; melody pauses; LCD is cleared and its backlight turns off.                             |

### Connected output devices

House LEDs provide steady illumination, while the gazebo and tree cycle through steady, chase or spiral, alternating or blinking, and randomized patterns. The buzzer plays Christmas tunes and the LCD displays “X-Mas” and “Hamster Village!” with an animated face. These are output devices, not sensors.

## 7. Arduino Source Code

The complete source code is maintained in the GitHub repository rather than reproduced in this document.

[https://github.com/ToolDroidYT/ChristmasVillage/tree/main/src](https://github.com/ToolDroidYT/ChristmasVillage/tree/main/src)

Firmware reference: the current `src/` files in this repository. Arduino C++ via PlatformIO, Uno target, 9600 baud serial monitor.

Source organization: `main.cpp` coordinates the subsystem modules; `light_sensor/` determines day/night mode; `leds/` handles light patterns; `buzzer/` schedules melodies; `display/` manages the LCD; and `servo/` contains disabled motor control.

## 8. Pictures of the Development Process

### Stage 1: Structural Construction and Initial Arrangement

The photographs document the handcrafted buildings, lighting provisions, and the early village layout before the landscaping was completed.

![01 house construction](images/01-house-construction.webp)

_Figure 2. Construction of the first wooden house, including the roof, doors, and window frames._

![02 second house wiring](images/02-second-house-wiring.webp)

_Figure 3. Assembly of a second house with wires routed through its base for the built-in lighting._

![03 gazebo construction](images/03-gazebo-construction.webp)

_Figure 4. Fabrication of the gazebo from wooden craft materials and supporting posts._

![04 initial layout](images/04-initial-layout.webp)

_Figure 5. Preliminary placement of buildings, gifts, plants, and the central tree on the bare base._

### Stage 2: Landscaping and Electronics Integration

The model was covered with artificial grass, the decorative structures were positioned, and the Arduino and breadboard were connected to lighting and display elements.

![05 landscaping](images/05-landscaping.webp)

_Figure 6. Landscaping and final placement of decorations while the lighting was powered._

![06 electronics integration](images/06-electronics-integration.webp)

_Figure 7. Adjusting village details and checking the assembled electronics and lighting._

![07 assembled village](images/07-assembled-village.webp)

_Figure 8. Integrated prototype showing the illuminated gazebo and tree, with the Uno, breadboard, and wiring along the base._

### Integration Focus

Wires run from the miniature structures toward the Arduino and breadboard at the edge of the base.

The independently wired lighting groups allow separate control of the houses, gazebo, and tree.

The photographs show illumination during assembly, before the remaining details were secured.

## 9. Testing Results

The assembled village was demonstrated in a low-light setting to inspect its decorative lighting and the display backlight. The image shows the illuminated houses, gazebo, and central Christmas tree.

![08 low light test](images/08-low-light-test.webp)

_Figure 9. Low-light demonstration of HamsterVille with the village lighting and LCD backlight active._

### Functional test summary

| **Item**                 | **Expected behavior**                                        | **Evidence / result**                                                           |
| ------------------------ | ------------------------------------------------------------ | ------------------------------------------------------------------------------- |
| House lighting           | Both houses illuminate in night mode.                        | Observed: warm interior lighting.                                               |
| Gazebo and tree lighting | LED groups illuminate and cycle through programmed patterns. | Observed: multiple groups lit. Pattern timings not measured.                    |
| LCD display              | Backlight and festive greeting appear in darkness.           | Backlight observed; greeting text is not legible in the photo.                  |
| LDR day/night switching  | Outputs respond to both threshold crossings.                 | Night-mode appearance observed; bright-state switch not independently recorded. |
| Passive buzzer           | Melodies play in darkness and pause in bright mode.          | Firmware implemented; no audio evidence supplied.                               |

For repeatable verification, cover and uncover the LDR, inspect the lights and LCD, listen for the buzzer, and confirm stable threshold transitions.

## 10. Conclusion

HamsterVille successfully integrates a handmade Christmas village with an Arduino-based lighting and control system. The assembled prototype demonstrates the visual outcome of combining structural model-making and electronic automation: illuminated houses, a decorative gazebo, a central Christmas tree, and an active LCD backlight.

The firmware implements the project’s intended automatic day/night response, independent lighting patterns, festive melodies, and animated LCD greeting. The visual demonstration confirms the lighting and backlight, while further repeatable testing is needed to document sensor thresholds, full pattern sequences, buzzer playback, and display text.

### Development challenges and solutions

Limited available components required a simpler lighting architecture. Instead of using a shift-register IC, the final firmware controls 11 LED groups directly through the Arduino Uno’s GPIO pins, including A1 and A2 used as digital outputs. This allowed the decorative lighting to be divided into multiple independent channels.

Coordinating several outputs and changing ambient light was another design challenge. The firmware uses time-based updates, staggered LED transitions, separate light thresholds, and automatic I²C address detection to keep subsystems coordinated and reduce unnecessary switching. The physically installed wiring and resistor values still require verification before replication.

### Future improvements

- Use a stable USB power supply and appropriately rated LED drivers or a dedicated power rail to support additional LEDs with less GPIO load.
- Secure the breadboard wiring and create a labeled, removable electronics compartment for easier troubleshooting.
- Record sensor readings, current consumption, timing, and audio during controlled tests to improve the reliability of the documented results.
- Reintroduce and calibrate the optional servo feature with a suitable power supply, then add controlled movement to selected village elements.

Through the project, the team applied practical skills in microcontroller programming, circuit design, fabrication, and system integration to produce an interactive Christmas-themed prototype.
