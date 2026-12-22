# Day 9 – IoT Telemetry Read API & Irrigation Control

## Objective

The objective of Day 9 is to retrieve telemetry data from the Nexforz IoT Lab server using HTTP GET requests and process the received JSON response using the ArduinoJson library. The ESP32 fetches the latest temperature and humidity readings using the IoT Lab API and controls an LED based on a predefined humidity threshold, simulating an automatic irrigation system.

## Components Required

- ESP32 WROOM-32D Development Board
- LED
- 330Ω Resistor
- Breadboard
- Jumper Wires
- USB Cable

## Hardware Connections

| ESP32 Pin | Component | Connection |
|---|---|---|
| GPIO 5 | LED | Through 330Ω resistor to LED anode |
| GND | LED | LED cathode connected to GND |

## Software Requirements

- Arduino IDE
- ArduinoJson Library by Benoit Blanchon
- Wi-Fi Connection
- Nexforz IoT Lab API Key

## API Endpoints

**1. Latest Telemetry**

```http
GET /api/iot-lab/v1/telemetry/latest
```

Retrieves the latest available temperature and humidity readings from the IoT Lab server.

**2. Telemetry Series**

```http
GET /api/iot-lab/v1/telemetry/series?field=humidity_pct&limit=24
```

Retrieves the historical humidity readings along with their corresponding time labels.

Both endpoints require authentication using the `X-Iot-Lab-Key` HTTP header.

## Methodology

1. The ESP32 connects to the Wi-Fi network using the configured SSID and password.
2. An HTTP GET request is sent to the IoT Lab latest telemetry endpoint.
3. The IoT Lab API key is included in the request header for authentication.
4. The server returns telemetry data in JSON format.
5. ArduinoJson is used to deserialize the JSON response and extract the `temperature_c` and `humidity_pct` values from the `latest` object.
6. The extracted humidity value is compared with a predefined threshold of 40%.
7. If humidity is below 40%, the LED connected to GPIO 5 turns ON, indicating that irrigation is required.
8. If humidity is 40% or above, the LED turns OFF, indicating sufficient humidity.
9. The ESP32 repeats the HTTP request at a polling interval of 30 seconds.
10. The received readings, HTTP status code and irrigation status are displayed on the Serial Monitor.

## Experimental Results

The API successfully returned the latest telemetry values.

| Parameter | Received Value |
|---|---:|
| Temperature | 25.1 °C |
| Humidity | 66.7% |
| HTTP Status Code | 200 |
| Polling Interval | 30 seconds |
| Irrigation Indicator | LED OFF |

The humidity series endpoint was also tested successfully through the IoT Lab API Explorer, returning 24 historical humidity readings with corresponding labels and values.

## Polling vs MQTT Push

| HTTP Polling | MQTT Push |
|---|---|
| ESP32 periodically requests data from the server. | Data is delivered when a new message is published to a subscribed topic. |
| Repeated HTTP requests are required. | No repeated polling requests are needed. |
| Introduces request-response latency. | Generally provides lower message-delivery latency. |
| Suitable for periodic telemetry retrieval. | Suitable for real-time updates and command delivery. |

**When to prefer MQTT Subscribe:** MQTT subscription is preferable when the ESP32 needs immediate updates or commands without continuously requesting the server. HTTP polling is suitable when periodic readings are sufficient.

## Conclusion

Day 9 successfully demonstrated bidirectional telemetry communication using the Nexforz IoT Lab platform. The ESP32 retrieved the latest telemetry data through HTTP GET requests, parsed the JSON response using ArduinoJson and implemented humidity-based LED control to simulate an automatic irrigation system. The telemetry series endpoint was also verified using the API Explorer. A polling interval of 30 seconds was configured to periodically retrieve updated readings.

