# Day 9 – IoT Telemetry Read API & Humidity-Based Irrigation Control

## 1. Overview

Day 9 focused on retrieving telemetry data from the Nexforz IoT Lab server using HTTP GET requests and processing the received data on the ESP32. While previous tasks involved collecting sensor readings and uploading them to the IoT Lab server, this session focused on the reverse process: retrieving stored telemetry data from the server.

The ESP32 communicates with the Nexforz IoT Lab API through a Wi-Fi connection. The latest temperature and humidity readings are retrieved using the `/telemetry/latest` endpoint. The received JSON response is then processed using the ArduinoJson library to extract the required sensor values.

To demonstrate the practical application of the retrieved data, an LED-based irrigation control system was implemented. The ESP32 compares the received humidity value with a predefined threshold of 40%. Depending on the humidity level, the LED is automatically switched ON or OFF to indicate whether irrigation is required.

The system also uses periodic HTTP polling at an interval of 30 seconds to retrieve updated telemetry readings.

## 2. Objectives

- Establish communication between the ESP32 and the Nexforz IoT Lab server.
- Retrieve the latest telemetry data using HTTP GET requests.
- Authenticate API requests using the `X-Iot-Lab-Key` header.
- Parse JSON responses using the ArduinoJson library.
- Extract temperature and humidity values from the received JSON data.
- Retrieve historical humidity readings using the telemetry series endpoint.
- Implement humidity-based LED control to simulate an automatic irrigation system.
- Configure periodic API polling at 30-second intervals.
- Understand the differences between HTTP polling and MQTT-based communication.

## 3. Hardware Components Required

| Component | Quantity |
|---|---:|
| ESP32 WROOM-32D Development Board | 1 |
| LED | 1 |
| 330Ω Resistor | 1 |
| Breadboard | 1 |
| Male-to-Male Jumper Wires | As required |
| USB Data Cable | 1 |

## 4. Hardware Connections

An LED was connected to the ESP32 to represent the irrigation indicator. GPIO 5 was selected as the output pin for controlling the LED.

### Connection Details

| ESP32 Pin | Component | Connection |
|---|---|---|
| GPIO 5 | 330Ω Resistor | Connected in series with the LED anode |
| GND | LED Cathode | Connected to ground |

The resistor was used to limit the current flowing through the LED and protect both the LED and ESP32 GPIO pin.

### Hardware Testing

Before implementing the API communication, the LED connection was tested independently using a simple Arduino program.

The test program switched the LED ON for one second and OFF for one second continuously.

This confirmed that:
- The LED was functioning correctly.
- The GPIO 5 output was working.
- The hardware connections were correct.
- The ESP32 could successfully control the external LED.

After successful testing, the same LED connection was retained for the humidity-based irrigation control implementation.

## 5. Software Requirements

The following software and libraries were used:

- Arduino IDE 2.3.9
- ESP32 Board Package
- ArduinoJson Library by Benoit Blanchon
- Wi-Fi library (`WiFi.h`)
- HTTP Client library (`HTTPClient.h`)
- Nexforz IoT Lab API Key

The ArduinoJson library was installed through the Arduino IDE Library Manager.

### Libraries Included

```cpp
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
```

**WiFi.h:** Establishes a wireless connection between the ESP32 and the Wi-Fi network.

**HTTPClient.h:** Allows the ESP32 to send HTTP/HTTPS requests and receive responses from the IoT Lab server.

**ArduinoJson.h:** Deserializes the received JSON response and extracts the required telemetry values.

## 6. API Configuration and Testing

Before implementing API communication in the ESP32, the available endpoints were tested using the API Explorer provided in the Nexforz IoT Learning Platform.

The API Explorer was accessed through:

IoT Lab → API Explorer

This allowed the API responses to be examined before integrating them into the firmware.

### 6.1 Latest Telemetry Endpoint

The following endpoint was used to retrieve the most recent sensor readings:

```http
GET /api/iot-lab/v1/telemetry/latest
```

The complete API URL is:

```text
https://careers.nexforz.com/api/iot-lab/v1/telemetry/latest
```

The request requires authentication through the following HTTP header:

```text
X-Iot-Lab-Key: YOUR_API_KEY
```

The API successfully returned the following JSON response:

```json
{
  "latest": {
    "temperature_c": 25.1,
    "humidity_pct": 66.7
  },
  "hint": "Same JSON your Python/React/Grafana tools receive."
}
```

The response contains the latest temperature and humidity readings stored on the IoT Lab server.

### 6.2 Telemetry Series Endpoint

The second endpoint was tested to retrieve historical telemetry readings for a selected field.

```http
GET /api/iot-lab/v1/telemetry/series?field=humidity_pct&limit=24
```

The endpoint used was:

```text
https://careers.nexforz.com/api/iot-lab/v1/telemetry/series
```

The field was selected as `humidity_pct`, and the limit was set to 24 readings.

The API successfully returned:

- Field name: `humidity_pct`
- Labels: 24 corresponding timestamps
- Values: 24 historical humidity readings
- Count: 24

The response contained separate arrays for labels and values. Each timestamp corresponded to its respective humidity reading.

This endpoint was tested successfully through the IoT Lab API Explorer.

## 7. ESP32 Firmware Implementation

After verifying the API responses, the complete firmware was developed using Arduino IDE.

The ESP32 program was designed to perform the following operations:

### 7.1 Wi-Fi Connection

The ESP32 was configured with the Wi-Fi SSID and password.

Using the `WiFi.begin()` function, the board establishes a wireless connection. The program continuously checks the connection status until the ESP32 successfully connects to the network.

After connecting, the IP address is displayed on the Serial Monitor.

### 7.2 HTTP GET Request

The `HTTPClient` library was used to establish communication with the Nexforz IoT Lab server.

The ESP32 sends an HTTP GET request to the latest telemetry endpoint.

The API key is included in the request header using:

```cpp
http.addHeader("X-Iot-Lab-Key", apiKey);
```

The GET request is executed using:

```cpp
int httpCode = http.GET();
```

The returned HTTP status code is displayed on the Serial Monitor.

An HTTP status code of 200 indicates that the request was successful.

### 7.3 Receiving the JSON Response

After receiving a successful response, the ESP32 retrieves the response body using:

```cpp
String payload = http.getString();
```

The response is stored as a string containing the JSON data returned by the server.

### 7.4 JSON Parsing Using ArduinoJson

The ArduinoJson library is used to deserialize the received JSON response.

```cpp
JsonDocument doc;

DeserializationError error = deserializeJson(doc, payload);
```

The program checks whether JSON parsing was successful before accessing the received values.

The latest telemetry object is accessed using:

```cpp
JsonObject latest = doc["latest"];
```

The temperature and humidity values are extracted using:

```cpp
float temperature = latest["temperature_c"] | NAN;

float humidity = latest["humidity_pct"] | NAN;
```

The extracted values are then displayed on the Serial Monitor.

The fallback value `NAN` is used when a field is unavailable, preventing the irrigation logic from operating on a missing humidity value.

### 7.5 Humidity-Based Irrigation Control

An LED connected to GPIO 5 was used to simulate an irrigation indicator.

A humidity threshold of 40% was selected for the demonstration.

The control logic is:

| Humidity Condition | LED Status | Interpretation |
|---|---|---|
| Humidity below 40% | ON | Irrigation required |
| Humidity 40% or above | OFF | Irrigation not required |

The implementation uses the following logic:

```cpp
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
```

This demonstrates how retrieved telemetry data can be used to control an external output automatically.

The LED is only a visual indicator for the irrigation system. No physical water pump was connected.

### 7.6 Periodic HTTP Polling

The ESP32 was configured to retrieve telemetry data at regular intervals of 30 seconds.

The polling interval was defined as:

```cpp
const unsigned long pollingInterval = 30000;
```

The `millis()` function was used to determine when the next API request should be sent.

This avoids using a long blocking delay in the main loop and allows the ESP32 to continue executing other operations between polling cycles.

The latest telemetry is fetched immediately after the Wi-Fi connection is established. Subsequent requests are sent every 30 seconds.

## 8. Experimental Results

The firmware was successfully uploaded to the ESP32 Dev Module using Arduino IDE 2.3.9.

The Serial Monitor was configured with a baud rate of 115200.

The ESP32 successfully connected to the IoT Lab server and retrieved the latest telemetry readings.

### Observed Serial Monitor Output

```text
Fetching latest telemetry...

HTTP Status Code: 200

API Response:
{"latest":{"temperature_c":25.1,
"humidity_pct":66.7,
"last_seen_at":"2026-12-22T16:48:03+05:30",
"last_protocol":"HTTPS",
"last_device_id":null}

Parsed Telemetry:

Temperature: 25.10 °C

Humidity: 66.70 %

Humidity Sufficient: LED OFF
```

### Result Analysis

The following results were observed during testing:

| Parameter | Observed Result |
|---|---|
| HTTP Status Code | 200 |
| Temperature | 25.10 °C |
| Humidity | 66.70% |
| Humidity Threshold | 40% |
| LED Output | OFF |
| Polling Interval | 30 seconds |
| Communication Protocol | HTTPS |

Since the received humidity value was 66.7%, which is greater than the predefined threshold of 40%, the ESP32 correctly switched OFF the LED.

The successful HTTP response and correct extraction of the JSON values confirmed that communication between the ESP32 and the IoT Lab server was functioning properly.

## 9. HTTP Polling vs MQTT Push

An important concept explored during Day 9 was the difference between HTTP polling and MQTT-based communication.

### HTTP Polling

In HTTP polling, the ESP32 periodically sends requests to the server to check whether updated telemetry data is available.

In this implementation, the ESP32 sends a GET request every 30 seconds.

**Advantages:**
- Simple request-response communication.
- Easy to implement and debug.
- Suitable for periodic telemetry retrieval.
- Does not require maintaining an MQTT subscription.

**Limitations:**
- Repeated requests are required even when data has not changed.
- Updates may not be received immediately.
- Frequent polling can increase network traffic.

### MQTT Push

MQTT uses a publish-subscribe communication model.

Instead of repeatedly requesting data, the ESP32 subscribes to a particular MQTT topic. Whenever a publisher sends a new message to that topic, the subscribed device can receive the update.

**Advantages:**
- Suitable for real-time telemetry and command delivery.
- Avoids repeated polling requests.
- Generally provides lower message-delivery latency.
- Efficient for continuous communication.

