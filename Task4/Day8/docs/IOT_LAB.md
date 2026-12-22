# IoT Lab Integration (Day 8)

## 1. Portal and endpoint
| Item | Value |
|------|-------|
| Portal | https://careers.nexforz.com/portal/iot-lab |
| Endpoint | POST https://careers.nexforz.com/api/iot-lab/v1/telemetry |
| Auth header | X-Iot-Lab-Key: nil_... |
| Content type | application/json |
| Device ID | node-devika-01 (sent as `node_id`) |
| Interval | 10 seconds |
| Success codes | 200, 201, 202 (202 observed) |

## 2. Field mapping
| Source | JSON field | Unit | Status |
|--------|-----------|------|--------|
| Constant in firmware | schema_version | none | Fixed at 1 |
| Constant in firmware | node_id | text | Fixed |
| Constant in firmware | fw_version | text | Fixed at 1.0.0 |
| ESP32 clock (NTP) | ts | Unix seconds | Real, 0 until synced |
| DHT22 | temp_c | °C | Real |
| DHT22 | humidity_pct | % | Real |
| ESP32 clock (NTP) | time_valid | true/false | Real |

The lab's sample uses `device_id` and `temperature_c`. The server accepted my field names
with HTTP 202. Whether the dashboard displays them: `[FILL IN]`.

## 3. Request and response
Request body (compact, 134 bytes in this example):

```json
{"schema_version":1,"node_id":"node-devika-01","fw_version":"1.0.0","ts":1797837426,"temp_c":31.6,"humidity_pct":65,"time_valid":true}
```

Success reply (HTTP 202):

```json
{"status":"accepted","protocol":"HTTPS","id":3114,"recorded_at":"2026-12-21T12:46:56+05:30"}
```

Error reply (HTTP 401, wrong header name): the status code was seen, the reply text was not recorded.

## 4. Hardware wiring
| DHT22 pin | ESP32 pin |
|-----------|-----------|
| VCC | 3V3 |
| DATA | GPIO 4 |
| GND | GND |

## 5. Firmware behaviour
| Step | What happens |
|------|--------------|
| 1 | Serial starts at 115200 baud, DHT22 starts |
| 2 | If `UPLOAD_ENABLED`, connect to WiFi (20 s timeout) and sync NTP (10 s timeout) |
| 3 | `runRoundTripTest()` runs the round-trip, missing-field and range tests |
| 4 | `readSensor()` reads the DHT22, up to 3 tries |
| 5 | `buildBundle()` builds the JSON, values rounded to 1 decimal |
| 6 | `validateBundle()` rejects missing or out-of-range fields |
| 7 | `serializeJson()` writes compact JSON, the size is printed |
| 8 | `postBundle()` sends the POST and prints status and reply |
| 9 | Wait 10 s, repeat from step 4 |

Compile-time switches:

| Switch | Default | Purpose |
|--------|---------|---------|
| UPLOAD_ENABLED | true | false = Serial only, no WiFi or POST |
| USE_SIMULATED_SENSOR | false | true = fake readings, for testing without a DHT |
| DHTTYPE | DHT22 | Change to DHT11 for a blue sensor |
| MAX_PAYLOAD | 512 | Size limit for the payload buffer |

## 6. Responses observed
| HTTP code | Meaning | When it happened | Serial log text |
|-----------|---------|------------------|-----------------|
| 401 | Unauthorized | First upload, header was `X-API-Key` | `HTTP status: 401` |
| 202 | Accepted | After changing the header to `X-Iot-Lab-Key` | `HTTP status: 202` |

## 7. Tests performed
| Test | Result |
|------|--------|
| Round-trip serialize, deserialize, compare | PASS |
| Missing `temp_c` rejected | PASS |
| `temp_c` = 150 rejected | PASS |
| Payload size | 128 to 136 bytes, under 512 |
| Live DHT22 bundle matches schema | PASS |
| Cloud upload | HTTP 202 |

![Serial Monitor showing the self-tests and bundle size](../images/day8-serial-tests.png)
![Serial Monitor showing HTTP 202](../images/day8-serial-202.png)

## 8. Verification checklist
- [x] JSON schema documented in `docs/payload_schema_v1.json`
- [x] Round-trip serialize/deserialize test on Serial
- [x] Payload size logged, under 512 bytes with margin
- [x] Invalid or missing fields rejected before cloud upload
- [x] Example bundle posted to Serial matches the schema doc

## 9. Troubleshooting
| Problem | Likely cause | Fix |
|---------|--------------|-----|
| `Sensor read failed, bundle rejected` | DHT22 wiring, wrong `DHTTYPE`, or loose wire | Check wiring, match `DHTTYPE` to the sensor, test with a DHT-only sketch |
| `undefined reference to 'setup()'` | Test code pasted into the wrong sketch | Use a separate sketch for tests |
| `expected '}' at end of input` | Paste was cut off | Clear the file, copy again with the Copy button |
| `StaticJsonDocument` not found | ArduinoJson 7 installed | Install 6.21.x |
| HTTP 401 | Wrong header name or key | Use `X-Iot-Lab-Key` and copy the key again |
| `ts` is 0 | NTP not synced | Check WiFi, wait for sync |

## 10. Notes and limitations
- Results use real DHT22 readings, not simulated values.
- The cause of the early `Sensor read failed` messages was not recorded.
- The 401 came from a wrong header name. A wrong key was not tested.
- The server accepted my field names, but the dashboard display needs checking: `[FILL IN]`.
- On-device validation is hand-written and mirrors the schema. The schema file is not loaded by the firmware.
- `client.setInsecure()` is for lab use only.
- The default `loop()` interval is 10 s, which is for testing, not a production rate.
