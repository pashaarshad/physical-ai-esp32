# Project 03 — HC-SR04 Ultrasonic Obstacle Radar + Status LED

Combines the **HC-SR04 Ultrasonic Distance Sensor** with the **External Status LED** and a **Sky-Edition Live Web Radar + A–Z Animated Wiring Docs** served at **`http://192.168.4.1`**.

## Files
- `project_3_with_ultrasonic.ino` — ESP32 firmware with ultrasonic sensing, LED status logic, and embedded web application.

## Components Used
- **1x** ESP32 DevKit V1 (30-Pin)
- **1x** HC-SR04 Ultrasonic Distance Sensor
- **1x** External LED (Status Light)
- **1x** `1kΩ` Resistor *(ECHO voltage divider)*
- **1x** `2.2kΩ` Resistor *(ECHO voltage divider to GND)*
- **1x** `220Ω` or `1kΩ` Resistor *(optional LED current limiter)*
- **1x** 400-Point Mini Breadboard
- **Jumper Wires**

---

## Exact Pin-by-Pin Wiring

### 1. HC-SR04 Ultrasonic Sensor
| HC-SR04 Pin | Connects To | Purpose |
| :--- | :--- | :--- |
| **`VCC`** | ESP32 **`VIN` (5V)** | Powers the 40 kHz ultrasonic transmitter & receiver |
| **`GND`** | Breadboard **Common `GND` rail** → ESP32 **`GND`** | Shared ground reference |
| **`TRIG`** | ESP32 **`D5` (`GPIO 5`)** | Receives 10 µs trigger pulse from ESP32 |
| **`ECHO`** | **`1kΩ` resistor → ESP32 `D19` (`GPIO 19`)**, and **`D19` → `2.2kΩ` resistor → `GND` rail** | Voltage divider safely steps 5V `ECHO` down to ~3.4V for ESP32 |

### 2. External LED (Status Indicator)
| LED Pin | Connects To |
| :--- | :--- |
| **`+` (Long Leg)** | ESP32 **`D18` (`GPIO 18`)** *(via resistor)* |
| **`-` (Short Leg)** | Breadboard **Common `GND` rail** → ESP32 **`GND`** |

```text
HC-SR04 [VCC]  ─────────────────────────────────► ESP32 [VIN (5V)]
HC-SR04 [GND]  ──► [Common GND Rail] ◄──────────► ESP32 [GND]
HC-SR04 [TRIG] ─────────────────────────────────► ESP32 [D5 / GPIO 5]
HC-SR04 [ECHO] ──► [1kΩ] ──► [Junction] ────────► ESP32 [D19 / GPIO 19]
                                 │
                              [2.2kΩ]
                                 │
                                 ▼
                         [Common GND Rail] ◄───── LED [-]
ESP32 [D18 / GPIO 18] ─────────────────────────── LED [+]
```

---

## How It Works
- **Default (No Object within `50 cm`):** LED on `D18` **blinks** every `500 ms` to confirm the program is running.
- **Object Detected (`<= 50 cm`):** LED switches to **Continuous ON** (solid).
- **Object Removed:** Automatically returns to **blinking**.
- **Web Dashboard (`http://192.168.4.1` on `AP Smart LED`):**
  - **Live Radar Tab:** Distance (`cm`, `m`, `ft`), animated sonar wave lane, 20-block proximity grid (`10 cm/block`), motion direction (`APPROACHING` / `MOVING AWAY`), and adjustable detection threshold (`5–200 cm`).
  - **A–Z Docs Tab:** Interactive animated wiring diagram and complete sensor guide.
