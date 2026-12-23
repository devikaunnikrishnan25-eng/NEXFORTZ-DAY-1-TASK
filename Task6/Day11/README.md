# Day 11: Mosquitto Local Broker Test + Task 6: MQTT Remote Commands

## Objective
Run a local Mosquitto broker, verify publish/subscribe, and control a valve from MQTT commands on an ESP32.

> **Note:** No relay module or valve was available, so the valve is **simulated with an LED** on GPIO 26.

## Setup

| Item | Details |
|---|---|
| Board | ESP32 Dev Module |
| Simulated valve | LED + 220–330 Ω resistor on GPIO 26 to GND |
| Broker | Mosquitto 2.1.4 on Windows, port 1883 |
| Libraries | PubSubClient, ArduinoJson 7 |

## Broker configuration (`mosquitto.conf`)

```
listener 1883
allow_anonymous true
```

Anonymous access was used for this lab test only.

## Steps
1. Stopped the Mosquitto Windows service.
2. Added a firewall rule for TCP port 1883 (private networks).
3. Started the broker with the config file and `-v`.
4. Tested publish/subscribe from two terminals.
5. Tested a retained message, then cleared it.
6. Uploaded the ESP32 sketch and sent commands from the laptop.

## MQTT topics

| Topic | Direction | Purpose |
|---|---|---|
| `nexforz/bench/devika/cmd` | Laptop to ESP32 | Commands |
| `nexforz/bench/devika/status` | ESP32 to broker | `OPEN` / `CLOSED` |

## Results

| Test | Result |
|---|---|
| Local publish/subscribe (`hello`) | Received |
| Retained message (`saved`) | Delivered to a new subscriber |
| ESP32 connection to broker over Wi-Fi | Connected and subscribed |
| `{"cmd":"IRRIGATE","seconds":10}` | LED on, off after 10 s |
| `{"cmd":"STOP"}` | LED off immediately |
| Invalid input (`hello`) | Rejected, LED stayed off |

## Safety rules in the code
- Valve is closed at boot.
- Run time is limited to 1–60 seconds (default 10).
- Valve closes if Wi-Fi or MQTT disconnects.
- Invalid or unknown commands are ignored.

The 60-second limit and disconnect shut-off were not separately tested.

## Demo log

![Serial Monitor](images/serial_log.png)

![Broker](images/broker.png)

![Publish and subscribe](images/pubsub.png)

## Secrets
`secrets.h` holds the Wi-Fi details and broker IP and is not uploaded. Use `secrets.h.example`:

```cpp
#define WIFI_SSID   "your_wifi"
#define WIFI_PASS   "your_password"
#define MQTT_BROKER "192.168.x.x"
```
