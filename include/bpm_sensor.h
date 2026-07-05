#ifndef BPM_SENSOR_H
#define BPM_SENSOR_H

#include <Arduino.h>
#include <Wire.h>
#include "MAX30105.h"
#include "heartRate.h"

static MAX30105 particleSensor;

static const byte BPM_RATE_SIZE = 4;
static byte _bpm_rates[4];
static byte _bpm_rateSpot = 0;
static long _bpm_lastBeat = 0;
static float _bpm_beatsPerMinute = 0;
static int _bpm_beatAvg = 0;
static long _bpm_irValue = 0;
static bool _bpm_fingerDetected = false;
static bool _bpm_initialized = false;

inline bool bpm_init() {
  if (!particleSensor.begin(Wire, I2C_SPEED_FAST)) {
    Serial.println("MAX30102 not found. Check wiring.");
    _bpm_initialized = false;
    return false;
  }
  particleSensor.setup();
  particleSensor.setPulseAmplitudeRed(0x0A);
  particleSensor.setPulseAmplitudeGreen(0);
  _bpm_initialized = true;
  return true;
}

inline void bpm_update() {
  if (!_bpm_initialized) return;

  _bpm_irValue = particleSensor.getIR();
  _bpm_fingerDetected = (_bpm_irValue >= 50000);

  if (checkForBeat(_bpm_irValue)) {
    long delta = millis() - _bpm_lastBeat;
    _bpm_lastBeat = millis();

    _bpm_beatsPerMinute = 60 / (delta / 1000.0);

    if (_bpm_beatsPerMinute > 20 && _bpm_beatsPerMinute < 255) {
      _bpm_rates[_bpm_rateSpot++] = (byte)_bpm_beatsPerMinute;
      _bpm_rateSpot %= BPM_RATE_SIZE;

      _bpm_beatAvg = 0;
      for (byte x = 0; x < BPM_RATE_SIZE; x++) _bpm_beatAvg += _bpm_rates[x];
      _bpm_beatAvg /= BPM_RATE_SIZE;
    }
  }
}

inline void bpm_read(float &bpm, int &avgBpm, long &irValue, bool &fingerDetected) {
  bpm = _bpm_beatsPerMinute;
  avgBpm = _bpm_beatAvg;
  irValue = _bpm_irValue;
  fingerDetected = _bpm_fingerDetected;
}

#endif
