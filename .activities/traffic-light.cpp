// Traffic Light with Button

#include <Arduino.h>

int buttonState = 0;                      // Stores button state (pressed or not).
const int buttonPin = 2;                  // Button is connected to pin 2.
int ledOne = 10;                          // Red LED (STOP).
int ledTwo = 9;                           // Yellow LED (GET READY).
int ledThree = 8;                         // Green LED (GO).

void setup()
{
    pinMode(ledOne, OUTPUT);              // Sets LED 1 as output.
    pinMode(ledTwo, OUTPUT);              // Sets LED 2 as output.
    pinMode(ledThree, OUTPUT);            // Sets LED 3 as output.
    pinMode(buttonPin, INPUT);            // Sets button as input.
    Serial.begin(9600);                   // Starts serial communication.
}

void loop()
{
    buttonState = digitalRead(buttonPin); // Reads button state.

    if (buttonState == 1)
    {                                     // Checks if button is pressed.

        digitalWrite(ledThree, 1);        // Turns ON green LED.
        Serial.print("GO\n");             // Displays GO.
        delay(1000);                      // Waits 1 second.
        digitalWrite(ledThree, 0);        // Turns OFF green LED.
        delay(100);                       // Short delay.

        digitalWrite(ledTwo, 1);          // Turns ON yellow LED.
        Serial.print("GET READY\n");      // Displays GET READY.
        delay(1000);                      // Waits 1 second.
        digitalWrite(ledTwo, 0);          // Turns OFF yellow LED.
        delay(100);                       // Short delay.

        digitalWrite(ledOne, 1);          // Turns ON red LED.
        Serial.print("STOP\n");           // Displays STOP.
        delay(800);                       // Waits 800 milliseconds.
        digitalWrite(ledOne, 0);          // Turns OFF red LED.
        delay(99);                        // Short delay.
    }
    else
    {                                     // If button is not pressed.

        digitalWrite(ledOne, 0);          // Turns OFF red LED.
        digitalWrite(ledTwo, 0);          // Turns OFF yellow LED.
        digitalWrite(ledThree, 0);        // Turns OFF green LED.
    }
}