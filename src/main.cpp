#include <Arduino.h>

#include "buzzer/buzzer.h"
#include "light_sensor/light_sensor.h"
//? Servo currently disabled until further notice. (1/3)
// #include "servo/servo.h"

void setup()
{
    Buzzer::begin();
    LightSensor::begin();
    //? Servo currently disabled until further notice. (2/3)
    // ServoController::begin();
}

void loop()
{
    const uint32_t now = millis();
    const bool dark = LightSensor::isDark(now);
    Buzzer::update(now, dark);
    //? Servo currently disabled until further notice. (3/3)
    // ServoController::update(now, dark);
}
