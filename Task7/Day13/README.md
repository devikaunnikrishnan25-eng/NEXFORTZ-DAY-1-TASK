# Day 13: MQTT Subscribe & Remote Commands

**Nexforz IoT Learning Lab**

An ESP32 publishes DHT22 readings over MQTT and also accepts remote commands from a local Mosquitto broker. Each valid new command gets an acknowledgement (ACK).

## Hardware

| Part | Connection |
|---|---|
| ESP32 Dev Module | USB to laptop |
| DHT22 | DATA on GPIO 4 |
| LED (stand-in for the misting relay) | GPIO 26 |

## Topics

| Topic | Direction | QoS |
|---|---|---|
| `nexforz/polyhouse/node-01/telemetry` | ESP32 publishes | 0 |
| `nexforz/polyhouse/node-01/command` | ESP32 subscribes | 1 |
| `nexforz/polyhouse/node-01/command/ack` | ESP32 publishes | 0 (PubSubClient publishes at QoS 0 only) |

## Commands

| Command | Example | Action |
|---|---|---|
| `set_interval` | `{"command_id":"c1","cmd":"set_interval","seconds":30}` | Changes the telemetry interval (10 to 3600 s) |
| `irrigate` | `{"command_id":"c3","cmd":"irrigate"}` | LED on for 10 s |
| `stop` | `{"command_id":"c4","cmd":"stop"}` | LED off (not tested in this session) |

Every command needs a `command_id`.

## How to run

1. Copy `secrets.h.example` to `secrets.h` in `firmware/day13_commands/` and fill in your values.
2. Install the PubSubClient, ArduinoJson and DHT sensor libraries.
3. Start the broker: `mosquitto -v -c "D:\mqtt\mosquitto.conf"`
4. Upload the sketch and open Serial Monitor at 115200.
5. Watch ACKs: `mosquitto_sub -h localhost -t nexforz/polyhouse/node-01/command/ack -v`
6. Send a command from Command Prompt:

```
mosquitto_pub -h localhost -t nexforz/polyhouse/node-01/command -q 1 -m "{\"command_id\":\"c1\",\"cmd\":\"set_interval\",\"seconds\":30}"
```

## Test results

| Test | Result |
|---|---|
| `set_interval` to 30 s | ACK `ok`, telemetry every 30 s |
| `irrigate` | ACK `ok`, misting timed out after 10 s |
| Repeated `command_id` (`c3`) | `Duplicate ignored` |
| Unknown command (`dance`) | ACK `error`, `unknown cmd` |

![Serial Monitor output](images/day13_serial.png)

![ACK messages in mosquitto_sub](images/day13_ack.png)

## Problems faced

| Problem | Fix or note |
|---|---|
| `mosquitto_sub` not recognised | Ran it from the Mosquitto install folder |
| Connection actively refused | The broker was not running, so I started it |
| `undefined reference to setup()` at build | Uploaded successfully after re-checking the code |
| `MQTT failed, rc=-2` at times | The node reconnected by itself |
| `c1` was accepted twice | Possibly a restart, which clears the ID list; not confirmed |

## Limitations

- Processed command IDs are kept in RAM (last 10), so they are lost on restart.
- The broker runs on port 1883 without TLS, for lab bench use only.
