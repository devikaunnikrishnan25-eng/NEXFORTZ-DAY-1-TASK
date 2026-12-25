# Day 14: HTTP REST vs MQTT vs CoAP Trade-offs

Nexforz IoT Learning Lab

## Objective

Compare HTTP REST, MQTT and CoAP, and choose a protocol for each polyhouse node tier.

## Setup

| Item | Detail |
|---|---|
| Board | ESP32 Dev Module |
| Sensor | DHT22, DATA on GPIO 4 |
| Broker | Mosquitto on a Windows laptop, port 1883 |
| Firmware | Existing `day8_sensor_bundle` sketch (no new firmware required) |

## Steps

1. Start the broker: `"C:\Program Files\mosquitto\mosquitto.exe" -c D:\mqtt\mosquitto.conf -v`
2. Power the ESP32 and open Serial Monitor at 115200 baud.
3. Wait for `Publish OK` and note the payload size.

## Result

The ESP32 published one SensorBundle of **89 bytes**:

```json
{"node_id":"polyhouse-node-01","timestamp":"unsynced","temperature":31.5,"humidity":74.6}
```

![Serial Monitor showing Publish OK](images/publish_ok.png)

## Summary

| Use case | Protocol |
|---|---|
| Live telemetry and commands | MQTT |
| Batch logs and configuration | HTTPS |
| Future battery sensor node | CoAP |

Full comparison: [Docs/protocol_comparison.md](Docs/protocol_comparison.md)

## Problems faced

| Problem | Fix |
|---|---|
| `WIFI_PASS` was not declared | Corrected the definition in `secrets.h` |
| MQTT failed with `rc=-2` | Started the Mosquitto broker |
| `mosquitto_sub` was not recognized | Run it from the Mosquitto folder |

## Notes

- Only the payload size was measured. The per-protocol byte totals are calculated estimates, and CoAP was not tested on hardware.
- The timestamp was `unsynced` in the captured message.
- A brownout reset appeared once during testing.
