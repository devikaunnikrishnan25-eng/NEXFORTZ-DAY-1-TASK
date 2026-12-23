# Day 10: MQTT Publish to a Local Broker

Nexforz IoT Learning Lab. An ESP32 reads a DHT22 sensor and publishes JSON to a local Mosquitto broker over Wi-Fi.

## Setup

| Item | Detail |
|---|---|
| Board | ESP32 Dev Module |
| Sensor | DHT22, DATA on GPIO 4 |
| Broker | Mosquitto 2.1.4 on a Windows laptop |
| Broker address | 192.168.1.9, port 1883 (local network) |
| Libraries | PubSubClient, DHT, ArduinoJson |

## Topics

| Topic | Content | QoS | Retained |
|---|---|---|---|
| `nexforz/bench/node01/telemetry` | Sensor JSON, every 5 s | 0 | No |
| `nexforz/bench/node01/status` | `online` | 0 | Yes |
| `nexforz/bench/node01/status` | `offline` (Last Will) | 1 | Yes |

See [topic design](docs/mqtt_topics.md) and [payload schema](docs/mqtt_schema.md).

## How to run

1. Create `local.conf` with these two lines:

   ```
   listener 1883
   allow_anonymous true
   ```

2. Start the broker:

   ```bat
   "C:\Program Files\mosquitto\mosquitto.exe" -c %USERPROFILE%\mqtt-lab\local.conf -v
   ```

3. In a second window, subscribe:

   ```bat
   "C:\Program Files\mosquitto\mosquitto_sub.exe" -h localhost -t "nexforz/bench/+/telemetry" -v
   ```

4. Copy `secrets.h.example` to `secrets.h` and fill in the Wi-Fi details and broker IP.
5. Upload the sketch and open the Serial Monitor at 115200.

`allow_anonymous true` has no password protection. Use it only on a trusted home network.

## Broker and client

The broker acts as an intermediary between clients. A publisher client sends information to the broker, and a subscriber client subscribes to the information it needs. The broker then delivers each message according to the subscriptions.

## QoS 0 vs QoS 1

| Point | QoS 0 | QoS 1 |
|---|---|---|
| Delivery | At most once | At least once |
| Acknowledgement | None | PUBACK |
| Duplicates | No | Possible |
| Suits | Telemetry | Commands |

## Last Will use case: offline node alert

If a polyhouse node loses power or network, it cannot report this itself. It registers an `offline` message with the broker when connecting, and the broker publishes it if the node disappears.

## Results

Manual publish and subscribe with `mosquitto_pub` and `mosquitto_sub`. The values here were typed test data.

![Pub/sub demo](images/mqtt_pubsub_demo.png)

Real DHT22 readings from the ESP32. The first line in this screenshot is the earlier typed test.

![ESP32 telemetry](images/mosquitto_sub_esp32.png)

Status changed from `online` to `offline` after unplugging the ESP32.

![LWT test](images/lwt_offline.png)

## Problem faced

The DHT22 read failed at first, even with a sensor-only test sketch. The cause was a faulty jumper wire.
