#include "leds/house.h"

#include <Arduino.h>

namespace
{
constexpr uint8_t pins[] = {12, 11};
uint8_t outputMask = 0;
} // namespace

void House::begin()
{
    outputMask = 0;
    for (uint8_t pin : pins)
    {
        digitalWrite(pin, LOW);
        pinMode(pin, OUTPUT);
    }
}

void House::setOn(bool on)
{
    setPowerMask(on ? 0b11 : 0);
}

void House::setPowerMask(uint8_t mask)
{
    outputMask = mask;
    for (uint8_t i = 0; i < sizeof(pins); ++i)
    {
        digitalWrite(pins[i], (mask & (1u << i)) ? HIGH : LOW);
    }
}

uint8_t House::getPowerMask()
{
    return outputMask;
}
