#include "leds/leds.h"

#include <Arduino.h>

namespace
{
constexpr uint8_t housePins[] = {12, 11};
constexpr uint8_t gazeboPins[] = {10, 7, 6, 5};
constexpr uint8_t treePins[] = {4, 3, 2, A1, A2};

constexpr bool animate = true;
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

struct AnimationState
{
    uint32_t lastFrame = 0;
    uint32_t lastModeChange = 0;
    uint8_t frame = 0;
};

bool wasDark = false;
uint32_t lastRandomPair = 0;
uint32_t lastTreeRandomChange = 0;
uint32_t treeModeDuration = treeModeMinMs;
uint32_t treeRandomInterval = treeRandomMinMs;
AnimationState gazebo;
AnimationState tree;
Leds::GazeboMode gazeboMode = Leds::GazeboMode::SteadyOn;
Leds::TreeMode treeMode = Leds::TreeMode::SteadyOn;
uint8_t randomPairMask = 0b0101;
uint8_t treeRandomMask = 0b10101;

template <size_t N>
void initPins(const uint8_t (&pins)[N])
{
    for (uint8_t pin : pins)
    {
        digitalWrite(pin, LOW);
        pinMode(pin, OUTPUT);
    }
}

template <size_t N>
void setMask(const uint8_t (&pins)[N], uint8_t mask)
{
    for (size_t i = 0; i < N; ++i)
    {
        digitalWrite(pins[i], (mask & (1u << i)) ? HIGH : LOW);
    }
}

uint8_t gazeboMask()
{
    switch (gazeboMode)
    {
    case Leds::GazeboMode::SteadyOn:
        return 0b1111;
    case Leds::GazeboMode::Blinking:
        return static_cast<uint8_t>(1u << (gazebo.frame % 4u));
    case Leds::GazeboMode::AlternatingColors:
        // Pins 6 and 5 are green; pins 7 and 10 are blue.
        return (gazebo.frame & 1u) ? 0b0011 : 0b1100;
    case Leds::GazeboMode::RandomPairs:
        return randomPairMask;
    }
    return 0;
}

uint8_t treeMask()
{
    switch (treeMode)
    {
    case Leds::TreeMode::SteadyOn:
        return 0b11111;
    case Leds::TreeMode::Blinking:
        return (tree.frame & 1u) ? 0b11111 : 0;
    case Leds::TreeMode::Spiral:
        return static_cast<uint8_t>(1u << (tree.frame % 5u));
    case Leds::TreeMode::RandomColors:
        return treeRandomMask;
    }
    return 0;
}

void render()
{
    setMask(housePins, 0b11);
    setMask(gazeboPins, animate ? gazeboMask() : 0b1111);
    setMask(treePins, animate ? treeMask() : 0b11111);
}

uint32_t modeDuration()
{
    switch (gazeboMode)
    {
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

uint32_t easedInterval(uint32_t now, uint32_t since, uint32_t duration,
                       uint32_t slowMs, uint32_t fastMs)
{
    const uint32_t elapsed = static_cast<uint32_t>(now - since);
    const uint32_t halfDuration = duration / 2u;
    const uint32_t speedRange = slowMs - fastMs;
    if (elapsed < halfDuration)
    {
        return slowMs - (speedRange * elapsed / halfDuration);
    }
    const uint32_t returnElapsed = elapsed - halfDuration;
    return fastMs + (speedRange * returnElapsed / halfDuration);
}

uint32_t gazeboFrameInterval(uint32_t now)
{
    if (gazeboMode != Leds::GazeboMode::Blinking)
    {
        return frameMs;
    }
    return easedInterval(now, gazebo.lastModeChange, spiralDurationMs,
                         spiralSlowFrameMs, spiralFastFrameMs);
}

uint32_t treeFrameInterval(uint32_t now)
{
    if (treeMode == Leds::TreeMode::Blinking)
    {
        return treeBlinkFrameMs;
    }
    if (treeMode != Leds::TreeMode::Spiral)
    {
        return frameMs;
    }
    return easedInterval(now, tree.lastModeChange, treeModeDuration,
                         treeSpiralSlowFrameMs, treeSpiralFastFrameMs);
}

uint32_t randomTreeInterval()
{
    return static_cast<uint32_t>(random(treeRandomMinMs, treeRandomMaxMs + 1u));
}

void startNight(uint32_t now)
{
    wasDark = true;
    gazebo.lastFrame = gazebo.lastModeChange = now;
    tree.lastFrame = tree.lastModeChange = now;
    lastRandomPair = lastTreeRandomChange = now;
    treeModeDuration = static_cast<uint32_t>(random(treeModeMinMs, treeModeMaxMs + 1u));
    treeRandomInterval = randomTreeInterval();
    gazebo.frame = tree.frame = 0;
    gazeboMode = Leds::GazeboMode::SteadyOn;
    treeMode = Leds::TreeMode::SteadyOn;
    randomPairMask = static_cast<uint8_t>(random(1, 16));
    treeRandomMask = static_cast<uint8_t>(random(1, 32));
    render();
}

void advanceTreeMode(uint32_t now)
{
    tree.lastModeChange = now;
    treeMode = static_cast<Leds::TreeMode>((static_cast<uint8_t>(treeMode) + 1u) % 4u);
    treeModeDuration = static_cast<uint32_t>(random(treeModeMinMs, treeModeMaxMs + 1u));
    tree.frame = 0;
    tree.lastFrame = now;
    lastTreeRandomChange = now;
    treeRandomInterval = randomTreeInterval();
    treeRandomMask = static_cast<uint8_t>(random(1, 32));
    render();
}

void updateTree(uint32_t now)
{
    if (static_cast<uint32_t>(now - tree.lastModeChange) >= treeModeDuration)
    {
        advanceTreeMode(now);
    }

    if (treeMode == Leds::TreeMode::RandomColors &&
        static_cast<uint32_t>(now - lastTreeRandomChange) >= treeRandomInterval)
    {
        lastTreeRandomChange = now;
        treeRandomInterval = randomTreeInterval();
        treeRandomMask = static_cast<uint8_t>(random(1, 32));
        render();
    }

    if (static_cast<uint32_t>(now - tree.lastFrame) >= treeFrameInterval(now))
    {
        tree.lastFrame = now;
        const uint8_t frameCount = treeMode == Leds::TreeMode::Blinking ? 2u : 5u;
        tree.frame = static_cast<uint8_t>((tree.frame + 1u) % frameCount);
        render();
    }
}

void updateGazebo(uint32_t now)
{
    if (static_cast<uint32_t>(now - gazebo.lastModeChange) >= modeDuration())
    {
        gazebo.lastModeChange = now;
        gazeboMode = static_cast<Leds::GazeboMode>((static_cast<uint8_t>(gazeboMode) + 1u) % 4u);
        gazebo.frame = 0;
        gazebo.lastFrame = lastRandomPair = now;
        randomPairMask = static_cast<uint8_t>(random(1, 16));
        render();
    }

    if (gazeboMode == Leds::GazeboMode::RandomPairs &&
        static_cast<uint32_t>(now - lastRandomPair) >= randomPairMs)
    {
        lastRandomPair = now;
        randomPairMask = static_cast<uint8_t>(random(1, 16));
        render();
    }

    if (static_cast<uint32_t>(now - gazebo.lastFrame) >= gazeboFrameInterval(now))
    {
        gazebo.lastFrame = now;
        gazebo.frame = static_cast<uint8_t>((gazebo.frame + 1u) % 4u);
        render();
    }
}
} // namespace

void Leds::begin()
{
    initPins(housePins);
    initPins(gazeboPins);
    initPins(treePins);
    wasDark = false;
    randomSeed(analogRead(A0) ^ micros());
}

void Leds::update(uint32_t now, bool dark)
{
    if (!dark)
    {
        if (wasDark)
        {
            setMask(housePins, 0);
            setMask(gazeboPins, 0);
            setMask(treePins, 0);
            wasDark = false;
        }
        return;
    }

    if (!wasDark)
    {
        startNight(now);
        return;
    }

    if (animate)
    {
        updateTree(now);
        updateGazebo(now);
    }
}
