# Day 12: ESP32 MQTT Telemetry Publish

Nexforz IoT Learning Lab, Phase 2 (Cloud & MQTT)

An ESP32 reads a DHT22 and publishes the readings as JSON to a local Mosquitto broker every 60 seconds.

## Setup

| Item | Detail |
|---|---|
| Board | ESP32 Dev Module |
| Sensor | DHT22, DATA on GPIO 4 |
| Broker | Mosquitto 2.1.4 on a Windows laptop, port 1883 |
| Topic | `nexforz/polyhouse/polyhouse-node-01/telemetry` |
| Client ID | `polyhouse-node-01` |
| QoS | 0 |
| Publish interval | 60 s |
| MQTT buffer | 512 bytes (default is 256) |
| Libraries | PubSubClient, ArduinoJson, DHT sensor library |

## How to run

1. Copy `secrets.h.example` to `secrets.h` and fill in your WiFi details and laptop IP.
2. Start the broker: `mosquitto -c mosquitto.conf -v`
3. Subscribe: `mosquitto_sub -h <laptop-ip> -t "nexforz/polyhouse/+/telemetry" -v`
4. Upload the sketch and open Serial Monitor at 115200 baud.

## Result

Serial Monitor showed a successful connection and publishes:

```
MQTT connecting... OK
Publish OK (101 bytes): {"node_id":"polyhouse-node-01","timestamp":"2026-12-25T07:25:24Z","temperature":27.9,"humidity":60.8}
Publish OK (101 bytes): {"node_id":"polyhouse-node-01","timestamp":"2026-12-25T07:26:24Z","temperature":28.1,"humidity":61.5}
```

![Serial Monitor output](images/serial_publish.png)

## Checklist

| Item | Status |
|---|---|
| PubSubClient connects, serial shows OK | Done |
| Full JSON payload, publish returns OK | Done |
| Publish interval of 60 s or more | Done |
| JSON visible in `mosquitto_sub` wildcard | Capture not included |
| Reconnect after broker restart | Not tested |

The code retries with exponential backoff (2, 4, 8, 16, up to 30 s). This was seen while the broker was unreachable, but a broker restart test was not done.

## Problems faced

| Problem | What happened |
|---|---|
| Upload failed (serial data stream stopped) | A later upload succeeded |
| MQTT `rc=-2` on home WiFi | Persisted even with the correct broker IP. Connected after moving the ESP32 and laptop to another hotspot |

## Known limitation

The first message after a restart can show `"timestamp":"unsynced"` because NTP time has not arrived yet.
