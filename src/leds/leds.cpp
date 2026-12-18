#include "leds/leds.h"
#include <Arduino.h>
#include <stddef.h>

namespace {
constexpr uint8_t housePins[] = {12, 11};
constexpr uint8_t gazeboPins[] = {10, 7, 6, 5};
constexpr uint8_t treePins[] = {4, 3, 2, A1, A2};

constexpr bool animate = true; // false = all LEDs steady when dark
constexpr uint32_t frameMs = 250;
constexpr uint32_t steadyOnDurationMs = 4000;
constexpr uint32_t spiralDurationMs = 15000;
constexpr uint32_t alternatingColorsDurationMs = 6000;
constexpr uint32_t randomPairsDurationMs = 6000;
constexpr uint32_t spiralSlowFrameMs = 700;
constexpr uint32_t spiralFastFrameMs = 120;
constexpr uint32_t randomPairMs = 900;
constexpr uint32_t treeBlinkFrameMs = 500;
constexpr uint32_t treeSpiralSlowFrameMs = 900;
constexpr uint32_t treeSpiralFastFrameMs = 120;
constexpr uint32_t treeRandomMinMs = 400;
constexpr uint32_t treeRandomMaxMs = 1200;
constexpr uint32_t treeModeMinMs = 8000;
constexpr uint32_t treeModeMaxMs = 15000;
bool wasDark = false;
uint32_t lastFrame = 0;
uint32_t lastModeChange = 0;
uint32_t lastRandomPair = 0;
uint32_t lastTreeModeChange = 0;
uint32_t treeModeDuration = treeModeMinMs;
uint32_t lastTreeFrame = 0;
uint32_t lastTreeRandomChange = 0;
uint32_t treeRandomInterval = treeRandomMinMs;
uint8_t frame = 0;
uint8_t treeFrame = 0;
uint8_t gazeboMode = 0;
uint8_t treeMode = 0;
uint8_t randomPairMask = 0;
uint8_t treeRandomMask = 0;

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

uint32_t currentTreeFrameInterval(uint32_t now) {
    if (treeMode == static_cast<uint8_t>(Leds::TreeMode::Blinking)) {
        return treeBlinkFrameMs;
    }
    if (treeMode != static_cast<uint8_t>(Leds::TreeMode::Spiral)) {
        return frameMs;
    }

    const uint32_t elapsed = static_cast<uint32_t>(now - lastTreeModeChange);
    const uint32_t halfDuration = treeModeDuration / 2u;
    const uint32_t speedRange = treeSpiralSlowFrameMs - treeSpiralFastFrameMs;
    if (elapsed < halfDuration) {
        return treeSpiralSlowFrameMs - (speedRange * elapsed / halfDuration);
    }
    const uint32_t returnElapsed = elapsed - halfDuration;
    return treeSpiralFastFrameMs + (speedRange * returnElapsed / halfDuration);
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
    uint8_t treeMask = 0;
    switch (static_cast<Leds::TreeMode>(treeMode)) {
    case Leds::TreeMode::SteadyOn:
        treeMask = 0b11111;
        break;
    case Leds::TreeMode::Blinking:
        treeMask = (treeFrame & 1u) ? 0b11111 : 0;
        break;
    case Leds::TreeMode::Spiral:
        treeMask = static_cast<uint8_t>(1u << (treeFrame % 5u));
        break;
    case Leds::TreeMode::RandomColors:
        treeMask = treeRandomMask;
        break;
    }
    setMask(treePins, treeMask);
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
    lastTreeModeChange = 0;
    treeModeDuration = treeModeMinMs;
    lastTreeFrame = 0;
    lastTreeRandomChange = 0;
    treeRandomInterval = treeRandomMinMs;
    frame = 0;
    treeFrame = 0;
    gazeboMode = 0;
    treeMode = 0;
    randomPairMask = 0b0101;
    treeRandomMask = 0b10101;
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
        lastTreeModeChange = now;
        treeModeDuration = static_cast<uint32_t>(random(treeModeMinMs, treeModeMaxMs + 1u));
        lastTreeFrame = now;
        lastTreeRandomChange = now;
        treeRandomInterval = static_cast<uint32_t>(random(treeRandomMinMs, treeRandomMaxMs + 1u));
        frame = 0;
        treeFrame = 0;
        gazeboMode = 0;
        treeMode = 0;
        randomPairMask = static_cast<uint8_t>(random(1, 16));
        treeRandomMask = static_cast<uint8_t>(random(1, 32));
        render();
        return;
    }

    if (animate && static_cast<uint32_t>(now - lastTreeModeChange) >= treeModeDuration) {
        lastTreeModeChange = now;
        treeMode = static_cast<uint8_t>((treeMode + 1u) % 4u);
        treeModeDuration = static_cast<uint32_t>(random(treeModeMinMs, treeModeMaxMs + 1u));
        treeFrame = 0;
        lastTreeFrame = now;
        lastTreeRandomChange = now;
        treeRandomInterval = static_cast<uint32_t>(random(treeRandomMinMs, treeRandomMaxMs + 1u));
        treeRandomMask = static_cast<uint8_t>(random(1, 32));
        render();
    }

    if (animate && treeMode == static_cast<uint8_t>(Leds::TreeMode::RandomColors) &&
        static_cast<uint32_t>(now - lastTreeRandomChange) >=
            treeRandomInterval) {
        lastTreeRandomChange = now;
        treeRandomInterval = static_cast<uint32_t>(random(treeRandomMinMs, treeRandomMaxMs + 1u));
        treeRandomMask = static_cast<uint8_t>(random(1, 32));
        render();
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
    if (animate && static_cast<uint32_t>(now - lastTreeFrame) >= currentTreeFrameInterval(now)) {
        lastTreeFrame = now;
        const uint8_t frameCount = treeMode == static_cast<uint8_t>(Leds::TreeMode::Blinking) ? 2u : 5u;
        treeFrame = static_cast<uint8_t>((treeFrame + 1u) % frameCount);
        render();
    }
}
