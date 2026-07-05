#include <Arduino.h>

const int MQ5_PIN = 34;
const int NUM_SAMPLES = 10;

void setup() {
    Serial.begin(115200);
}

void loop() {
    long sum = 0;

    for (int i = 0; i < NUM_SAMPLES; i++) {
        sum += analogRead(MQ5_PIN);
        delay(10);  // Small delay between samples
    }

    int average = sum / NUM_SAMPLES;

    Serial.print("MQ-5 Average: ");
    Serial.println(average);

    delay(500);
}
