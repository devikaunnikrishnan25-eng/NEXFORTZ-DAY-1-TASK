# Day 15: Nexforz IoT Platform Architecture Preview

Phase 2, Cloud & MQTT

> **Note:** Nexforz endpoints are coming to careers.nexforz.com and are not live in this cohort. Monitor portal announcements.

## What this does

An ESP32 reads temperature and humidity from a DHT22 and prints the JSON it **would** publish. This is a stub: it does not connect to Wi-Fi or send any data.

## Hardware

| DHT22 | ESP32 |
|---|---|
| VCC | 3V3 |
| DATA | GPIO4 |
| GND | GND |

A bare 4-pin sensor also needs a 10k resistor between VCC and DATA.

## Files

| File | Purpose |
|---|---|
| `day15.ino` | Reads the sensor every 5 seconds |
| `config.h` | Lab and Nexforz settings, token placeholder |
| `CloudTransport.h` | `SensorBundle` struct and class definition |
| `CloudTransport.cpp` | Builds the JSON and prints it |

## How to run

1. Open `day15.ino` in Arduino IDE.
2. Install the **esp32 by Espressif Systems** board package.
3. Install the Adafruit **DHT sensor library** and its dependencies.
4. Select **ESP32 Dev Module** and the correct COM port.
5. Upload, then open Serial Monitor at **115200** baud.

`NEXFORZ_PLATFORM` is left undefined, so the lab Mosquitto settings are used.

## Sample output

```
[STUB] would publish: {"schema_version":1,"device_id":"esp32-devi-01","ts_ms":5026,"temperature":31.7,"humidity":74.6}
```

## Planned endpoints (subject to change)

- HTTP: `POST https://careers.nexforz.com/api/v1/iot/telemetry`
- MQTT: `mqtts://careers.nexforz.com:8883`
- Authentication: per-device JWT or API token from the careers portal

## Migration checklist: lab Mosquitto to Nexforz

- [ ] Confirm on the portal that the endpoints are live
- [ ] Get a device token and keep it out of GitHub
- [ ] Add Wi-Fi and MQTT client code (the stub has neither)
- [ ] Use a TLS client with the server's CA certificate
- [ ] Change port 1883 to 8883
- [ ] Define `NEXFORZ_PLATFORM` in `config.h`
- [ ] Match JSON field names to the published API
- [ ] Add real clock time (`ts_ms` is only time since boot)
- [ ] Test on staging before production
- [ ] Keep the lab settings as a fallback
