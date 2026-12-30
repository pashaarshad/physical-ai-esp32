# Project 02 — Wi-Fi Smart LED Web Controller

An ESP32 Wi-Fi Access Point (`AP Smart LED`) hosting a full offline-ready web dashboard at **`http://192.168.4.1`** to control an external LED using hardware PWM (`ledcWrite`).

## Files
- `Project-2_LED_All_options.ino` — Latest V3 Sky Edition firmware
- `V2_web.ino` — V2 Dark Studio UI backup
- `v3_LED_WiFi.ino` — V3 Sky Edition source copy

## Components Used
- **1x** ESP32 DevKit V1 (30-Pin)
- **1x** External LED
- **1x** Current-limiting Resistor (`220Ω` or `1kΩ`)
- **1x** 400-Point Breadboard
- **Jumper Wires** (Male-to-Male / Male-to-Female)

## Exact Wiring
| Component Pin | Connects To |
| :--- | :--- |
| LED Long Leg (`+` Anode) | `220Ω` / `1kΩ` Resistor → **ESP32 `D18` (`GPIO 18`)** |
| LED Short Leg (`-` Cathode) | **ESP32 `GND`** (via breadboard `-` rail) |

## Features
- **Modes:** `Constant On`, `Blink`, `Breathe` (sine-wave PWM), `Strobe` (double pulse), `Off`
- **Controls:** Brightness (`0–100%`), Effect Speed (`50–2000 ms`), Quick Presets, Auto-Off Timer
- **Telemetry:** Live PWM duty (`0–255`), ESP32 uptime, connected clients, free heap memory
