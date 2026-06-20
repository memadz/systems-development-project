# Systems Development 

## Name
Home Monitoring System

## Purpose and Benefits

This home monitoring system offers a modular, lightweight system for detecting intrusions in small indoor spaces, providing users with real-time web alerts through motion and sound sensors.

Our system offers:
- **Easy installation** with minimal technical knowledge required.
- **Low-cost security** compared to subscribing to professional monitoring services.
- **Real-time alerts** delivered to your device via a web interface.

This system keeps an eye on your home while you're away, alerting you instantly if any unusual activity or unauthorized entry is detected.

## Developer's guide
This system consists of  three-tier subsystem. Two of them are software components (UI and Server) and one is hardware component (Seeedo Wio Terminal and other sensors).

- **Installation**
Install Arduino legacy IDE.
Install following libraries,  <rpcWiFi.h> ,<PubSubClient.h> ,<ArduinoJson.h>,<Ultrasonic.h>, <TFT_eSPI.h>, <FlashStorage_SAMD.h>.
Charge the Wio Terminal Accessories, it needs to be charged once in a while.
Connect all the sensors and actuators below using grove cables to the Wio Terminal Accessories. 
Then connect Wio Terminal Accessories to Wio Terminal. Connect the Wio Terminal to your pc with USB-C cable and upload 'wio-terminal-system.ino' via Arduino legacy IDE.
Click on this link https://system-development-e5ex.onrender.com/. Then you get to interact with the User Interface.
It can take 30 to 50 seconds to cold start and process the request.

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

## Video Demo
https://youtu.be/Wgh4aGVgn90

## User Manual
Turn on the Wio Terminal, follow the instruction on the screen and select a Wifi network you want to use and push in the joystick to continue. You can input the password using joystick.Once the Wifi is configured, the sensors are ready to operate.

Click on this link https://system-development-e5ex.onrender.com/ . Set the email address if you wish to receive alerting emails. You can enable/disable the email alerts by clocking on such a check box on the Web App.

You will see real time alert once the intrusion is detected. And you can stop the alert by pressing "Acknowledge alert". You can turn off the sensors by clicking on "Disable Monitoring" and also turn on the sensors by clicking on "Enable Monitoring" button.



## Support

Developers' contact
Wesam Al-Zoainat, gusalzwe@student.gu.se
Xuyi Zhou, guszhouxu@student.gu.se
Yusuke Watanabe, guswatanyu@student.gu.se
Muhammad Emad Zia, gusmuhamzi@student.gu.se
Husan Mubarik Qasim Waqar, gusqashu@student.gu.se

## Roadmap
v1.0 is released 4/28/2025
v2.0 is realeased 23/05/2025

## Main Contributions per member
- **Wesam Al-Zoainat**: Worked on the core motion detection, the fundamentals of the UI, the entirity of the server, communications using MQTT broker, deployment thoughr Pipeliine. Helped with documentation and listing issues and requirements.

- **Xuyi Zhou**: Worked on Enhancemenet of the UI. Sound detection. Demo video editing. Changes to the README file. Wrote User stories.

- **Yusuke Watanabe**: Came up with the idea of developing the home monitoring system. Updated the wiki by adding relevant requirements and create issues,including the diagram. Updated Trelloboard. Worked on adding monitoring state switch logic, showing the real-time alert on UI, using localhost (which we did not include for the final product). 

- **Muhammad Emad Zia**: Wifi configuration, sensors data and alerts type on wio terminal screen, fixed LED to blink.Upadated the wiki by adding relevant requirements and create issues, including the diagram. Kept 'README' updated. 

- **Husan Mubarik Qasim Waqar**: Dropped out.


## Authors and acknowledgment
This system is developed by the following members.
Wesam Al-Zoainat, Xuyi Zhou, Yusuke Watanabe, Muhammad Emad Zia, Husan Mubarik Qasim Waqar

## Project status
active
