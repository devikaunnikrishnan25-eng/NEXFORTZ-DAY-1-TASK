# IoT Lab Notes: Mosquitto Broker and MQTT Remote Commands

Covers Day 11 (Mosquitto local broker test) and Task 6 (MQTT subscribe and remote commands). Tested on 23-12-2026.

## 1. Objective
- Run a Mosquitto broker on a Windows laptop.
- Verify publish/subscribe and retained messages.
- Make an ESP32 subscribe to a command topic and act on `IRRIGATE` and `STOP`.

## 2. How it works

MQTT uses a **broker** in the middle. A publisher sends a message to a **topic**, and the broker forwards it to everyone subscribed to that topic.

```mermaid
flowchart LR
  A[Laptop: mosquitto_pub] -->|command| B[Mosquitto broker<br/>192.168.1.9:1883]
  B -->|cmd topic| C[ESP32]
  C -->|status topic| B
  B --> D[Laptop: mosquitto_sub]
  C -->|GPIO 26| E[LED = valve]
```

## 3. Hardware

A relay module was not available, so an LED stands in for the valve.

| From | To |
|---|---|
| GPIO 26 | Resistor (220–330 Ω) |
| Resistor | LED long leg (anode) |
| LED short leg (cathode) | GND |

The LED was first checked on its own with a 1-second blink sketch.

## 4. Broker setup (Day 11)

**Config file** `D:\mqtt\mosquitto.conf`:

```
listener 1883
allow_anonymous true
```

**Commands** (Command Prompt as Administrator):

```
net stop mosquitto
netsh advfirewall firewall add rule name="Mosquitto 1883" dir=in action=allow protocol=TCP localport=1883 profile=private
"C:\Program Files\mosquitto\mosquitto.exe" -c D:\mqtt\mosquitto.conf -v
```

**Broker log (excerpt):**

```
mosquitto version 2.1.4 starting
Config loaded from D:\mqtt\mosquitto.conf.
Opening ipv6 listen socket on port 1883.
Opening ipv4 listen socket on port 1883.
mosquitto version 2.1.4 running
```

The laptop IP (`192.168.1.9`) was found with `ipconfig`. This is the `MQTT_BROKER` value in the firmware.

## 5. Publish/subscribe tests

Run these from `C:\Program Files\mosquitto`.

| Test | Command | Result |
|---|---|---|
| Subscribe | `mosquitto_sub -h 192.168.1.9 -t "nexforz/#" -v` | Waits for messages |
| Publish | `mosquitto_pub -h 192.168.1.9 -t "nexforz/test" -m "hello"` | `hello` received |
| Retain | `mosquitto_pub -h 192.168.1.9 -t "nexforz/test" -r -m "saved"` | Shown again after restarting the subscriber |
| Clear | `mosquitto_pub -h 192.168.1.9 -t "nexforz/test" -r -n` | Retained message removed |

## 6. Firmware (Task 6)

Code: `firmware/task6_mqtt_cmd/`. Libraries: PubSubClient and ArduinoJson 7.

| Function | Job |
|---|---|
| `setup()` | Sets the LED off, starts Wi-Fi, sets broker and callback |
| `keepConnected()` | Retries every 3 s and closes the valve if the link drops |
| `onMessage()` | Checks and parses each command |
| `setValve()` | Switches the LED, logs the reason, publishes status |
| `loop()` | Keeps MQTT running and ends the timed run |

The timer uses `millis()` instead of `delay()`, so a `STOP` can arrive while the valve is open.

### Command parsing
1. Reject messages longer than 200 bytes.
2. Reject text that is not valid JSON.
3. Reject JSON without a text `cmd` field.
4. For `IRRIGATE`, read `seconds` (default 10, limited to 1–60).
5. For `STOP`, close the valve.
6. Reject any other command.

## 7. Command tests

```
mosquitto_pub -h 192.168.1.9 -t "nexforz/bench/devika/cmd" -m "{\"cmd\":\"IRRIGATE\",\"seconds\":10}"
mosquitto_pub -h 192.168.1.9 -t "nexforz/bench/devika/cmd" -m "{\"cmd\":\"STOP\"}"
mosquitto_pub -h 192.168.1.9 -t "nexforz/bench/devika/cmd" -m "hello"
```

| Input | Expected | Observed |
|---|---|---|
| IRRIGATE, 10 s | LED on, then off | Off after 10 s |
| STOP during a 60 s run | LED off at once | As expected |
| Plain text `hello` | Rejected | As expected |

## 8. Limitations
- The valve was simulated with an LED.
- Anonymous access has no authentication, so it suits a trusted lab network only.
- Not separately tested: the 60 s limit, disconnect shut-off, and ping from a phone.
- The laptop IP can change, so `MQTT_BROKER` may need updating.

## 9. Demo evidence

![Serial Monitor](../images/serial_log.png)

![Broker](../images/broker.png)

![Publish and subscribe](../images/pubsub.png)
