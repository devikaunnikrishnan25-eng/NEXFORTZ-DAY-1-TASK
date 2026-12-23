#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>
#include <ArduinoJson.h>
#include "secrets.h"

#define DHT_PIN 4
#define DHT_TYPE DHT22

const char* NODE_ID      = "node01";
const char* TOPIC_DATA   = "nexforz/bench/node01/telemetry";
const char* TOPIC_STATUS = "nexforz/bench/node01/status";

const unsigned long PUBLISH_MS    = 5000;
const unsigned long WIFI_RETRY_MS = 10000;
const unsigned long MQTT_RETRY_MS = 5000;

WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);
DHT dht(DHT_PIN, DHT_TYPE);

unsigned long lastPublish = 0;
unsigned long lastWifiTry = 0;
unsigned long lastMqttTry = 0;

void connectMqtt() {
  Serial.print("Connecting to broker... ");
  // Last Will: the broker publishes "offline" if the ESP32 disappears
  if (mqtt.connect("esp32-node01", TOPIC_STATUS, 1, true, "offline")) {
    Serial.println("connected");
    mqtt.publish(TOPIC_STATUS, "online", true);
  } else {
    Serial.print("failed, state = ");
    Serial.println(mqtt.state());
  }
}

void publishReading() {
  float t = dht.readTemperature();
  float h = dht.readHumidity();
  if (isnan(t) || isnan(h)) {
    Serial.println("DHT22 read failed, nothing sent");
    return;
  }

  JsonDocument doc;
  doc["node_id"]  = NODE_ID;
  doc["temp_c"]   = t;
  doc["humidity"] = h;
  doc["uptime_s"] = millis() / 1000;

  char payload[200];
  serializeJson(doc, payload, sizeof(payload));

  // PubSubClient always publishes with QoS 0
  if (mqtt.publish(TOPIC_DATA, payload)) {
    Serial.print("Sent: ");
    Serial.println(payload);
  } else {
    Serial.println("Publish failed");
  }
}

void setup() {
  Serial.begin(115200);
  dht.begin();
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  lastWifiTry = millis();
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
}

void loop() {
  unsigned long now = millis();

  if (WiFi.status() != WL_CONNECTED) {
    if (now - lastWifiTry >= WIFI_RETRY_MS) {
      lastWifiTry = now;
      Serial.println("Waiting for WiFi...");
      WiFi.disconnect();
      WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    }
    return;
  }

  if (!mqtt.connected()) {
    if (now - lastMqttTry >= MQTT_RETRY_MS) {
      lastMqttTry = now;
      connectMqtt();
    }
    return;
  }

  mqtt.loop();

  if (now - lastPublish >= PUBLISH_MS) {
    lastPublish = now;
    publishReading();
  }
}
