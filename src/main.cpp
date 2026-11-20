#include <Arduino.h>

// Built-in LED on the Arduino Uno (D13).
static const uint8_t LED_PIN = 13;

void setup()
{
  pinMode(LED_PIN, OUTPUT);
}

void loop()
{
  digitalWrite(LED_PIN, HIGH);
  delay(1000);
  digitalWrite(LED_PIN, LOW);
  delay(1000);
}
