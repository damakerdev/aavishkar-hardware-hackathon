#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>

// ---- Sensor Headers ----
#include "dht_sensor.h"
#include "bpm_sensor.h"
#include "mq135_sensor.h"
#include "mq5_sensor.h"

// ---- WiFi Config ----
const char* WIFI_SSID     = "nitro";
const char* WIFI_PASSWORD = "12345678";

// ---- Web Server ----
WebServer server(80);

float   g_temperature = 0;
float   g_humidity    = 0;
float   g_bpm         = 0;
int     g_bpmAvg      = 0;
long    g_irValue     = 0;
bool    g_fingerOn    = false;
int     g_mq135Raw    = 0;
float   g_mq135Volt   = 0;
int     g_mq5Avg      = 0;

unsigned long lastSensorRead = 0;
const unsigned long SENSOR_READ_INTERVAL = 1000; 

// ==================== HTML Dashboard ====================
const char DASHBOARD_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>ESP32 Sensor Dashboard</title>
  <style>
    * { margin: 0; padding: 0; box-sizing: border-box; }
    body {
      font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif;
      background: #1a1a2e;
      color: #e0e0e0;
      min-height: 100vh;
      padding: 20px;
    }
    h1 {
      text-align: center;
      margin-bottom: 30px;
      font-size: 1.8rem;
      color: #00d4ff;
    }
    .status {
      text-align: center;
      margin-bottom: 20px;
      font-size: 0.85rem;
      color: #888;
    }
    .status .dot {
      display: inline-block;
      width: 8px; height: 8px;
      border-radius: 50%;
      background: #4caf50;
      margin-right: 6px;
      animation: pulse 2s infinite;
    }
    @keyframes pulse {
      0%, 100% { opacity: 1; }
      50% { opacity: 0.4; }
    }
    .grid {
      display: grid;
      grid-template-columns: repeat(auto-fit, minmax(280px, 1fr));
      gap: 20px;
      max-width: 1000px;
      margin: 0 auto;
    }
    .card {
      background: #16213e;
      border: 1px solid #0f3460;
      border-radius: 12px;
      padding: 24px;
      transition: transform 0.2s;
    }
    .card:hover { transform: translateY(-2px); }
    .card h2 {
      font-size: 1rem;
      color: #888;
      text-transform: uppercase;
      letter-spacing: 1px;
      margin-bottom: 16px;
    }
    .card .value {
      font-size: 2.4rem;
      font-weight: 700;
      color: #fff;
      margin-bottom: 4px;
    }
    .card .unit {
      font-size: 1rem;
      color: #666;
    }
    .card .sub {
      font-size: 0.85rem;
      color: #555;
      margin-top: 8px;
    }
    .card.warn .value { color: #ff6b6b; }
    .card.ok .value   { color: #51cf66; }
  </style>
</head>
<body>
  <h1>&#9889; ESP32 Sensor Dashboard</h1>
  <div class="status"><span class="dot"></span>Live &mdash; refreshing every 2s</div>
  <div class="grid">
    <div class="card" id="card-temp">
      <h2>&#127777; Temperature</h2>
      <div class="value" id="temp">--</div>
      <div class="unit">&deg;C</div>
    </div>
    <div class="card" id="card-hum">
      <h2>&#128167; Humidity</h2>
      <div class="value" id="hum">--</div>
      <div class="unit">%</div>
    </div>
    <div class="card" id="card-bpm">
      <h2>&#10084;&#65039; Heart Rate</h2>
      <div class="value" id="bpm">--</div>
      <div class="unit">BPM</div>
      <div class="sub">Avg: <span id="bpmAvg">--</span> BPM | <span id="finger">--</span></div>
    </div>
    <div class="card" id="card-air">
      <h2>&#127811; Air Quality (MQ135)</h2>
      <div class="value" id="mq135">--</div>
      <div class="unit">Raw ADC</div>
      <div class="sub">Voltage: <span id="mq135v">--</span> V</div>
    </div>
    <div class="card" id="card-gas">
      <h2>&#128168; Gas Level (MQ5)</h2>
      <div class="value" id="mq5">--</div>
      <div class="unit">Raw ADC (avg)</div>
    </div>
  </div>

  <script>
    async function fetchData() {
      try {
        const res = await fetch('/api/sensors');
        const d = await res.json();

        document.getElementById('temp').textContent = d.temperature.toFixed(1);
        document.getElementById('hum').textContent  = d.humidity.toFixed(1);
        document.getElementById('bpm').textContent   = d.bpm.toFixed(0);
        document.getElementById('bpmAvg').textContent = d.bpmAvg;
        document.getElementById('finger').textContent = d.fingerDetected ? 'Finger detected' : 'No finger';
        document.getElementById('mq135').textContent  = d.mq135Raw;
        document.getElementById('mq135v').textContent = d.mq135Voltage.toFixed(2);
        document.getElementById('mq5').textContent    = d.mq5Avg;

        // Color the BPM card based on finger detection
        const bpmCard = document.getElementById('card-bpm');
        bpmCard.className = d.fingerDetected ? 'card ok' : 'card warn';
      } catch (e) {
        console.error('Fetch error:', e);
      }
    }
    fetchData();
    setInterval(fetchData, 2000);
  </script>
</body>
</html>
)rawliteral";

// ==================== Route Handlers ====================

void handleRoot() {
  server.send(200, "text/html", DASHBOARD_HTML);
}

void handleSensorAPI() {
  String json = "{";
  json += "\"temperature\":" + String(g_temperature, 1) + ",";
  json += "\"humidity\":"    + String(g_humidity, 1) + ",";
  json += "\"bpm\":"         + String(g_bpm, 1) + ",";
  json += "\"bpmAvg\":"      + String(g_bpmAvg) + ",";
  json += "\"irValue\":"     + String(g_irValue) + ",";
  json += "\"fingerDetected\":" + String(g_fingerOn ? "true" : "false") + ",";
  json += "\"mq135Raw\":"    + String(g_mq135Raw) + ",";
  json += "\"mq135Voltage\":" + String(g_mq135Volt, 2) + ",";
  json += "\"mq5Avg\":"      + String(g_mq5Avg);
  json += "}";

  server.send(200, "application/json", json);
}

// ==================== Setup ====================
void setup() {
  Serial.begin(115200);
  Serial.println("\n=== ESP32 Sensor Dashboard ===");

  dht_init();
  Serial.println("[OK] DHT11 initialized");

  if (bpm_init()) {
    Serial.println("[OK] MAX30102 initialized");
  } else {
    Serial.println("[WARN] MAX30102 not found — BPM will read 0");
  }

  mq135_init();
  Serial.println("[OK] MQ135 initialized");

  mq5_init();
  Serial.println("[OK] MQ5 initialized");

  Serial.print("Connecting to WiFi: ");
  Serial.println(WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 40) {
    delay(500);
    Serial.print(".");
    attempts++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n[OK] WiFi connected!");
    Serial.print("Dashboard URL: http://");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("\n[ERROR] WiFi connection failed! Dashboard won't be accessible.");
    Serial.println("Check SSID/password and restart.");
  }

  // --- Setup web server routes ---
  server.on("/", handleRoot);
  server.on("/api/sensors", handleSensorAPI);
  server.begin();
  Serial.println("[OK] HTTP server started on port 80");
}

// ==================== Loop ====================
void loop() {
  server.handleClient();

  bpm_update();

  dht_update();

  unsigned long now = millis();
  if (now - lastSensorRead >= SENSOR_READ_INTERVAL) {
    lastSensorRead = now;
    if (dht_ready()) {
      dht_read(g_temperature, g_humidity);
    }
    bpm_read(g_bpm, g_bpmAvg, g_irValue, g_fingerOn);
    mq135_read(g_mq135Raw, g_mq135Volt);
    g_mq5Avg = mq5_read();
  }
}
