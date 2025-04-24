# Frontend – Home Monitoring System

This folder contains a minimal web interface that interacts with the Wio Terminal backend via MQTT.

## Features in v1.0

- Display real-time motion and sound alerts from MQTT
- Input fields to update threshold sensitivity for motion and sound
- Sends threshold updates back to the device using MQTT

## Tech Stack

- HTML / CSS / JavaScript
- MQTT.js (MQTT over WebSockets)

## MQTT Topics

| Action               | Topic                      | Payload Example                          |
|----------------------|----------------------------|-------------------------------------------|
| Listen for alerts    | `home/alerts`              | `{ "type": "sound", "timestamp": 1682363289 }` |
| Send new thresholds  | `home/config/sensitivity`  | `{ "motion": 85, "sound": 70 }`          |

## Running the UI

--

## Version

This is the **v1.0 web client** — designed for testing and basic control.
