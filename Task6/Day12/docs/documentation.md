# IoT Lab Notes: Day 12, MQTT Telemetry Publish

## Objective

Publish DHT22 readings as JSON from an ESP32 to a Mosquitto broker on the local network.

## Data flow

```mermaid
flowchart LR
    A[DHT22] --> B[ESP32] -->|MQTT over WiFi| C[Mosquitto broker] --> D[Subscribers]
```

## Payload

| Field | Example | Meaning |
|---|---|---|
| `node_id` | `polyhouse-node-01` | Node name |
| `timestamp` | `2026-12-25T07:25:24Z` | UTC time from NTP |
| `temperature` | `27.9` | Degrees Celsius |
| `humidity` | `60.8` | Relative humidity, % |

## How the firmware works

1. Connects to WiFi and requests the time from `pool.ntp.org`.
2. Sets the MQTT buffer to 512 bytes and connects to the broker on port 1883.
3. If the connection fails, waits longer before each retry (up to 30 s).
4. Calls `mqtt.loop()` to keep the connection alive.
5. Publishes once after connecting, then every 60 s.
6. Skips the publish if the DHT22 read fails.

## Observations

| Observation | Detail |
|---|---|
| Payload size | 101 bytes with a synced timestamp, 89 bytes when unsynced |
| Interval | Timestamps 07:25:24 and 07:26:24 are 60 s apart |
| First message | Can show `unsynced` before NTP responds |

## Troubleshooting log

| Symptom | Check or action | Outcome |
|---|---|---|
| `invalid header: 0xffffffff` | Appeared after a failed upload | Cleared after a successful upload |
| `rc=-2` on home WiFi | Checked broker IP, port test from laptop, firewall rule | Still failed |
| `rc=-2` with firewall off | Temporary firewall test | Still failed |
| `rc=-2` on home WiFi | Moved both devices to another hotspot and updated broker IP | Connected |

The exact cause of the home WiFi failure was not confirmed.

## Pending

1. Capture the messages in `mosquitto_sub`.
2. Test reconnection by restarting the broker without resetting the ESP32.
