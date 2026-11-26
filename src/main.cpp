#include <Arduino.h>

#include "buzzer/buzzer.h"
#include "servo/servo.h"

void setup()
{
    Buzzer::begin();
    ServoController::begin();
}

void loop()
{
    Buzzer::update(millis());
    ServoController::update(millis());
}
