#include <Arduino.h>

void setup()
{
	Serial.begin(115200);
    pinMode(4, OUTPUT);
}

void loop()
{
	Serial.println("test");

    digitalWrite(4, HIGH);
    delay(500);

    digitalWrite(4, LOW);
    delay(500);
}
