#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include "secrets.h"

#define LED_PIN 26   // external LED = simulated valve

const char* CMD_TOPIC    = "nexforz/bench/devika/cmd";
const char* STATUS_TOPIC = "nexforz/bench/devika/status";

const int DEFAULT_SECONDS = 10;
const int MAX_SECONDS = 60;

WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);

bool valveOpen = false;
unsigned long valveStart = 0;
unsigned long valveDuration = 0;
unsigned long lastRetry = 0;

void setValve(bool on, const char* reason) {
  digitalWrite(LED_PIN, on ? HIGH : LOW);
  valveOpen = on;
  Serial.printf("VALVE %s (%s)\n", on ? "OPEN" : "CLOSED", reason);
  if (mqtt.connected()) mqtt.publish(STATUS_TOPIC, on ? "OPEN" : "CLOSED");
}

void onMessage(char* topic, byte* payload, unsigned int length) {
  Serial.printf("RX [%s] %.*s\n", topic, (int)length, (const char*)payload);

  if (length > 200) { Serial.println("Rejected: too long"); return; }

  JsonDocument doc;
  if (deserializeJson(doc, payload, length)) { Serial.println("Rejected: bad JSON"); return; }
  if (!doc["cmd"].is<const char*>()) { Serial.println("Rejected: no cmd"); return; }

  String cmd = doc["cmd"].as<const char*>();

  if (cmd == "IRRIGATE") {
    int secs = doc["seconds"] | DEFAULT_SECONDS;
    secs = constrain(secs, 1, MAX_SECONDS);
    valveDuration = secs * 1000UL;
    valveStart = millis();
    setValve(true, "IRRIGATE command");
  } else if (cmd == "STOP") {
    setValve(false, "STOP command");
  } else {
    Serial.println("Rejected: unknown cmd");
  }
}

void keepConnected() {
  if (WiFi.status() == WL_CONNECTED && mqtt.connected()) return;

  if (valveOpen) setValve(false, "connection lost");
  if (millis() - lastRetry < 3000) return;
  lastRetry = millis();

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Waiting for WiFi...");
    WiFi.reconnect();
    return;
  }

  if (mqtt.connect("devika-esp32")) {
    mqtt.subscribe(CMD_TOPIC);
    Serial.println("MQTT connected and subscribed");
  } else {
    Serial.printf("MQTT failed, state=%d\n", mqtt.state());
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  setValve(false, "boot");

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  mqtt.setServer(MQTT_BROKER, 1883);
  mqtt.setCallback(onMessage);
}

void loop() {
  keepConnected();
  mqtt.loop();
  if (valveOpen && millis() - valveStart >= valveDuration) {
    setValve(false, "timer finished");
  }
}
