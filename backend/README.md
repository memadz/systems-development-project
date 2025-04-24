# Backend – Home Monitoring System

This folder contains the firmware code for the Wio Terminal, which serves as the hardware controller of the home monitoring system.

## Features in v1.0

- Motion detection using Grove Ultrasonic Sensor
- Sound detection using Grove Loudness Sensor
- Threshold-based intrusion detection
- Local alerts using a red LED and Grove speaker
- MQTT publishing of alert events
- MQTT subscription for dynamic threshold configuration

## Ports (Wio Terminal)

| Component        | Grove Port | Arduino Pin  |
|------------------|------------|--------------|
| Ultrasonic Sensor| D2         | 2            |
| Loudness Sensor  | A0         | A0           |
| Red LED          | D4         | 4            |
| Blue LED         | D1         | 1            |
| Speaker          | D6         | 6            |

## MQTT Topics

| Action                   | Topic                      | Payload Example                          |
|--------------------------|----------------------------|-------------------------------------------|
| Publish alert            | `home/alerts`              | `{ "type": "motion", "timestamp": 1682363289 }` |
| Receive threshold config | `home/config/sensitivity`  | `{ "motion": 90, "sound": 60 }`          |

## Libraries Required

- Grove Ultrasonic Ranger
- ArduinoJson (for MQTT config parsing)
- PubSubClient (for MQTT communication)
- WiFi / WiFiNINA or Seeed WiFiClient for networking

## Notes

- The backend uses MQTT over WiFi to communicate with the frontend.
- Thresholds can be dynamically updated at runtime via MQTT.

## Version

This is the **v1.0 release**, which includes full vertical functionality.
