#include <Arduino.h>
#include <DHT.h>

#define DHTPIN 4
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

// ---- Config ----
const unsigned long SAMPLE_INTERVAL = 1000;   // read every 1s (DHT11 min interval)
const int WINDOW_SIZE = 4;                    // short averaging window (~4s of data)

// ---- State ----
float tempBuf[WINDOW_SIZE];
float humBuf[WINDOW_SIZE];
int bufIndex = 0;
int sampleCount = 0;

unsigned long lastSampleTime = 0;

float stableTemp = NAN;
float stableHum = NAN;
bool stableDataReady = false;

void setup() {
  Serial.begin(115200);
  dht.begin();
}

void updateDHT() {
  unsigned long now = millis();
  if (now - lastSampleTime < SAMPLE_INTERVAL) return; // not time yet, don't block
  lastSampleTime = now;

  float t = dht.readTemperature();
  float h = dht.readHumidity();

  if (isnan(t) || isnan(h)) {
    Serial.println("DHT11 read failed, skipping this sample.");
    return;
  }

  tempBuf[bufIndex] = t;
  humBuf[bufIndex] = h;
  bufIndex = (bufIndex + 1) % WINDOW_SIZE;
  if (sampleCount < WINDOW_SIZE) sampleCount++;

  float tempSum = 0, humSum = 0;
  for (int i = 0; i < sampleCount; i++) {
    tempSum += tempBuf[i];
    humSum += humBuf[i];
  }

  stableTemp = tempSum / sampleCount;
  stableHum = humSum / sampleCount;
  stableDataReady = true;
}

void loop() {
  updateDHT(); // non-blocking, returns immediately if not time to sample yet

  if (stableDataReady) {
    Serial.print("Ambient Temp: ");
    Serial.print(stableTemp);
    Serial.print(" C   Humidity: ");
    Serial.print(stableHum);
    Serial.println(" %");
  }

}