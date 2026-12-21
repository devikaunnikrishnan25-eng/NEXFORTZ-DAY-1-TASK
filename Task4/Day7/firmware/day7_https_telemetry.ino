// day7_https_telemetry.ino
// Nexforz IoT Lab - HTTPS telemetry (Phase 2, Day 7)

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <DHT.h>
#include "secrets.h"

// ---------- Settings ----------
#define DHT_PIN        4
#define DHT_TYPE       DHT22
#define SAMPLE_MS      60000UL   // 60 s per bench policy

// Set to 1 if hardware is not ready (sends fake values)
#define SIMULATE_SENSOR 1

// Set to 1 ONCE to test the invalid-key case, then back to 0
#define TEST_INVALID_KEY 0

const char* TELEMETRY_URL = "https://careers.nexforz.com/api/iot-lab/v1/telemetry";

DHT dht(DHT_PIN, DHT_TYPE);
unsigned long lastSend = 0;

void connectWiFi() {
  if (WiFi.status() == WL_CONNECTED) return;
  Serial.printf("Connecting to %s", WIFI_SSID);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 20000) {
    delay(500);
    Serial.print(".");
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("\nWiFi OK, IP: %s\n", WiFi.localIP().toString().c_str());
  } else {
    Serial.println("\nWiFi failed, will retry next cycle.");
  }
}

bool readSensor(float &t, float &h) {
#if SIMULATE_SENSOR
  t = 27.0 + random(-20, 20) / 10.0;
  h = 65.0 + random(-50, 50) / 10.0;
  return true;
#else
  h = dht.readHumidity();
  t = dht.readTemperature();   // Celsius
  return !(isnan(t) || isnan(h));
#endif
}

void postTelemetry(float t, float h) {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[POST] Skipped: no WiFi");
    return;
  }

  char body[160];
  snprintf(body, sizeof(body),
           "{\"device_id\":\"%s\",\"temperature_c\":%.2f,\"humidity_pct\":%.2f}",
           IOT_LAB_DEVICE_ID, t, h);

  const char* key = IOT_LAB_API_KEY;
#if TEST_INVALID_KEY
  key = "nil_this_is_a_wrong_key";
#endif

  WiFiClientSecure client;
  client.setInsecure();   // OK for lab learning; no certificate pinning

  HTTPClient http;
  http.setTimeout(10000);
  if (!http.begin(client, TELEMETRY_URL)) {
    Serial.println("[POST] http.begin() failed");
    return;
  }
  http.addHeader("Content-Type", "application/json");
  http.addHeader("X-Iot-Lab-Key", key);

  Serial.printf("[POST] %s\n", body);
  int code = http.POST((uint8_t*)body, strlen(body));

  if (code == 200 || code == 202) {
    Serial.printf("[POST] SUCCESS HTTP %d\n", code);
  } else if (code == 401 || code == 403) {
    Serial.printf("[POST] HTTP %d - invalid/inactive API key (loop continues)\n", code);
  } else if (code > 0) {
    Serial.printf("[POST] HTTP %d\n", code);
  } else {
    Serial.printf("[POST] Connection error: %s\n", http.errorToString(code).c_str());
  }

  if (code > 0) {
    Serial.println("[POST] Response: " + http.getString());
  }
  http.end();
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n=== Nexforz IoT Lab Telemetry ===");
  dht.begin();
  connectWiFi();
  lastSend = millis() - SAMPLE_MS;   // send the first reading immediately
}

void loop() {
  connectWiFi();

  if (millis() - lastSend >= SAMPLE_MS) {
    lastSend = millis();
    float t, h;
    if (readSensor(t, h)) {
      Serial.printf("Temp: %.2f C | Humidity: %.2f %%\n", t, h);
      postTelemetry(t, h);
    } else {
      Serial.println("DHT22 read failed - check wiring");
    }
  }
  delay(100);
}
