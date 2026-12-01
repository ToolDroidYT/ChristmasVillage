// Distance Sensor with Buzzer

#include <Arduino.h>
const int trigPin   = 9;               // Ultrasonic sensor trigger pin.
const int echoPin   = 10;              // Ultrasonic sensor echo pin.
const int buzzerPin = 8;               // Buzzer pin.

long duration;                         // Stores sound wave travel time.
int distance;                          // Stores measured distance.

void setup()
{
    pinMode(trigPin, OUTPUT);          // Sets trigger as output.
    pinMode(echoPin, INPUT);           // Sets echo as input.
    pinMode(buzzerPin, OUTPUT);        // Sets buzzer as output.
    Serial.begin(9600);                // Starts serial communication.
}

void loop()
{
    digitalWrite(trigPin, LOW);        // Resets the trigger pin.
    delayMicroseconds(2);              // Waits 2 microseconds.

    digitalWrite(trigPin, HIGH);       // Sends sound wave signal.
    delayMicroseconds(10);             // Keeps signal HIGH for 10 microseconds.
    digitalWrite(trigPin, LOW);        // Stops the signal.

    duration = pulseIn(echoPin, HIGH); // Reads returning sound wave.
    distance = duration * 0.034 / 2;   // Calculates distance in cm.

    Serial.print("Distance: ");        // Displays distance label.
    Serial.print(distance);            // Displays measured distance.
    Serial.println(" cm");             // Displays unit.

    if (distance > 0 && distance <= 20)
    {                                  // Checks if object is within 20 cm.
        tone(buzzerPin, 1000);         // Turns ON buzzer at 1000 Hz.
    }
    else
    {
        noTone(buzzerPin);             // Turns OFF buzzer.
    }

    delay(100);                        // Waits 100 milliseconds.
}