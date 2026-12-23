# MQTT Payload Schema

## Telemetry

**Topic:** `nexforz/bench/node01/telemetry`
**QoS:** 0, not retained
**Interval:** 5 seconds

```json
{"node_id":"node01","temp_c":29.2,"humidity":64.8,"uptime_s":5}
```

| Field | Type | Unit | Meaning |
|---|---|---|---|
| `node_id` | string | none | Node name, lowercase |
| `temp_c` | number | °C | DHT22 temperature |
| `humidity` | number | % RH | DHT22 relative humidity |
| `uptime_s` | integer | seconds | Time since the ESP32 started |

If the sensor read fails, nothing is published.

## Status

**Topic:** `nexforz/bench/node01/status`
**Payload:** plain text, not JSON

| Value | Sent by | QoS | Retained |
|---|---|---|---|
| `online` | ESP32 after connecting | 0 | Yes |
| `offline` | Broker, as the Last Will | 1 | Yes |
