#include "leds/christmas_tree.h"

#include <Arduino.h>

namespace
{
constexpr uint8_t pins[] = {4, 3, 2, A1, A2};
uint8_t outputMask = 0;
constexpr uint32_t frameMs = 250;
constexpr uint32_t blinkFrameMs = 500;
constexpr uint32_t spiralSlowFrameMs = 900;
constexpr uint32_t spiralFastFrameMs = 120;
constexpr uint32_t randomMinMs = 400;
constexpr uint32_t randomMaxMs = 1200;
constexpr uint32_t modeMinMs = 8000;
constexpr uint32_t modeMaxMs = 15000;

enum class Mode : uint8_t
{
    SteadyOn,
    Blinking,
    Spiral,
    RandomColors,
};

bool enabled = false;
uint32_t lastFrame = 0;
uint32_t lastModeChange = 0;
uint32_t modeDuration = modeMinMs;
uint32_t lastRandomChange = 0;
uint32_t randomInterval = randomMinMs;
uint8_t frame = 0;
uint8_t randomMask = 0b10101;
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
        return 0b11111;
    case Mode::Blinking:
        return (frame & 1u) ? 0b11111 : 0;
    case Mode::Spiral:
        return static_cast<uint8_t>(1u << (frame % 5u));
    case Mode::RandomColors:
        return randomMask;
    }
    return 0;
}

void render()
{
    setMask(enabled ? currentMask() : 0);
}

uint32_t randomFrameInterval()
{
    return static_cast<uint32_t>(random(randomMinMs, randomMaxMs + 1u));
}

uint32_t frameInterval(uint32_t now)
{
    if (mode == Mode::Blinking)
    {
        return blinkFrameMs;
    }
    if (mode != Mode::Spiral)
    {
        return frameMs;
    }

    const uint32_t elapsed = static_cast<uint32_t>(now - lastModeChange);
    const uint32_t halfDuration = modeDuration / 2u;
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
    modeDuration = static_cast<uint32_t>(random(modeMinMs, modeMaxMs + 1u));
    lastModeChange = lastFrame = lastRandomChange = now;
    randomInterval = randomFrameInterval();
    frame = 0;
    randomMask = static_cast<uint8_t>(random(1, 32));
    render();
}
} // namespace

void ChristmasTree::begin()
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

void ChristmasTree::setEnabled(bool isEnabled, uint32_t now)
{
    enabled = isEnabled;
    if (enabled)
    {
        mode = Mode::SteadyOn;
        modeDuration = static_cast<uint32_t>(random(modeMinMs, modeMaxMs + 1u));
        lastModeChange = lastFrame = lastRandomChange = now;
        randomInterval = randomFrameInterval();
        frame = 0;
        randomMask = static_cast<uint8_t>(random(1, 32));
    }
    render();
}

void ChristmasTree::setPowerMask(uint8_t mask)
{
    setMask(mask);
}

uint8_t ChristmasTree::getPowerMask()
{
    return outputMask;
}

void ChristmasTree::update(uint32_t now)
{
    if (!enabled)
    {
        return;
    }

    if (static_cast<uint32_t>(now - lastModeChange) >= modeDuration)
    {
        changeMode(now);
    }

    if (mode == Mode::RandomColors &&
        static_cast<uint32_t>(now - lastRandomChange) >= randomInterval)
    {
        lastRandomChange = now;
        randomInterval = randomFrameInterval();
        randomMask = static_cast<uint8_t>(random(1, 32));
        render();
    }

    if (static_cast<uint32_t>(now - lastFrame) >= frameInterval(now))
    {
        lastFrame = now;
        const uint8_t frameCount = mode == Mode::Blinking ? 2u : 5u;
        frame = static_cast<uint8_t>((frame + 1u) % frameCount);
        render();
    }
}
