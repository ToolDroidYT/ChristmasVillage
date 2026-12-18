#include "leds/leds.h"

#include "leds/christmas_tree.h"
#include "leds/gazebo.h"
#include "leds/house.h"

#include <Arduino.h>

namespace
{
bool isDark = false;
}

void Leds::begin()
{
    House::begin();
    ChristmasTree::begin();
    Gazebo::begin();
    randomSeed(analogRead(A0) ^ micros());
}

void Leds::update(uint32_t now, bool dark)
{
    if (dark != isDark)
    {
        isDark = dark;
        House::setOn(dark);
        ChristmasTree::setEnabled(dark, now);
        Gazebo::setEnabled(dark, now);
    }

    if (isDark)
    {
        ChristmasTree::update(now);
        Gazebo::update(now);
    }
}
