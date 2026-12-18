#include "leds/house.h"

#include <Arduino.h>

namespace
{
constexpr uint8_t pins[] = {12, 11};
}

void House::begin()
{
    for (uint8_t pin : pins)
    {
        digitalWrite(pin, LOW);
        pinMode(pin, OUTPUT);
    }
}

void House::setOn(bool on)
{
    for (uint8_t pin : pins)
    {
        digitalWrite(pin, on ? HIGH : LOW);
    }
}
