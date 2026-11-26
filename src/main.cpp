#include <Arduino.h>

#include "buzzer/buzzer.h"

void setup()
{
    Buzzer::begin();
}

void loop()
{
    Buzzer::update(millis());
}
