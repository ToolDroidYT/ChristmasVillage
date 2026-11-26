#include <Arduino.h>

#include "buzzer/buzzer.h"
#include "light_sensor/light_sensor.h"
#include "servo/servo.h"

void setup()
{
    Buzzer::begin();
    LightSensor::begin();
    ServoController::begin();
}

void loop()
{
    const uint32_t now = millis();
    const bool dark = LightSensor::isDark(now);
    Buzzer::update(now, dark);
    ServoController::update(now, dark);
}
