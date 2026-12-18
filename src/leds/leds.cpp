#include "leds/leds.h"

#include "leds/christmas_tree.h"
#include "leds/gazebo.h"
#include "leds/house.h"

#include <Arduino.h>

namespace
{
constexpr uint8_t houseLedCount = 2;
constexpr uint8_t gazeboLedCount = 4;
constexpr uint8_t treeLedCount = 5;
constexpr uint8_t villageLedCount = houseLedCount + gazeboLedCount + treeLedCount;
constexpr uint32_t powerFrameMs = 60;
constexpr uint32_t ledStartSpacingMs = 220;
constexpr uint32_t ledFlickerRampMs = 500;
constexpr uint32_t powerTransitionMs =
    (villageLedCount - 1u) * ledStartSpacingMs + ledFlickerRampMs;

bool isDark = false;
bool transitionActive = false;
bool transitionTargetDark = false;
uint32_t transitionStarted = 0;
uint32_t lastPowerFrame = 0;
uint16_t transitionInitialMask = 0;
uint16_t currentPowerMask = 0;

uint16_t currentVillageMask()
{
    return static_cast<uint16_t>(House::getPowerMask()) |
           (static_cast<uint16_t>(Gazebo::getPowerMask()) << houseLedCount) |
           (static_cast<uint16_t>(ChristmasTree::getPowerMask())
            << (houseLedCount + gazeboLedCount));
}

void applyVillageMask(uint16_t mask)
{
    House::setPowerMask(static_cast<uint8_t>(mask));
    Gazebo::setPowerMask(static_cast<uint8_t>(mask >> houseLedCount));
    ChristmasTree::setPowerMask(
        static_cast<uint8_t>(mask >> (houseLedCount + gazeboLedCount)));
}

uint16_t flickerMask(uint32_t elapsed)
{
    uint16_t mask = 0;
    for (uint8_t led = 0; led < villageLedCount; ++led)
    {
        const uint8_t sequenceIndex = transitionTargetDark
                                          ? led
                                          : static_cast<uint8_t>(villageLedCount - 1u - led);
        const uint32_t startsAt = static_cast<uint32_t>(sequenceIndex) * ledStartSpacingMs;
        const bool initiallyOn = (transitionInitialMask & (1u << led)) != 0;
        uint8_t chance = initiallyOn ? 100 : 0;

        // Preserve the captured output until this channel's turn. Reversals
        // capture a fresh mask, so they never restart from all-on or all-off.
        if (elapsed >= startsAt)
        {
            const uint32_t localElapsed = elapsed - startsAt;
            const uint8_t progress = localElapsed >= ledFlickerRampMs
                                         ? 100
                                         : static_cast<uint8_t>(localElapsed * 100u / ledFlickerRampMs);
            if (transitionTargetDark)
            {
                chance = initiallyOn ? 100 : progress;
            }
            else
            {
                chance = initiallyOn ? static_cast<uint8_t>(100u - progress) : 0;
            }
        }

        if (random(100) < chance)
        {
            mask |= static_cast<uint16_t>(1u << led);
        }
    }
    return mask;
}

void finishPowerTransition(uint32_t now)
{
    transitionActive = false;
    isDark = transitionTargetDark;
    House::setOn(isDark);
    ChristmasTree::setEnabled(isDark, now);
    Gazebo::setEnabled(isDark, now);
    currentPowerMask = isDark ? 0x07ff : 0;
}
} // namespace

void Leds::begin()
{
    House::begin();
    ChristmasTree::begin();
    Gazebo::begin();
    randomSeed(analogRead(A0) ^ micros());
    isDark = false;
    transitionActive = false;
}

void Leds::update(uint32_t now, bool dark)
{
    if (dark != (transitionActive ? transitionTargetDark : isDark))
    {
        currentPowerMask = transitionActive ? currentPowerMask : currentVillageMask();
        transitionInitialMask = currentPowerMask;
        transitionTargetDark = dark;
        transitionStarted = now;
        lastPowerFrame = now - powerFrameMs;
        transitionActive = true;
    }

    if (transitionActive)
    {
        const uint32_t elapsed = static_cast<uint32_t>(now - transitionStarted);
        if (elapsed >= powerTransitionMs)
        {
            finishPowerTransition(now);
            return;
        }

        if (static_cast<uint32_t>(now - lastPowerFrame) >= powerFrameMs)
        {
            lastPowerFrame = now;
            currentPowerMask = flickerMask(elapsed);
            applyVillageMask(currentPowerMask);
        }
        return;
    }

    if (isDark)
    {
        ChristmasTree::update(now);
        Gazebo::update(now);
    }
}
