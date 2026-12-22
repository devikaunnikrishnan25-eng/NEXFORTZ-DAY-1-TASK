# Day 8: JSON Payload Design for Sensor Bundles

Part of the **Nexforz IoT Learning Lab**.

An ESP32 reads temperature and humidity from a DHT22 sensor, packs the readings into a
versioned JSON "SensorBundle" with ArduinoJson, validates it, and uploads it over HTTPS
to the Nexforz IoT Lab cloud.

## Why a structured bundle?

Flat query parameters are fine for quick tests, but MQTT and the cloud API expect one
structured message. A fixed schema means every later stage (MQTT in Day 12+, the Day 22
capstone) can rely on the same fields.

## Hardware

| Part | Connection |
|---|---|
| ESP32 Dev Module | USB to PC (COM port) |
| DHT22 DATA | GPIO 4 |
| DHT22 VCC | 3.3V |
| DHT22 GND | GND |

## Software

| Item | Version / note |
|---|---|
| Arduino IDE | 2.3.9 |
| ArduinoJson | 6.21.x (v7 removed `StaticJsonDocument`) |
| DHT sensor library | Adafruit |
| Adafruit Unified Sensor | Required by the DHT library |

## The SensorBundle schema (v1)

The full JSON Schema is in [`docs/payload_schema_v1.json`](docs/payload_schema_v1.json).

| Field | Type | Meaning |
|---|---|---|
| `schema_version` | integer | Always `1`, allows future changes without breaking readers |
| `node_id` | string | Unique name of this device |
| `fw_version` | string | Firmware version that produced the bundle |
| `ts` | integer | Unix time in seconds, `0` if the clock is not synced |
| `temp_c` | number | Temperature in °C, valid range -40 to 80 |
| `humidity_pct` | number | Relative humidity in %, valid range 0 to 100 |
| `time_valid` | boolean | `true` once NTP time sync has succeeded |

### Example bundle

```json
{"schema_version":1,"node_id":"node-devika-01","fw_version":"1.0.0","ts":1797837416,"temp_c":31.6,"humidity_pct":64.9,"time_valid":true}
```

This is serialized in compact form (no spaces or line breaks) to save bytes for MQTT later.

## How it works

1. `readSensor()` reads the DHT22 and retries 3 times if a read fails.
2. `buildBundle()` fills the JSON document, rounds values to 1 decimal place, and sets
   `time_valid` from the NTP clock.
3. `validateBundle()` rejects any bundle with a missing field, a wrong `schema_version`,
   or an out-of-range value. Rejected bundles are never uploaded.
4. `serializeJson()` writes the compact string, and the size is printed to Serial.
5. `postBundle()` sends it with an HTTPS POST to `/api/iot-lab/v1/telemetry`.

## Test results

| Checklist item | Result |
|---|---|
| Schema documented | `docs/payload_schema_v1.json` |
| Round-trip serialize/deserialize test | PASS |
| Payload size | 136 bytes (limit 512) |
| Missing field rejected | PASS (`missing field: temp_c`) |
| Out-of-range value rejected | PASS (`temp_c out of range`) |
| Cloud upload | HTTP 202 accepted |

Screenshots are in the [`screenshots`](screenshots) folder.

## Setup

1. Install the libraries listed above.
2. Open `day8_sensor_bundle.ino`.
3. Replace the placeholders in the `CHANGE ME` block:
   - `WIFI_SSID` and `WIFI_PASS`
   - `API_KEY` (from the lab's Code & Connect module)
4. Set `UPLOAD_ENABLED = false` to test over Serial only, or `true` to also upload.
5. Set `USE_SIMULATED_SENSOR = true` if you want fake readings without a DHT.
6. Select **ESP32 Dev Module** and your COM port, then upload.
7. Open Serial Monitor at **115200 baud**.

## Problems I hit and how I fixed them

| Problem | Cause | Fix |
|---|---|---|
| `Sensor read failed` | DHT wiring and sensor type | Rechecked wires, tested with a small DHT-only sketch |
| `expected '}' at end of input` | Code paste was cut off | Cleared the file and pasted again with the Copy button |
| HTTP 401 | Wrong API key header name | Changed the header to `X-Iot-Lab-Key` |

## What I learned

- A schema with `schema_version` lets the format change later without breaking readers.
- Validating before upload keeps bad data out of the cloud.
- Compact JSON keeps the payload far below the 512-byte MQTT buffer.
- The exact header name matters. A correct key with the wrong header still gives a 401.

## Next steps

- Publish the same bundle over MQTT (Day 12+).
- Reuse this schema in the Day 22 capstone.

## Author

Devika, B.Tech ECE, SCTCE Thiruvananthapuram <-- EDIT (add your GitHub or LinkedIn link if you like)
