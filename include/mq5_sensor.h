#ifndef MQ5_SENSOR_H
#define MQ5_SENSOR_H

#include <Arduino.h>

#define MQ5_PIN 34
#define MQ5_NUM_SAMPLES 10

inline void mq5_init() {
}

inline int mq5_read() {
  long sum = 0;
  for (int i = 0; i < MQ5_NUM_SAMPLES; i++) {
    sum += analogRead(MQ5_PIN);
    delayMicroseconds(500); 
  }
  return (int)(sum / MQ5_NUM_SAMPLES);
}

#endif
