#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <DHT.h>
#include <time.h>
#include "secrets.h"

#define DHTPIN  4
#define DHTTYPE DHT22

const char* NODE_ID = "polyhouse-node-01";
const unsigned long PUBLISH_INTERVAL = 60000;   // 60 s

DHT dht(DHTPIN, DHTTYPE);
WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);

char topic[80];
unsigned long lastPublish = 0;
unsigned long lastAttempt = 0;
unsigned long backoff = 1000;
bool firstPublish = true;

void connectMQTT() {
  if (millis() - lastAttempt < backoff) return;
  lastAttempt = millis();

  Serial.print("MQTT connecting... ");
  if (mqtt.connect(NODE_ID)) {
    Serial.println("OK");
    backoff = 1000;
  } else {
    backoff = min(backoff * 2, 30000UL);
    Serial.printf("failed, rc=%d, retry in %lu s\n", mqtt.state(), backoff / 1000);
    lastAttempt = millis();
  }
}

void publishTelemetry() {
  float t = dht.readTemperature();
  float h = dht.readHumidity();
  if (isnan(t) || isnan(h)) {
    Serial.println("DHT read failed, skipping");
    return;
  }

  char ts[25] = "unsynced";
  struct tm now;
  if (getLocalTime(&now, 100)) {
    strftime(ts, sizeof(ts), "%Y-%m-%dT%H:%M:%SZ", &now);
  }

  // Match these field names to your Day 8 SensorBundle
  JsonDocument doc;
  doc["node_id"] = NODE_ID;
  doc["timestamp"] = ts;
  doc["temperature"] = t;
  doc["humidity"] = h;

  char payload[512];
  size_t len = serializeJson(doc, payload);

  bool ok = mqtt.publish(topic, payload);   // QoS 0
  Serial.printf("Publish %s (%u bytes): %s\n", ok ? "OK" : "FAILED", (unsigned)len, payload);
}

void setup() {
  Serial.begin(115200);
  dht.begin();

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi OK");
  Serial.printf("ESP32 IP: %s, broker: %s\n", WiFi.localIP().toString().c_str(), MQTT_BROKER);
  configTime(0, 0, "pool.ntp.org");   // UTC

  snprintf(topic, sizeof(topic), "nexforz/polyhouse/%s/telemetry", NODE_ID);
  mqtt.setServer(MQTT_BROKER, 1883);
  mqtt.setBufferSize(512);            // default is 256
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) return;

  if (!mqtt.connected()) {
    connectMQTT();
    return;
  }
  mqtt.loop();

  if (firstPublish || millis() - lastPublish >= PUBLISH_INTERVAL) {
    firstPublish = false;
    lastPublish = millis();
    publishTelemetry();
  }
}
