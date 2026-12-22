
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

// WiFi credentials
const char* ssid = "YOUR_WIFI_NAME";
const char* password = "YOUR_WIFI_PASSWORD";

// IoT Lab API details
const char* apiURL =
"https://careers.nexforz.com/api/iot-lab/v1/telemetry/latest";

const char* apiKey = "YOUR_IOT_LAB_API_KEY";

// Hardware configuration
#define LED_PIN 5

// Polling interval: 30 seconds
const unsigned long pollingInterval = 30000;
unsigned long previousMillis = 0;

void connectWiFi() {
  Serial.println();
  Serial.print("Connecting to WiFi");

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("WiFi Connected!");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());
}

void fetchTelemetry() {

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi disconnected!");
    return;
  }

  HTTPClient http;

  Serial.println("\nFetching latest telemetry...");

  http.begin(apiURL);
  http.addHeader("X-Iot-Lab-Key", apiKey);

  int httpCode = http.GET();

  Serial.print("HTTP Status Code: ");
  Serial.println(httpCode);

  if (httpCode == HTTP_CODE_OK) {

    String payload = http.getString();

    Serial.println("API Response:");
    Serial.println(payload);

    // Parse JSON
    JsonDocument doc;

    DeserializationError error =
      deserializeJson(doc, payload);

    if (error) {
      Serial.print("JSON Parsing Failed: ");
      Serial.println(error.c_str());
      http.end();
      return;
    }

    // Extract latest telemetry
    JsonObject latest = doc["latest"];

    float temperature = latest["temperature_c"] | NAN;
    float humidity = latest["humidity_pct"] | NAN;

    Serial.println("\nParsed Telemetry:");

    Serial.print("Temperature: ");
    Serial.print(temperature);
    Serial.println(" °C");

    Serial.print("Humidity: ");
    Serial.print(humidity);
    Serial.println(" %");

    // Irrigation control
    if (!isnan(humidity)) {

      if (humidity < 40.0) {
        digitalWrite(LED_PIN, HIGH);
        Serial.println("Irrigation Required: LED ON");
      }
      else {
        digitalWrite(LED_PIN, LOW);
        Serial.println("Humidity Sufficient: LED OFF");
      }
    }

  }
  else {
    Serial.println("Failed to fetch telemetry!");
    Serial.println(http.errorToString(httpCode));
  }

  http.end();
}

void setup() {

  Serial.begin(115200);

  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  connectWiFi();

  // Fetch immediately after connecting
  fetchTelemetry();

  previousMillis = millis();
}

void loop() {

  if (millis() - previousMillis >= pollingInterval) {

    previousMillis = millis();

    fetchTelemetry();
  }
}
