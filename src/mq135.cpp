#include <Arduino.h>

#define MQ135_PIN 35   // ESP32 ADC pin connected to MQ135 AOUT

void setup() {
  Serial.begin(115200);
  analogReadResolution(12); // ESP32 ADC is 12-bit (0-4095)
}

void loop() {
  int rawValue = analogRead(MQ135_PIN);
  float voltage = rawValue * (3.3 / 4095.0);

  Serial.print("MQ135 Raw: ");
  Serial.print(rawValue);
  Serial.print("   Voltage: ");
  Serial.print(voltage);
  Serial.println(" V");

  delay(1000);
}