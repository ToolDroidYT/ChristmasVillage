# Tests

There are no automated tests or test firmware in this repository. Use `pio run -e uno` for build validation and check light transitions, LED current, buzzer playback, and LCD behavior on the assembled hardware. Do not run `pio test -e uno` as a routine check: with no tests it reports “Nothing to build,” and PlatformIO testing can upload firmware to a connected board.
