#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <DHT.h>
#include "secrets.h"

#define DHT_PIN 4
#define RELAY_LED_PIN 26          // LED stands in for the misting relay
#define NODE_ID "node-01"
#define BASE "nexforz/polyhouse/" NODE_ID

const char* TOPIC_TELEMETRY = BASE "/telemetry";
const char* TOPIC_CMD       = BASE "/command";
const char* TOPIC_ACK       = BASE "/command/ack";

WiFiClient wifi;
PubSubClient mqtt(wifi);
DHT dht(DHT_PIN, DHT22);

unsigned long intervalSec = 60;
unsigned long lastTelemetry = 0;
unsigned long lastRetry = 0, backoff = 1000;
unsigned long ledOnAt = 0;
bool ledOn = false;

// Single pending command, filled by the callback
char pending[256];
volatile bool hasPending = false;

// Idempotency table: last 10 command IDs (cleared on reboot)
String seen[10];
int seenNext = 0;

void onMessage(char* topic, byte* payload, unsigned int len) {
  if (hasPending || len >= sizeof(pending)) {
    Serial.println("Command dropped (busy or too long)");
    return;
  }
  memcpy(pending, payload, len);
  pending[len] = '\0';
  hasPending = true;
}

void sendAck(const char* id, const char* status, const char* msg) {
  JsonDocument doc;
  doc["command_id"] = id;
  doc["status"] = status;
  doc["message"] = msg;
  char out[200];
  serializeJson(doc, out);
  mqtt.publish(TOPIC_ACK, out);   // PubSubClient publishes at QoS 0 only
  Serial.printf("ACK: %s\n", out);
}

bool isDuplicate(const char* id) {
  for (String& s : seen) if (s == id) return true;
  return false;
}

void handleCommand() {
  Serial.printf("Command received: %s\n", pending);

  JsonDocument doc;
  if (deserializeJson(doc, pending)) { sendAck("unknown", "error", "invalid JSON"); return; }

  const char* id  = doc["command_id"] | "";
  const char* cmd = doc["cmd"] | "";
  if (strlen(id) == 0 || strlen(id) > 36) { sendAck("unknown", "error", "bad command_id"); return; }
  if (isDuplicate(id)) { Serial.println("Duplicate ignored"); return; }

  seen[seenNext] = id;
  seenNext = (seenNext + 1) % 10;

  if (strcmp(cmd, "set_interval") == 0) {
    long s = doc["seconds"] | 0L;
    if (s < 10 || s > 3600) { sendAck(id, "error", "seconds must be 10-3600"); return; }
    intervalSec = s;
    Serial.printf("Interval is now %lu s\n", intervalSec);
    sendAck(id, "ok", "interval updated");
  } else if (strcmp(cmd, "irrigate") == 0) {
    digitalWrite(RELAY_LED_PIN, HIGH);
    ledOn = true;
    ledOnAt = millis();
    sendAck(id, "ok", "misting on for 10 s");
  } else if (strcmp(cmd, "stop") == 0) {
    digitalWrite(RELAY_LED_PIN, LOW);
    ledOn = false;
    sendAck(id, "ok", "misting off");
  } else {
    sendAck(id, "error", "unknown cmd");
  }
}

void keepConnected() {
  if (WiFi.status() != WL_CONNECTED || mqtt.connected()) return;
  if (millis() - lastRetry < backoff) return;
  lastRetry = millis();
  if (mqtt.connect("nexforz-" NODE_ID)) {
    mqtt.subscribe(TOPIC_CMD, 1);
    Serial.println("MQTT connected, subscribed to command topic");
    backoff = 1000;
  } else {
    Serial.printf("MQTT failed, rc=%d\n", mqtt.state());
    backoff = min(backoff * 2, 30000UL);
  }
}

void publishTelemetry() {
  float t = dht.readTemperature();
  float h = dht.readHumidity();
  if (isnan(t) || isnan(h)) { Serial.println("DHT22 read failed"); return; }
  JsonDocument doc;
  doc["node_id"] = NODE_ID;
  doc["temperature_c"] = t;
  doc["humidity_pct"] = h;
  char out[200];
  serializeJson(doc, out);
  mqtt.publish(TOPIC_TELEMETRY, out);
  Serial.printf("Telemetry (every %lu s): %s\n", intervalSec, out);
}

void setup() {
  Serial.begin(115200);
  pinMode(RELAY_LED_PIN, OUTPUT);
  dht.begin();
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  mqtt.setServer(MQTT_BROKER, 1883);
  mqtt.setCallback(onMessage);
  mqtt.setBufferSize(512);
}

void loop() {
  keepConnected();
  mqtt.loop();

  if (hasPending) { handleCommand(); hasPending = false; }

  if (ledOn && millis() - ledOnAt >= 10000) {
    digitalWrite(RELAY_LED_PIN, LOW);
    ledOn = false;
    Serial.println("Misting off (timeout)");
  }

  if (mqtt.connected() && millis() - lastTelemetry >= intervalSec * 1000UL) {
    lastTelemetry = millis();
    publishTelemetry();
  }
}
