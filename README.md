# Industrial IoT Monitoring System

Developed by **Mohamed Moncef Amor**

## Overview

Industrial IoT monitoring platform for a real production line, built around an STM32 microcontroller running FreeRTOS. The firmware acquires multi-channel sensor data, filters and classifies it locally, and publishes structured telemetry over UART to an ESP32 bridge. The ESP32 forwards the payload to MQTT for cloud dashboards, alarming, and historical trending.

This project is organized as a CubeIDE-style embedded application layer with a clear separation between acquisition, processing, communications, and system supervision.

## Features

- STM32 firmware in C using HAL and FreeRTOS
- ADC with DMA for continuous analog acquisition
- Timer-driven periodic sampling
- Sensor abstraction for temperature, humidity, and vibration
- Local filtering using an EMA-based digital filter
- Threshold detection with warning and alarm states
- JSON telemetry generation for cloud ingestion
- UART link to an ESP32 Wi-Fi bridge
- MQTT-ready payloads for Mosquitto, HiveMQ, or Node-RED
- Watchdog supervision and fault recovery
- Buffered telemetry when the communication path is unavailable
- Modular architecture for reuse across projects

## System Architecture

```text
+------------------------------ Industrial Plant ------------------------------+
|                                                                              |
|   Sensors                                                                    |
|   - Temperature (LM35 or ADC-simulated)                                      |
|   - Humidity (DHT22 or simulated / analog equivalent)                       |
|   - Vibration / analog process sensor                                        |
|                                                                              |
|                ADC + DMA + Timer                                             |
|                        |                                                     |
|                        v                                                     |
|                 +------------------+                                         |
|                 |   STM32 MCU       |                                         |
|                 |------------------ |                                         |
|                 | Sensor Task       |                                         |
|                 | Processing Task   |                                         |
|                 | Communication    |                                         |
|                 | Watchdog          |                                         |
|                 +------------------+                                         |
|                        | UART JSON                                           |
+------------------------|-----------------------------------------------------+
                         v
                 +------------------+
                 |     ESP32        |
                 | UART -> Wi-Fi    |
                 | MQTT Publisher   |
                 +------------------+
                         |
                         v
                 +------------------+
                 | MQTT Broker      |
                 | Mosquitto/HiveMQ |
                 +------------------+
                         |
                         v
                 +-----------------------------+
                 | Node-RED / Web Dashboard    |
                 | Trends, alarms, status      |
                 +-----------------------------+
```

### Communication Flow

1. TIM6 generates periodic sampling ticks.
2. The Sensor Task reads ADC DMA data and builds a raw sensor frame.
3. The Processing Task filters values and determines health/status.
4. The Communication Task serializes telemetry to JSON.
5. JSON is transmitted to the ESP32 over UART.
6. ESP32 publishes the payload to MQTT.
7. A dashboard subscribes to the topic and visualizes temperature, humidity, vibration, and status.

## Repository Layout

```text
Core/
  Inc/
  Src/
Drivers/
Application/
  Inc/
  Src/
ESP32/
docs/
```

The application layer now includes a centralized configuration header and a dedicated telemetry ring buffer so the communication path stays focused on transport duties.

## Hardware Components

- STM32 development board based on STM32F4 family, or any STM32 with ADC, UART, DMA, timer, and IWDG
- ESP32 module or board for Wi-Fi transport
- LM35 temperature sensor or equivalent analog temperature source
- DHT22 humidity sensor or a simulated humidity input channel
- Vibration sensor or analog process sensor
- Optional W5500 Ethernet module if you want to replace the ESP32 bridge
- 3.3 V regulated supply
- Common ground between STM32, ESP32, and sensors

## Software Stack

### STM32 side

- STM32CubeIDE
- STM32 HAL drivers
- FreeRTOS
- ADC + DMA
- UART
- TIM6 periodic interrupt
- Independent watchdog

### Cloud side

- MQTT broker such as Mosquitto or HiveMQ
- Optional Node-RED dashboard
- Optional Grafana or custom web UI

## Source Highlights

- [Application/Src/sensor_manager.c](Application/Src/sensor_manager.c) handles acquisition and sensor conversion.
- [Application/Src/data_processing.c](Application/Src/data_processing.c) performs filtering and threshold classification.
- [Application/Src/communication.c](Application/Src/communication.c) formats JSON and manages buffering/retry logic.
- [Application/Src/telemetry_buffer.c](Application/Src/telemetry_buffer.c) provides the reusable ring buffer used for deferred telemetry delivery.
- [Application/Inc/app_config.h](Application/Inc/app_config.h) centralizes timing, thresholds, queue depths, and communication tuning.
- [Core/Src/freertos.c](Core/Src/freertos.c) implements the three mandatory RTOS tasks.
- [Core/Src/main.c](Core/Src/main.c) contains the hardware initialization and startup sequence.

## Sample JSON Payloads

```json
{
  "seq": 1042,
  "temperature": 25.40,
  "humidity": 60.00,
  "vibration": 0.120,
  "temperature_filtered": 25.31,
  "humidity_filtered": 59.82,
  "vibration_filtered": 0.118,
  "status": "OK",
  "fault_mask": 0,
  "timestamp_ms": 123456
}
```

```json
{
  "seq": 1043,
  "temperature": 71.84,
  "humidity": 86.12,
  "vibration": 2.840,
  "temperature_filtered": 67.10,
  "humidity_filtered": 84.22,
  "vibration_filtered": 2.510,
  "status": "ALARM",
  "fault_mask": 0,
  "timestamp_ms": 123556
}
```

## Setup Instructions

### STM32CubeIDE

1. Create a new STM32CubeIDE project for your target STM32 device.
2. Enable ADC1 in scan mode with DMA.
3. Enable USART2 at 115200 baud or match your chosen UART.
4. Enable TIM6 update interrupt at the desired sampling rate.
5. Enable IWDG with a timeout slightly above the worst-case task cycle time.
6. Add the files from `Application/` and the logic inside `Core/`.
7. Adjust ADC channels and GPIO pins to match your board schematic.
8. Build and flash the firmware.

### Wiring Example

- LM35 output -> ADC channel 1
- Humidity sensor or analog equivalent -> ADC channel 2
- Vibration sensor -> ADC channel 3
- STM32 UART TX -> ESP32 RX
- STM32 UART RX -> ESP32 TX
- STM32 GND -> ESP32 GND
- Common 3.3 V reference for logic-level UART

### ESP32 / MQTT

1. Flash the ESP32 example in [ESP32/uart_mqtt_bridge.c](ESP32/uart_mqtt_bridge.c) inside an ESP-IDF project.
2. Set Wi-Fi credentials and MQTT broker URI.
3. Subscribe to the telemetry topic, for example `factory/line1/monitoring`.
4. Point Node-RED or your dashboard to the broker.

## Usage

- Power the system.
- Verify the ESP32 connects to Wi-Fi and MQTT.
- The STM32 begins periodic sampling automatically.
- Telemetry is sent as JSON frames over UART.
- Monitor the dashboard for live values and alarms.

## Cloud Visualization Example

A simple Node-RED flow can subscribe to `factory/line1/monitoring/#`, parse the JSON payload, and feed the values into:

- Gauges for temperature and humidity
- Trend charts for vibration and temperature
- Alarm indicator widgets for `WARNING` and `ALARM` states
- Event log table for fault history

## Results / Demo

Replace this section with your own lab results or deployment screenshots:

- Screenshot of the STM32 debug session
- Screenshot of the MQTT topic in MQTT Explorer
- Screenshot of the Node-RED dashboard
- Alarm test results under over-temperature or excessive vibration conditions

## Future Improvements

- Add a real DHT22 timing driver instead of simulation fallback
- Add Modbus RTU or CAN for industrial integration
- Replace UART bridge with direct Ethernet using W5500
- Persist telemetry to external flash or SD card during outages
- Add OTA update support on the ESP32 side
- Add sensor calibration storage in flash
- Add TLS-secured MQTT transport

## Author

Developed by **Mohamed Moncef Amor**
Embedded Systems & IoT Engineer

## License

All rights reserved © Mohamed Moncef Amor

This project and its source code are the intellectual property of Mohamed Moncef Amor.
Unauthorized use, reproduction, or distribution is prohibited.
