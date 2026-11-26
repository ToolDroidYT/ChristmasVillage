#include "light_sensor/light_sensor.h"

namespace
{
const uint8_t sensorPin = A0;
const uint16_t darkThreshold = 450;
const uint16_t lightThreshold = 550;
const uint32_t sampleIntervalMs = 50;

bool dark = false;
uint32_t lastSampleMs = 0;

void sample()
{
    const uint16_t reading = analogRead(sensorPin);

    // Assumes the LDR is connected to 5 V and the fixed resistor to GND,
    // so the analog reading falls as the environment gets darker.
    if (dark)
    {
        if (reading >= lightThreshold)
        {
            dark = false;
        }
    }
    else if (reading <= darkThreshold)
    {
        dark = true;
    }
}
} // namespace

void LightSensor::begin()
{
    pinMode(sensorPin, INPUT);
    sample();
    lastSampleMs = millis();
}

bool LightSensor::isDark(uint32_t now)
{
    if (static_cast<uint32_t>(now - lastSampleMs) >= sampleIntervalMs)
    {
        lastSampleMs = now;
        sample();
    }
    return dark;
}
