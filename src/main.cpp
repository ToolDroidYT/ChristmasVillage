
#include <Arduino.h>

#define PIN_LED_BLUE 13
#define PIN_LED_RED 12

void setup()
{
    Serial.begin(9600);
    pinMode(PIN_LED_BLUE, OUTPUT);
    pinMode(PIN_LED_RED, OUTPUT);
}

void loop()
{
    digitalWrite(PIN_LED_BLUE, HIGH);
    digitalWrite(PIN_LED_RED, LOW);
    delay(100);
    digitalWrite(PIN_LED_BLUE, LOW);
    digitalWrite(PIN_LED_RED, HIGH);
    delay(100);
}