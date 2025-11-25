# STM32 Bare-Metal Parking Sensor

**Author:** Emre Karaca  
**Course:** Industrial Control (Gazi University)  
**Instructor:** Assoc. Prof. Korhan Kayisli  
**Semester:** Fall 2025-2026

## 📖 Overview
This project is a real-time, closed-loop parking sensor system implemented on an **STM32F401RE** microcontroller.

Unlike typical implementations that rely on the Hardware Abstraction Layer (HAL), this project is written entirely in **Bare-Metal C**. It demonstrates direct register-level control of system clocks, timers (Input Capture), and GPIOs to measure distance and provide proportional audio-visual feedback.

## 🚀 Key Features
* **Zero HAL Dependency:** All drivers (LCD, Sensor, Clock) are written from scratch using direct register access.
* **Precision Timing:** Custom `SystemClock_Config_16MHz` function forces the HSI oscillator for reliable timing operations.
* **Input Capture:** Uses TIM3 in Input Capture mode to measure ultrasonic echo pulses with 1µs precision.
* **Proportional Feedback:**
    * **Visual:** Real-time distance display on LCD (cm).
    * **Audio:** Variable frequency beeping based on proximity (closer = faster beep).

## 🛠 Hardware Required
* **Microcontroller:** STM32F401RE (Nucleo Board)
* **Sensor:** HC-SR04 Ultrasonic Module
* **Display:** 1602A LCD (HD44780 Controller)
* **Actuator:** Passive Buzzer
* **Components:**
    * 1x 1kΩ Resistor
    * 1x 2kΩ Resistor (Voltage divider for Echo pin)
    * 1x 10kΩ Potentiometer (LCD Contrast)
    * Breadboard & Jumper Wires

## 🔌 Pin Configuration

| Component | Pin | Function | Notes |
|-----------|-----|----------|-------|
| **HC-SR04** | PA5 | Trigger | Output (10µs pulse) |
| **HC-SR04** | PA6 | Echo | TIM3 Channel 1 (Input Capture) |
| **Buzzer** | PA1 | Positive | Active High |
| **LCD** | PB0 | RS | Register Select |
| **LCD** | PB1 | E | Enable |
| **LCD** | PB2 | D4 | Data Line 4 |
| **LCD** | PB3 | D5 | Data Line 5 |
| **LCD** | PB4 | D6 | Data Line 6 |
| **LCD** | PB5 | D7 | Data Line 7 |

> **⚠️ Hardware Note:** The HC-SR04 Echo pin outputs 5V. You **must** use a voltage divider (1kΩ/2kΩ) to step this down to 3.3V before connecting it to PA6 to avoid damaging the STM32.

## 📂 Project Structure
```text
.
├── src/
│   └── main.c           # Main application logic and drivers
├── inc/
│   └── stm32f4xx.h      # Device header file
├── docs/
│   └── report.pdf       # Project report and schematics
└── README.md
