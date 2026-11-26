#include "servo/servo.h"

#include <Servo.h>

namespace
{
const uint8_t servoPin = 9;
const uint8_t minimumAngle = 0;
const uint8_t maximumAngle = 180;
const uint32_t stepIntervalMs = 15;

Servo servo;
uint8_t angle = minimumAngle;
int8_t direction = 1;
uint32_t lastStepMs = 0;
} // namespace

void ServoController::begin()
{
    servo.attach(servoPin);
    servo.write(angle);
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

    servo.write(angle);
}
