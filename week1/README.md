# Week 1: FreeRTOS Tasks & Scheduling (ESP32 Sensor Hub)

- **Wokwi Simulation Link:** `<PASTE_YOUR_SAVED_WOKWI_LINK_HERE>`

## Hardware & Circuit Summary
- **MCU:** ESP32 DevKit v4
- **IMU Sensor:** MPU6050 (`VCC -> 3V3`, `GND -> GND`, `SDA -> GPIO 21`, `SCL -> GPIO 22`)
- **Heartbeat LED:** Red LED + `220 Ω` resistor (`GPIO 2 -> 220 Ω -> LED Anode`, `LED Cathode -> GND`)
- **Pushbutton (prepared for Week 2 interrupt):** Connected across `GPIO 4` (`INPUT_PULLUP`) and `GND`

## FreeRTOS Task Architecture & Priority Diagram

```text
+-------------------------------------------------------------------+
|                   ESP32 FreeRTOS Scheduler                        |
+-------------------------------------------------------------------+
        |                         |                         |
        v                         v                         v
+-------------------+   +-------------------+   +-------------------+
|  TaskSensorRead   |   | TaskHeartbeatLED  |   | TaskSerialReport  |
|   Priority: 3     |   |   Priority: 2     |   |   Priority: 1     |
|  Period: 100 ms   |   |  Period: 500 ms   |   |  Period: 1000 ms  |
| (vTaskDelayUntil) |   | (vTaskDelayUntil) |   | (vTaskDelayUntil) |
+-------------------+   +-------------------+   +-------------------+
        |                         |                         |
        v                         v                         v
 Reads MPU6050 I2C         Toggles GPIO 2          Formats & prints
 (Accel + Gyro) &          LED state & records     timing metrics +
 records timestamp         toggle period           telemetry to UART
