#include "leds/leds.h"
#include <Arduino.h>
#include <stddef.h>

namespace {
constexpr uint8_t housePins[] = {12, 11};
constexpr uint8_t gazeboPins[] = {10, 7, 6, 5};
constexpr uint8_t treePins[] = {4, 3, 2, A1, A2};

constexpr bool animate = true; // false = all LEDs steady when dark
constexpr uint32_t frameMs = 250;
constexpr uint32_t steadyOnDurationMs = 10000;
constexpr uint32_t spiralDurationMs = 10000;
constexpr uint32_t alternatingColorsDurationMs = 10000;
constexpr uint32_t randomPairsDurationMs = 10000;
constexpr uint32_t spiralSlowFrameMs = 700;
constexpr uint32_t spiralFastFrameMs = 120;
constexpr uint32_t randomPairMs = 900;
bool wasDark = false;
uint32_t lastFrame = 0;
uint32_t lastModeChange = 0;
uint32_t lastRandomPair = 0;
uint8_t frame = 0;
uint8_t gazeboMode = 0;
uint8_t randomPairMask = 0;

uint32_t currentModeDuration() {
    switch (static_cast<Leds::GazeboMode>(gazeboMode)) {
    case Leds::GazeboMode::SteadyOn:
        return steadyOnDurationMs;
    case Leds::GazeboMode::Blinking:
        return spiralDurationMs;
    case Leds::GazeboMode::AlternatingColors:
        return alternatingColorsDurationMs;
    case Leds::GazeboMode::RandomPairs:
        return randomPairsDurationMs;
    }
    return steadyOnDurationMs;
}

uint32_t currentFrameInterval(uint32_t now) {
    if (gazeboMode != static_cast<uint8_t>(Leds::GazeboMode::Blinking)) {
        return frameMs;
    }

    // Ease the spiral from slow to fast, then back to slow across this mode.
    const uint32_t elapsed = static_cast<uint32_t>(now - lastModeChange);
    const uint32_t halfDuration = spiralDurationMs / 2u;
    const uint32_t speedRange = spiralSlowFrameMs - spiralFastFrameMs;
    if (elapsed < halfDuration) {
        return spiralSlowFrameMs - (speedRange * elapsed / halfDuration);
    }
    const uint32_t returnElapsed = elapsed - halfDuration;
    return spiralFastFrameMs + (speedRange * returnElapsed / halfDuration);
}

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

    uint8_t gazeboMask = 0;
    switch (static_cast<Leds::GazeboMode>(gazeboMode)) {
    case Leds::GazeboMode::SteadyOn:
        gazeboMask = 0b1111;
        break;
    case Leds::GazeboMode::Blinking:
        // The existing pattern: one wired pair chases around the gazebo.
        gazeboMask = static_cast<uint8_t>(1u << (frame % 4u));
        break;
    case Leds::GazeboMode::AlternatingColors:
        // Pins 6 and 5 are green; pins 7 and 10 are blue.
        gazeboMask = (frame & 1u) ? 0b0011 : 0b1100;
        break;
    case Leds::GazeboMode::RandomPairs:
        gazeboMask = randomPairMask;
        break;
    }
    setMask(gazeboPins, gazeboMask);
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
    lastModeChange = 0;
    lastRandomPair = 0;
    frame = 0;
    gazeboMode = 0;
    randomPairMask = 0b0101;
    randomSeed(analogRead(A0) ^ micros());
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
        lastModeChange = now;
        lastRandomPair = now;
        frame = 0;
        gazeboMode = 0;
        randomPairMask = static_cast<uint8_t>(random(1, 16));
        render();
        return;
    }
    if (animate && static_cast<uint32_t>(now - lastModeChange) >= currentModeDuration()) {
        lastModeChange = now;
        gazeboMode = static_cast<uint8_t>((gazeboMode + 1u) % 4u);
        frame = 0;
        lastFrame = now;
        lastRandomPair = now;
        randomPairMask = static_cast<uint8_t>(random(1, 16));
        render();
    }
    if (animate && gazeboMode == static_cast<uint8_t>(Leds::GazeboMode::RandomPairs) &&
        static_cast<uint32_t>(now - lastRandomPair) >= randomPairMs) {
        lastRandomPair = now;
        randomPairMask = static_cast<uint8_t>(random(1, 16));
        render();
    }
    if (animate && static_cast<uint32_t>(now - lastFrame) >= currentFrameInterval(now)) {
        lastFrame = now;
        frame = static_cast<uint8_t>((frame + 1u) % 4u);
        render();
    }
}
