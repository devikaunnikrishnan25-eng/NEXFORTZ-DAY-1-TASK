# Day 7: HTTPS Telemetry to Nexforz IoT Lab

An ESP32 posts temperature and humidity readings as JSON to the Nexforz IoT Learning Lab over HTTPS every 60 seconds.

## Objective

Phase 2, Task 4: send temperature and humidity data to the Nexforz IoT Lab using `POST /api/iot-lab/v1/telemetry`, authenticate with a personal API key in the `X-Iot-Lab-Key` header, and log the HTTP response codes to the Serial Monitor.

## Hardware

- ESP32 Dev Module
- DHT22 temperature and humidity sensor (see the Notes section)
- USB cable
- 2.4 GHz WiFi network

## Wiring

| DHT22 pin | ESP32 pin |
|-----------|-----------|
| VCC       | 3V3       |
| DATA      | GPIO 4    |
| GND       | GND       |

A bare 4-pin DHT22 also needs a 10k pull-up resistor between DATA and VCC. A 3-pin module already has one built in.

## How it works

1. The ESP32 connects to WiFi.
2. It reads temperature and humidity from the DHT22, or generates simulated values when `SIMULATE_SENSOR` is `1`.
3. It builds a JSON body with `device_id`, `temperature_c` and `humidity_pct`.
4. It sends an HTTPS POST with the `X-Iot-Lab-Key` header.
5. It prints the HTTP status code and the server's reply to the Serial Monitor, then waits 60 seconds and repeats.

## API details

| Item         | Value |
|--------------|-------|
| Endpoint     | `POST https://careers.nexforz.com/api/iot-lab/v1/telemetry` |
| Auth header  | `X-Iot-Lab-Key: nil_...` |
| Content type | `application/json` |
| Body fields  | `device_id`, `temperature_c`, `humidity_pct` (optional: `soil_moisture_pct`, `co2_ppm`) |
| Interval     | 60 seconds |
| Success      | HTTP 202 (or 200) |

Example body:

```json
{"device_id":"bench-ZEL-82GYR","temperature_c":25.80,"humidity_pct":69.60}
```

## Setup

1. Install the Arduino IDE and add ESP32 board support.
2. In Library Manager, install **DHT sensor library** (Adafruit) and **Adafruit Unified Sensor**.
3. Open `firmware/day7_https_telemetry/day7_https_telemetry.ino`.
4. In the same folder, copy `secrets.h.example` to a new file named `secrets.h`.
5. Fill in `secrets.h` with your WiFi name, WiFi password, your `nil_...` API key and your `device_id` from the IoT Lab portal (My Instance and HTTP / HTTPS pages).
6. Select **ESP32 Dev Module** under Tools → Board and choose the correct port.
7. Upload, then open the Serial Monitor at **115200 baud**.

Settings at the top of the sketch:

| Setting | Meaning |
|---------|---------|
| `SIMULATE_SENSOR` | `1` sends fake values, `0` reads the real DHT22 |
| `TEST_INVALID_KEY` | `1` sends a wrong key to test error handling, `0` is normal |

## Results

### Successful POST

The server accepts the reading with HTTP 202 and replies with `"status":"accepted"`.

![Serial Monitor showing HTTP 202](images/day7-serial-202.png)

### IoT Lab dashboard

The temperature and humidity values arrive on the portal dashboard.

![IoT Lab dashboard](images/day7-dashboard.png)

## Error handling test

I set `TEST_INVALID_KEY` to `1` to send a wrong API key. The server rejected it with **HTTP 403** and the message "Invalid or inactive IoT lab API key." The task description expects 401, but this server returns 403, so the sketch logs both 401 and 403 as an invalid key. The board did not crash and kept running. After I set the flag back to `0`, the next POST succeeded with HTTP 202.

![Serial Monitor showing HTTP 403 and recovery](images/day7-serial-403.png)

## Notes

- The DHT22 was not wired for these screenshots, so the values were simulated with `SIMULATE_SENSOR 1`. The WiFi connection, HTTPS POST, API key header and server responses are all real.
- Data is sent every 60 seconds to match the polyhouse bench policy.
- The sketch uses `client.setInsecure()`, which skips certificate checking. This is fine for a learning lab but not for production.

## Security

The API key is stored only in `secrets.h`, which is listed in `.gitignore` and never committed. This repo contains only `secrets.h.example` with placeholders.

## Author

Devika, B.Tech ECE, Sree Chitra Thirunal College of Engineering, Thiruvananthapuram. Nexforz IoT internship, Phase 2, Day 7.
