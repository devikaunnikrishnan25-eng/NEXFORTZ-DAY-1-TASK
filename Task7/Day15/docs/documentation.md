# Nexforz IoT Platform Preview (Day 15)

> Planned architecture, subject to change. Integration is not live in this cohort.

## 1. Architecture

```
ESP32 + DHT22
   |
   |  MQTTS :8883   or   HTTPS POST /api/v1/iot/telemetry
   v
Nexforz ingest (MQTT broker / HTTP API)
   |
   v
Storage
   |
   v
Dashboard
```

## 2. Placeholder configuration

| Setting | Lab (`NEXFORZ_PLATFORM` undefined) | Nexforz (planned) |
|---|---|---|
| `NEXFORZ_HTTP_URL` | empty | `https://careers.nexforz.com/api/v1/iot/telemetry` |
| `NEXFORZ_MQTT_HOST` | `test.mosquitto.org` | `careers.nexforz.com` |
| `NEXFORZ_MQTT_PORT` | 1883 | 8883 |
| `DEVICE_TOKEN` | `REPLACE_ME` | issued from the careers portal |

Endpoint discovery from firmware: `GET /api/iot-lab/v1/instance`

## 3. Field mapping: SensorBundle v1 to future API (draft)

| SensorBundle field | JSON key | Type | Unit | Proposed API field |
|---|---|---|---|---|
| (fixed) | `schema_version` | integer | - | `schema_version` |
| `deviceId` | `device_id` | string | - | `device_id` |
| `timestampMs` | `ts_ms` | integer | ms since boot | `timestamp` (needs real clock time) |
| `temperature` | `temperature` | float | °C | `temperature` |
| `humidity` | `humidity` | float | %RH | `humidity` |

## 4. Authentication model (planned)

- Each device gets its own JWT or API token from the careers portal.
- Proposed: send it as a Bearer token over HTTPS. The MQTT method is not yet known.
- Never commit real tokens to GitHub.

## 5. Migration: lab Mosquitto to Nexforz staging

See the migration checklist in `README.md`.

## 6. Current status

The `CloudTransport` stub runs on an ESP32 with a DHT22 and prints the JSON to Serial. Nothing is sent over the network.
