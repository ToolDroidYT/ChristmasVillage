#include "leds/gazebo.h"

#include <Arduino.h>

namespace
{
constexpr uint8_t pins[] = {10, 7, 6, 5};
uint8_t outputMask = 0;
constexpr uint32_t frameMs = 250;
constexpr uint32_t steadyOnDurationMs = 4000;
constexpr uint32_t chaseDurationMs = 15000;
constexpr uint32_t alternatingDurationMs = 6000;
constexpr uint32_t randomDurationMs = 6000;
constexpr uint32_t spiralSlowFrameMs = 700;
constexpr uint32_t spiralFastFrameMs = 120;
constexpr uint32_t randomPairMs = 900;

enum class Mode : uint8_t
{
    SteadyOn,
    Chasing,
    AlternatingColors,
    RandomPairs,
};

bool enabled = false;
uint32_t lastFrame = 0;
uint32_t lastModeChange = 0;
uint32_t lastRandomPair = 0;
uint8_t frame = 0;
uint8_t randomPairMask = 0b0101;
Mode mode = Mode::SteadyOn;

void setMask(uint8_t mask)
{
    outputMask = mask;
    for (uint8_t i = 0; i < sizeof(pins); ++i)
    {
        digitalWrite(pins[i], (mask & (1u << i)) ? HIGH : LOW);
    }
}

uint8_t currentMask()
{
    switch (mode)
    {
    case Mode::SteadyOn:
        return 0b1111;
    case Mode::Chasing:
        return static_cast<uint8_t>(1u << (frame % 4u));
    case Mode::AlternatingColors:
        // Pins 6 and 5 are green; pins 7 and 10 are blue.
        return (frame & 1u) ? 0b0011 : 0b1100;
    case Mode::RandomPairs:
        return randomPairMask;
    }
    return 0;
}

void render()
{
    setMask(enabled ? currentMask() : 0);
}

uint32_t modeDuration()
{
    switch (mode)
    {
    case Mode::SteadyOn:
        return steadyOnDurationMs;
    case Mode::Chasing:
        return chaseDurationMs;
    case Mode::AlternatingColors:
        return alternatingDurationMs;
    case Mode::RandomPairs:
        return randomDurationMs;
    }
    return steadyOnDurationMs;
}

uint32_t frameInterval(uint32_t now)
{
    if (mode != Mode::Chasing)
    {
        return frameMs;
    }

    const uint32_t elapsed = static_cast<uint32_t>(now - lastModeChange);
    const uint32_t halfDuration = chaseDurationMs / 2u;
    const uint32_t speedRange = spiralSlowFrameMs - spiralFastFrameMs;
    if (elapsed < halfDuration)
    {
        return spiralSlowFrameMs - (speedRange * elapsed / halfDuration);
    }
    const uint32_t returnElapsed = elapsed - halfDuration;
    return spiralFastFrameMs + (speedRange * returnElapsed / halfDuration);
}

void changeMode(uint32_t now)
{
    mode = static_cast<Mode>((static_cast<uint8_t>(mode) + 1u) % 4u);
    lastModeChange = lastFrame = lastRandomPair = now;
    frame = 0;
    randomPairMask = static_cast<uint8_t>(random(1, 16));
    render();
}
} // namespace

void Gazebo::begin()
{
    outputMask = 0;
    for (uint8_t pin : pins)
    {
        digitalWrite(pin, LOW);
        pinMode(pin, OUTPUT);
    }
    enabled = false;
    mode = Mode::SteadyOn;
    frame = 0;
}

void Gazebo::setEnabled(bool isEnabled, uint32_t now)
{
    enabled = isEnabled;
    if (enabled)
    {
        mode = Mode::SteadyOn;
        frame = 0;
        lastFrame = lastModeChange = lastRandomPair = now;
        randomPairMask = static_cast<uint8_t>(random(1, 16));
    }
    render();
}

void Gazebo::setPowerMask(uint8_t mask)
{
    setMask(mask);
}

uint8_t Gazebo::getPowerMask()
{
    return outputMask;
}

void Gazebo::update(uint32_t now)
{
    if (!enabled)
    {
        return;
    }

    if (static_cast<uint32_t>(now - lastModeChange) >= modeDuration())
    {
        changeMode(now);
    }

    if (mode == Mode::RandomPairs &&
        static_cast<uint32_t>(now - lastRandomPair) >= randomPairMs)
    {
        lastRandomPair = now;
        randomPairMask = static_cast<uint8_t>(random(1, 16));
        render();
    }

    if (static_cast<uint32_t>(now - lastFrame) >= frameInterval(now))
    {
        lastFrame = now;
        frame = static_cast<uint8_t>((frame + 1u) % 4u);
        render();
    }
}
