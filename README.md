# System Development 

## Name
Home Monitoring System

## Purpose and Benefits

The home monitoring system is a lightweight, modular solution designed to detect intrusions using motion and sound sensors. It is intended for small indoor spaces such as apartment rooms or small offices and provides real-time alerts to users via a web-based interface. Our solution offers:

- **Immediate threat detection** through integrated motion and sound sensors.
- **Real-time alerts** delivered to your device via a web interface.
- **Easy installation** with minimal technical knowledge required.
- **Robust Security** with encreptred authorization.
- **Low-cost security** compared to professional monitoring services.

This system provides peace of mind when you're away from home, protecting your space from unauthorized entry while giving you immediate notifications of any suspicious activity.

## Installation
Install following libraries,  <rpcWiFi.h> ,<PubSubClient.h> ,<ArduinoJson.h>,<Ultrasonic.h>, <TFT_eSPI.h>, <FlashStorage_SAMD.h>.
Run wioterminal.ino and connect all the sensors below.

 Ports (Wio Terminal)

| Component        | Grove Port | Arduino Pin  |
|------------------|------------|--------------|
| Ultrasonic Sensor| D2         | 2            |
| Loudness Sensor  | A0         | A0           |
| Red LED          | D4         | 4            |
| Speaker          | D6         | 6            |

 MQTT Topics

| Action                   | Topic                      | Payload Example                          |
|--------------------------|----------------------------|-------------------------------------------|
| Publish alert            | `home/alerts`              | `{ "type": "motion", "timestamp": 1682363289 }` |
| Receive threshold config | `home/config/sensitivity`  | `{ "motion": 90, "sound": 60 }`          |
| Acknowledge alert        | `home/acknowledge`         | `"ack"`          |
| Toggle monitoring state  | `home/monitoring`          | `"enable"` / `"disable"`          |

Libraries Required

- Grove Ultrasonic Ranger
- ArduinoJson (for MQTT config parsing)
- PubSubClient (for MQTT communication)
- Seeed Arduino rpcUnified (for networking)
- FlashStorage_SAMD (to store and retrieve data using the non-volatile flash memory)
- Seeed Arduino LCD (Requires uncommenting `#include <User_Setups/Setup500_Seeed_Wio_Terminal.h>`
and commenting `//#include <User_Setups/Setup666_XIAO_ILI9341.h>` in Documents/Arduino/libraries/Seeed_Arduino_LCD/User_Setup_Select.h)

## Usage
This system makes you set a simple alarm before you leave a place that you want to monitor. As soon as the system detects unexpected sound or motion in the closed space, the speaker of the system should make sound and the lights start blinking. In addition to that, the system sends signal and the user can recieve the alert on its webapp within 2 seconds of detection.

## Support

Developers' contact
Wesam Al-Zoainat, gusalzwe@student.gu.se
Xuyi Zhou, guszhouxu@student.gu.se
Yusuke Watanabe, guswatanyu@student.gu.se
Muhammad Emad Zia, gusmuhamzi@student.gu.se
Husan Mubarik Qasim Waqar, gusqashu@student.gu.se

## Roadmap
v1.0 is released 4/28/2025
v2.0 is going to be realeased 23/05/2025

## Contributing
This project is not open to anyone other than the original developers to contribute to.

## Authors and acknowledgment
This system is developed by the following members.
Wesam Al-Zoainat, Xuyi Zhou, Yusuke Watanabe, Muhammad Emad Zia, Husan Mubarik Qasim Waqar

## Project status
active
