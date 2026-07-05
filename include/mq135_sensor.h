#ifndef MQ135_SENSOR_H
#define MQ135_SENSOR_H

#include <Arduino.h>

#define MQ135_PIN 35

inline void mq135_init() {
  analogReadResolution(12); // ESP32 ADC is 12-bit (0-4095)
}

inline void mq135_read(int &raw, float &voltage) {
  raw = analogRead(MQ135_PIN);
  voltage = raw * (3.3 / 4095.0);
}

#endif
