#include "servo/servo.h"

#include <Servo.h>

namespace
{
const uint8_t servoPin = 9;
const uint16_t minimumAngle = 0;
const uint16_t maximumAngle = 360;
// Pulse widths for the servo's 0 deg and 360 deg positions. Adjust to match
// the servo's datasheet if it does not reach the full rotation.
const uint16_t minimumPulseUs = 500;
const uint16_t maximumPulseUs = 2500;
const uint32_t stepIntervalMs = 15;

Servo servo;
uint16_t angle = minimumAngle;
int8_t direction = 1;
uint32_t lastStepMs = 0;

void writeAngle(uint16_t requestedAngle)
{
    const int pulseUs = static_cast<int>(
        map(requestedAngle, minimumAngle, maximumAngle, minimumPulseUs, maximumPulseUs));
    servo.writeMicroseconds(pulseUs);
}
} // namespace

void ServoController::begin()
{
    servo.attach(servoPin, minimumPulseUs, maximumPulseUs);
    writeAngle(angle);
    lastStepMs = millis();
}

void ServoController::update(uint32_t now, bool enabled)
{
    if (!enabled)
    {
        lastStepMs = now;
        return;
    }

    if (static_cast<uint32_t>(now - lastStepMs) < stepIntervalMs)
    {
        return;
    }

    lastStepMs = now;
    if (direction > 0)
    {
        if (angle >= maximumAngle)
        {
            direction = -1;
            angle--;
        }
        else
        {
            angle++;
        }
    }
    else if (angle <= minimumAngle)
    {
        direction = 1;
        angle++;
    }
    else
    {
        angle--;
    }

    writeAngle(angle);
}
