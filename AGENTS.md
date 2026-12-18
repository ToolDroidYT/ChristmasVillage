# AGENTS.md

## Project

PlatformIO firmware for an Arduino Uno (ATmega328P, 16 MHz, 2 KB SRAM / 32 KB flash) using the Arduino framework. Entry point is `src/main.cpp`. `package.json` only wraps PlatformIO and clang-format commands; there are no JS dependencies, so `pnpm install` is not part of the workflow.

## Commands

Run from the repo root. PlatformIO Core (`pio`) must be installed.

- Build: `pio run -e uno` (or `pnpm build`)
- Clean rebuild: `pnpm rebuild`
- Upload: `pio run -e uno -t upload` (or `pnpm upload`); use `pio device list` if the serial port is not detected
- Upload and monitor: `pnpm flash` — opens a blocking serial monitor at 9600 baud
- Monitor only: `pnpm monitor`
- Static analysis: `pio check -e uno` (or `pnpm check`); it currently reports only a low-severity warning inside the vendored `LiquidCrystal_I2C` library
- Format: `pnpm format` runs `clang-format` in place over `src/` and `include/`; `pnpm format:check` verifies without writing. `clang-format` must be installed separately (it is not a library dependency).
- Tests: none exist. `pio test -e uno` fails with "Nothing to build" and would upload test firmware to a connected board, so do not use it as a validation step.

## Conventions

- `platformio.ini` is the source of truth for the only environment (`uno`), monitor speed, and libraries. All scripts pass `-e uno`.
- Add Arduino libraries to `lib_deps` in `platformio.ini`, never `package.json`. Current dependencies: `marcoschwartz/LiquidCrystal_I2C` (I2C LCD, pulls in `Wire`) and `arduino-libraries/Servo` (used by the currently inactive servo module).
- `.vscode/c_cpp_properties.json` and `.vscode/launch.json` are auto-generated; change `platformio.ini` instead of hand-editing them.
- `src/` compiles automatically; use `include/` for project headers and `lib/` for local libraries.
- Keep AVR limits in mind: avoid large buffers and heap allocation. `.pio/` is generated and gitignored.
