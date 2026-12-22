#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>   // use version 6.21.x
#include <DHT.h>
#include <time.h>
#include "secrets.h"       // WIFI_SSID, WIFI_PASS, API_KEY (copy secrets.h.example)

// ---------- Settings ----------
const char* API_URL = "https://careers.nexforz.com/api/iot-lab/v1/telemetry";
const char* NODE_ID = "node-devika-01";

const bool UPLOAD_ENABLED       = true;   // false = serial only, true = also POST to the cloud
const bool USE_SIMULATED_SENSOR = false;  // true = fake readings if the DHT is not working
// ------------------------------

#define DHTPIN         4
#define DHTTYPE        DHT22     // change to DHT11 if your sensor is blue
#define FW_VERSION     "1.0.0"
#define SCHEMA_VERSION 1
#define MAX_PAYLOAD    512

DHT dht(DHTPIN, DHTTYPE);

// ---------- Validation: rejects incomplete or out-of-range bundles ----------
bool validateBundle(JsonDocument& doc, String& err) {
  const char* required[] = {"schema_version", "node_id", "fw_version",
                            "ts", "temp_c", "humidity_pct", "time_valid"};
  for (auto key : required) {
    if (!doc.containsKey(key) || doc[key].isNull()) {
      err = String("missing field: ") + key;
      return false;
    }
  }
  if (doc["schema_version"].as<int>() != SCHEMA_VERSION) {
    err = "bad schema_version";
    return false;
  }
  float t = doc["temp_c"].as<float>();
  float h = doc["humidity_pct"].as<float>();
  if (t < -40 || t > 80) { err = "temp_c out of range"; return false; }
  if (h < 0 || h > 100)  { err = "humidity_pct out of range"; return false; }
  return true;
}

// ---------- Build one SensorBundle ----------
void buildBundle(JsonDocument& doc, float t, float h) {
  time_t now = time(nullptr);
  bool timeOk = now > 1700000000;            // true only after NTP sync

  doc["schema_version"] = SCHEMA_VERSION;
  doc["node_id"]        = NODE_ID;
  doc["fw_version"]     = FW_VERSION;
  doc["ts"]             = timeOk ? (long)now : 0L;
  doc["temp_c"]         = roundf(t * 10.0f) / 10.0f;   // 1 decimal place
  doc["humidity_pct"]   = roundf(h * 10.0f) / 10.0f;
  doc["time_valid"]     = timeOk;
}

// ---------- Read sensor (or simulate) ----------
bool readSensor(float& t, float& h) {
  if (USE_SIMULATED_SENSOR) {
    t = 24.0 + (random(0, 60) / 10.0);    // 24.0 to 29.9
    h = 55.0 + (random(0, 200) / 10.0);   // 55.0 to 74.9
    return true;
  }
  for (int i = 0; i < 3; i++) {
    t = dht.readTemperature();
    h = dht.readHumidity();
    if (!isnan(t) && !isnan(h)) return true;
    delay(2100);                           // DHT needs about 2 s between reads
  }
  return false;
}

// ---------- Round-trip + reject tests ----------
void runRoundTripTest() {
  Serial.println("\n=== ROUND-TRIP TEST ===");

  StaticJsonDocument<256> a;
  buildBundle(a, 24.36, 61.04);

  char buf[MAX_PAYLOAD];
  size_t n = serializeJson(a, buf, sizeof(buf));
  Serial.print("Serialized: ");
  Serial.println(buf);
  Serial.print("Payload size: ");
  Serial.print(n);
  Serial.print(" bytes (limit ");
  Serial.print(MAX_PAYLOAD);
  Serial.println(")");

  StaticJsonDocument<256> b;
  DeserializationError e = deserializeJson(b, buf);

  bool ok = !e
    && b["schema_version"].as<int>() == a["schema_version"].as<int>()
    && String(b["node_id"].as<const char*>()) == String(a["node_id"].as<const char*>())
    && String(b["fw_version"].as<const char*>()) == String(a["fw_version"].as<const char*>())
    && b["ts"].as<long>() == a["ts"].as<long>()
    && fabs(b["temp_c"].as<float>() - a["temp_c"].as<float>()) < 0.05
    && fabs(b["humidity_pct"].as<float>() - a["humidity_pct"].as<float>()) < 0.05
    && b["time_valid"].as<bool>() == a["time_valid"].as<bool>();

  if (ok) Serial.println("ROUND-TRIP: PASS");
  else    Serial.println("ROUND-TRIP: FAIL");

  // Reject test: remove a required field
  StaticJsonDocument<256> bad;
  buildBundle(bad, 24.3, 61.0);
  bad.remove("temp_c");
  String err;
  bool rejected = !validateBundle(bad, err);
  if (rejected) Serial.println("REJECT TEST: PASS (" + err + ")");
  else          Serial.println("REJECT TEST: FAIL");

  // Reject test: out-of-range value
  StaticJsonDocument<256> bad2;
  buildBundle(bad2, 150.0, 61.0);
  String err2;
  bool rejected2 = !validateBundle(bad2, err2);
  if (rejected2) Serial.println("RANGE TEST: PASS (" + err2 + ")");
  else           Serial.println("RANGE TEST: FAIL");

  Serial.println("=======================\n");
}

// ---------- Upload ----------
void postBundle(const char* payload) {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi not connected, skipping upload");
    return;
  }
  WiFiClientSecure client;
  client.setInsecure();                      // lab testing only
  HTTPClient http;
  http.begin(client, API_URL);
  http.addHeader("Content-Type", "application/json");
  http.addHeader("X-Iot-Lab-Key", API_KEY);
  int code = http.POST((uint8_t*)payload, strlen(payload));
  Serial.print("HTTP status: ");
  Serial.println(code);
  Serial.println(http.getString());          // lab's reply
  http.end();
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  dht.begin();
  randomSeed(micros());

  if (UPLOAD_ENABLED) {
    WiFi.begin(WIFI_SSID, WIFI_PASS);
    Serial.print("Connecting WiFi");
    unsigned long start = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - start < 20000) {
      delay(500);
      Serial.print(".");
    }
    if (WiFi.status() == WL_CONNECTED) {
      Serial.println(" connected");
      configTime(19800, 0, "pool.ntp.org");  // IST = UTC+5:30
      start = millis();
      while (time(nullptr) < 1700000000 && millis() - start < 10000) delay(500);
    } else {
      Serial.println(" FAILED, uploads will be skipped");
    }
  }

  runRoundTripTest();
}

void loop() {
  float t, h;
  if (!readSensor(t, h)) {
    Serial.println("Sensor read failed, bundle rejected");
    delay(5000);
    return;
  }

  StaticJsonDocument<256> doc;
  buildBundle(doc, t, h);

  String err;
  if (!validateBundle(doc, err)) {
    Serial.println("REJECTED: " + err);
    delay(5000);
    return;
  }

  char payload[MAX_PAYLOAD];
  size_t n = serializeJson(doc, payload, sizeof(payload));
  Serial.println(payload);                   // compact JSON, matches schema doc
  Serial.print("Size: ");
  Serial.print(n);
  Serial.println(" bytes");

  if (UPLOAD_ENABLED) postBundle(payload);

  delay(10000);
}
