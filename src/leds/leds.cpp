#include "leds/leds.h"
#include <Arduino.h>
#include <stddef.h>

namespace {
constexpr uint8_t housePins[] = {12, 11};
constexpr uint8_t gazeboPins[] = {10, 7, 6, 5};
constexpr uint8_t treePins[] = {4, 3, 2, A1, A2};

constexpr bool animate = true; // false = all LEDs steady when dark
constexpr uint32_t frameMs = 250;
bool wasDark = false;
uint32_t lastFrame = 0;
uint8_t frame = 0;

template <size_t N>
void initPins(const uint8_t (&pins)[N]) {
    for (uint8_t pin : pins) {
        digitalWrite(pin, LOW);
        pinMode(pin, OUTPUT);
    }
}

template <size_t N>
void setMask(const uint8_t (&pins)[N], uint8_t mask) {
    for (size_t i = 0; i < N; ++i) {
        digitalWrite(pins[i], (mask & (1u << i)) ? HIGH : LOW);
    }
}

void allOff() {
    setMask(housePins, 0);
    setMask(gazeboPins, 0);
    setMask(treePins, 0);
}

void render() {
    setMask(housePins, 0b11);
    if (!animate) {
        setMask(gazeboPins, 0b1111);
        setMask(treePins, 0b11111);
        return;
    }
    // A pair of gazebo LEDs chases around the four groups.
    setMask(gazeboPins, static_cast<uint8_t>(1u << (frame % 4u)));
    // Five tree groups alternate (3 LEDs per group).
    setMask(treePins, (frame & 1u) ? 0b01010 : 0b10101);
}
} // namespace

void Leds::begin() {
    initPins(housePins);
    initPins(gazeboPins);
    initPins(treePins);
    wasDark = false;
    lastFrame = 0;
    frame = 0;
}

void Leds::update(uint32_t now, bool dark) {
    if (!dark) {
        if (wasDark) allOff();
        wasDark = false;
        return;
    }
    if (!wasDark) {
        wasDark = true;
        lastFrame = now;
        frame = 0;
        render();
        return;
    }
    if (animate && static_cast<uint32_t>(now - lastFrame) >= frameMs) {
        lastFrame = now;
        frame = static_cast<uint8_t>((frame + 1u) % 4u);
        render();
    }
}
