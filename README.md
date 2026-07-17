# Smart Greenhouse IoT System

## Overview

The **Smart Greenhouse IoT System** is an Internet of Things (IoT) project designed to monitor and control greenhouse conditions using an ESP32 microcontroller. The system collects data from sensors such as temperature, humidity, and light intensity, then automatically controls farming equipment based on predefined conditions. MQTT is used for communication through a cloud broker, while Node-RED provides a web dashboard for real-time monitoring and remote control.

## Features

- Monitor temperature, humidity, and light intensity in real time.
- Automatically control devices such as water pumps, cooling fans, and lighting based on sensor readings.
- Monitor and control the greenhouse remotely through a Node-RED dashboard.
- Exchange data reliably using the MQTT protocol and a cloud broker.
- Support simulation with Wokwi for testing without physical hardware.

- **TIEULUAN_IOT/**: PlatformIO project containing the ESP32 source code.
- **Smart_Greenhouse_NodeRED_Flow.json**: Node-RED flow for the monitoring dashboard and MQTT communication.

## Getting Started

### ESP32 Setup

1. Open the `TIEULUAN_IOT` folder in Visual Studio Code with the PlatformIO extension installed.
2. Configure the Wi-Fi and MQTT broker information in the source code if needed.
3. Build and upload the project to the ESP32 board.
4. If hardware is unavailable, run the project in Wokwi using the provided simulation files.

### Node-RED Setup

1. Install and start Node-RED.
2. Open the Node-RED web interface.
3. Import the `Smart_Greenhouse_NodeRED_Flow.json` file.
4. Click **Deploy**.
5. Open the dashboard to monitor sensor data and control devices remotely.

## Technologies

- **Microcontroller:** ESP32
- **Programming Language:** C++
- **Development Platform:** PlatformIO
- **Communication Protocol:** MQTT
- **Network:** Wi-Fi
- **Dashboard:** Node-RED
- **Simulation:** Wokwi
- **Sensors:** Temperature and humidity sensor, LDR (light sensor)
- **Actuators:** Water pump, cooling fan, LED lighting, relay modules
