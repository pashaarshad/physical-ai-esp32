# Project 01 — Simple LED Blink

The first foundational step: verifying the ESP32 DevKit V1 board, USB connection, and Arduino IDE upload pipeline by blinking the built-in LED.

## Files
- `first_project_LED.ino` — Blinks `LED_PIN 2` (`GPIO 2`) ON for 1 second and OFF for 1 second.

## Components Used
- **1x** ESP32 DevKit V1 (30-Pin)
- **1x** Micro USB Cable

## Wiring / Pinout
| Component | ESP32 Pin | Notes |
| :--- | :--- | :--- |
| On-board Blue LED | `GPIO 2` (`D2`) | Built into the ESP32 board; no external wires needed |

## How It Works
- `pinMode(2, OUTPUT)` configures `GPIO 2` as a digital output.
- `loop()` alternates `digitalWrite(2, HIGH)` and `digitalWrite(2, LOW)` with `delay(1000)` (1000 ms = 1 second).
