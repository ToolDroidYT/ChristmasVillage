#include <Arduino.h>

#include "buzzer/buzzer.h"
#include "display/lcd_display.h"
#include "leds/leds.h"
#include "light_sensor/light_sensor.h"
//? Servo currently disabled until further notice. (Notice 1 of 3)
// #include "servo/servo.h"

void setup()
{
    Serial.begin(9600);
    Leds::begin();
    Buzzer::begin();
    LightSensor::begin();
    LcdDisplay::begin();
    //? Servo currently disabled until further notice. (Notice 2 of 3)
    // ServoController::begin();
}

void loop()
{
    const uint32_t now = millis();
    const bool dark = LightSensor::isDark(now);
    Buzzer::update(now, dark);
    LcdDisplay::update(now, dark);
    Leds::update(now, dark);
    //? Servo currently disabled until further notice. (Notice 3 of 3)
    // ServoController::update(now, dark);
}
