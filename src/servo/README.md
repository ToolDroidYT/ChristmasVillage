# Servo controller (inactive)

`servo.cpp` contains an experimental 0–360° sweep on D9, but `src/main.cpp` does not call `ServoController::begin()` or `update()`. D9 is therefore reserved but has no servo output in the current firmware. This module is not part of the working village behavior.

If enabled later, check that the servo supports the configured 500–2500 µs pulse range and has an adequate power supply with GND shared with the Uno. The code advances only while night mode is active; it does not detach or move the servo to a home position in daylight.
