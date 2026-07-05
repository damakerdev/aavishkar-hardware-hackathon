#ifndef DHT_SENSOR_H
#define DHT_SENSOR_H

#include <Arduino.h>
#include <DHT.h>

#define DHTPIN 4
#define DHTTYPE DHT11

static DHT dht(DHTPIN, DHTTYPE);

// ---- Config ----
static const unsigned long DHT_SAMPLE_INTERVAL = 1000;
static const int DHT_WINDOW_SIZE = 4;

// ---- State ----
static float _dht_tempBuf[4];
static float _dht_humBuf[4];
static int _dht_bufIndex = 0;
static int _dht_sampleCount = 0;
static unsigned long _dht_lastSampleTime = 0;
static float _dht_stableTemp = NAN;
static float _dht_stableHum = NAN;
static bool _dht_dataReady = false;

inline void dht_init() {
  dht.begin();
}

inline void dht_update() {
  unsigned long now = millis();
  if (now - _dht_lastSampleTime < DHT_SAMPLE_INTERVAL) return;
  _dht_lastSampleTime = now;

  float t = dht.readTemperature();
  float h = dht.readHumidity();

  if (isnan(t) || isnan(h)) return;

  _dht_tempBuf[_dht_bufIndex] = t;
  _dht_humBuf[_dht_bufIndex] = h;
  _dht_bufIndex = (_dht_bufIndex + 1) % DHT_WINDOW_SIZE;
  if (_dht_sampleCount < DHT_WINDOW_SIZE) _dht_sampleCount++;

  float tempSum = 0, humSum = 0;
  for (int i = 0; i < _dht_sampleCount; i++) {
    tempSum += _dht_tempBuf[i];
    humSum += _dht_humBuf[i];
  }

  _dht_stableTemp = tempSum / _dht_sampleCount;
  _dht_stableHum = humSum / _dht_sampleCount;
  _dht_dataReady = true;
}

inline void dht_read(float &temp, float &humidity) {
  temp = _dht_stableTemp;
  humidity = _dht_stableHum;
}

inline bool dht_ready() {
  return _dht_dataReady;
}

#endif
