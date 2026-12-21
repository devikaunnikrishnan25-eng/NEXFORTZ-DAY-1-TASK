# IoT Lab Integration (Day 7)

Documentation for sending telemetry from an ESP32 to the Nexforz IoT Learning Lab over HTTPS.

## 1. Portal and endpoint

| Item | Value |
|------|-------|
| Portal | https://careers.nexforz.com/portal/iot-lab |
| Telemetry endpoint | `POST https://careers.nexforz.com/api/iot-lab/v1/telemetry` |
| Auth header | `X-Iot-Lab-Key` (personal `nil_...` key from IoT Lab → My Instance) |
| Content type | `application/json` |
| Device ID | `bench-ZEL-82GYR` (shown on IoT Lab → HTTP / HTTPS) |
| Sampling interval | 60 seconds (polyhouse bench policy) |
| Success codes | 202 (accepted) or 200 |

The API key is never stored in this repo. It lives only in `secrets.h`, which is ignored by Git. The repo contains `secrets.h.example` with placeholders.

## 2. Field mapping

| Source | JSON field | Unit | Status |
|--------|------------|------|--------|
| DHT22 temperature | `temperature_c` | °C | Sent |
| DHT22 humidity | `humidity_pct` | % | Sent |
| Lab bench namespace | `device_id` | text | Sent |
| Soil moisture sensor | `soil_moisture_pct` | % | Optional, not wired |
| CO₂ sensor | `co2_ppm` | ppm | Optional, not wired |

## 3. Request and response

Request body sent by the ESP32:

```json
{"device_id":"bench-ZEL-82GYR","temperature_c":25.80,"humidity_pct":69.60}
```

Response from the server on success (HTTP 202):

```json
{"status":"accepted","protocol":"HTTPS","id":3107,"recorded_at":"2026-12-20T14:54:02+05:30"}
```

Response from the server with a wrong key (HTTP 403):

```json
{"message":"Invalid or inactive IoT lab API key."}
```

## 4. Hardware wiring

| DHT22 pin | ESP32 pin |
|-----------|-----------|
| VCC | 3V3 |
| DATA | GPIO 4 |
| GND | GND |

A bare 4-pin DHT22 needs a 10k pull-up resistor between DATA and VCC. A 3-pin module has one built in.

## 5. Firmware behaviour

| Step | What the sketch does |
|------|----------------------|
| 1 | Connects to WiFi (2.4 GHz) and prints the IP address |
| 2 | Reads the DHT22, or creates simulated values if `SIMULATE_SENSOR` is `1` |
| 3 | Builds the JSON body with `snprintf` |
| 4 | Sends the HTTPS POST with the `X-Iot-Lab-Key` header using `HTTPClient` |
| 5 | Prints the HTTP code and the server reply to the Serial Monitor (115200 baud) |
| 6 | Waits 60 seconds using `millis()` and repeats; the loop never stops on an error |

Compile-time switches at the top of the sketch:

| Switch | Value | Effect |
|--------|-------|--------|
| `SIMULATE_SENSOR` | `1` | Sends fake values (used when the DHT22 is not wired) |
| `SIMULATE_SENSOR` | `0` | Reads the real DHT22 |
| `TEST_INVALID_KEY` | `1` | Sends a wrong key to test error handling |
| `TEST_INVALID_KEY` | `0` | Normal operation with the real key |

## 6. Responses observed

| HTTP code | Meaning | When it happened | Logged on Serial |
|-----------|---------|------------------|------------------|
| 202 | Reading accepted | Normal operation with the real key (record ids 3107 to 3112) | `SUCCESS HTTP 202` |
| 403 | Invalid or inactive API key | Test with `TEST_INVALID_KEY 1` | `HTTP 403 - invalid/inactive API key (loop continues)` |

The task description mentions 401 for an invalid key. This server returned **403**, so the sketch treats both 401 and 403 as an invalid-key error and logs them clearly.

## 7. Tests performed

| # | Test | Result |
|---|------|--------|
| 1 | Normal POST with the real key | HTTP 202, `"status":"accepted"` |
| 2 | Portal dashboard check | Sample count went up; Temperature and Humidity cards showed the latest values matching the Serial log (25.8 °C, 69.6 %) |
| 3 | Invalid key test | HTTP 403 logged; the board did not crash and the next cycle ran |
| 4 | Recovery after the test | Flag set back to `0`; next POST returned HTTP 202 (id 3112) |

Screenshots:

![Serial Monitor showing HTTP 202](../images/day7-serial-202.png)

![IoT Lab dashboard](../images/day7-dashboard.png)

![Serial Monitor showing HTTP 403 and recovery](../images/day7-serial-403.png)

## 8. Verification checklist

- [x] IoT Lab instance provisioned; API key stored only in `secrets.h`
- [x] Successful POST returns 202 in the Serial log
- [x] IoT Lab dashboard shows new temperature and humidity values
- [x] Invalid key tested; error logged without crashing the loop (server returned 403)
- [x] This file lists the field mapping and portal URL

## 9. Troubleshooting

| Problem | Likely cause | Fix |
|---------|--------------|-----|
| 401 or 403 with the real key | Key copied with a space, or access not granted | Re-copy the key from My Instance; ask the manager to confirm IoT Lab access |
| 400 or 422 | Field names or `device_id` do not match | Compare with the portal's Code & Connect example |
| `DHT22 read failed` | Wiring or pin issue | Check DATA on GPIO 4 and the pull-up resistor |
| Negative HTTP code | WiFi or TLS problem | Check the network is 2.4 GHz and re-upload |
| `WiFi failed` | Wrong WiFi name or password | Fix `secrets.h` and re-upload |
| `DHT.h: No such file` | Library missing | Install DHT sensor library and Adafruit Unified Sensor |

## 10. Notes and limitations

- The DHT22 was not wired for the recorded tests, so values were simulated with `SIMULATE_SENSOR 1`. The WiFi connection, HTTPS request, API key header and server responses were real.
- The sketch uses `client.setInsecure()`, which skips certificate validation. This is acceptable for the learning lab but should not be used in production.
- Day 8 extends this work to structured SensorBundles.
