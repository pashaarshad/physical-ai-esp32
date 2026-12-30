# Physical AI ESP32™

> **Author & Creator:** Arshad  
> A step-by-step Physical AI & Robotics learning journey—combining embedded hardware (ESP32, sensors, motor drivers) with modern web software to build an autonomous **AI Rover**.

---

## Project Roadmap

| Project | Folder | Description | Status |
| :--- | :--- | :--- | :--- |
| **Project 01** | [`first_project_LED/`](./first_project_LED/) | Simple LED Blink on ESP32 (`GPIO 2`) | Done |
| **Project 02** | [`Project-2_LED_All_options/`](./Project-2_LED_All_options/) | Wi-Fi Smart LED Web Controller (`GPIO 18`, Sky V3 UI) | Done |
| **Project 03** | [`project_3_with_ultrasonic/`](./project_3_with_ultrasonic/) | HC-SR04 Ultrasonic Obstacle Radar + Status LED (`D5`, `D19`, `D18`) | Done |
| **Project 04** | *(Next)* | **Servo Radar Sweep (`SG90`) + Motor Control (`TB6612FNG` & 2WD Chassis)** | Up Next |
| **Final** | *(Goal)* | **Autonomous AI Rover** | Planned |

---

## Core Hardware Used So Far
- **1x** ESP32 DevKit V1 (30-Pin)
- **1x** HC-SR04 Ultrasonic Distance Sensor
- **1x** External LED
- **Resistors:** `1kΩ` + `2.2kΩ` (5V → 3.3V voltage divider for `ECHO`) and `220Ω` / `1kΩ` (LED protection)
- **1x** 400-Point Mini Breadboard & Jumper Wire Pack (M-M, M-F, F-F)
- **1x** Micro USB Cable

---

## Quick Wi-Fi Dashboard Access (Projects 02 & 03)
1. Power the ESP32 via USB.
2. Connect your laptop or phone to Wi-Fi: **`AP Smart LED`** *(no password)*.
3. Open Chrome/Edge and go to: **`http://192.168.4.1`**.
