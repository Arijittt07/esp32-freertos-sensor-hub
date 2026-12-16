#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>

constexpr uint8_t LED_PIN = 2;
constexpr uint8_t BTN_PIN = 4;

constexpr TickType_t SENSOR_PERIOD_MS = 100;
constexpr TickType_t LED_PERIOD_MS    = 500;
constexpr TickType_t REPORT_PERIOD_MS = 1000;

Adafruit_MPU6050 mpu;

struct SystemTelemetry {
  float ax, ay, az;
  float gx, gy, gz;
  uint32_t sensorPeriodMs;
  uint32_t sensorTimestampMs;
  uint32_t ledPeriodMs;
  uint32_t ledTimestampMs;
};

volatile SystemTelemetry telemetry = {0};

TaskHandle_t sensorTaskHandle = nullptr;
TaskHandle_t ledTaskHandle    = nullptr;
TaskHandle_t reportTaskHandle = nullptr;

void TaskSensorRead(void *pvParameters) {
  TickType_t xLastWakeTime = xTaskGetTickCount();
  uint32_t prevTimeMs = millis();

  for (;;) {
    vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(SENSOR_PERIOD_MS));

    uint32_t nowMs = millis();
    sensors_event_t a, g, temp;
    mpu.getEvent(&a, &g, &temp);

    telemetry.ax = a.acceleration.x;
    telemetry.ay = a.acceleration.y;
    telemetry.az = a.acceleration.z;
    telemetry.gx = g.gyro.x;
    telemetry.gy = g.gyro.y;
    telemetry.gz = g.gyro.z;
    telemetry.sensorPeriodMs    = nowMs - prevTimeMs;
    telemetry.sensorTimestampMs = nowMs;

    prevTimeMs = nowMs;
  }
}

void TaskHeartbeatLED(void *pvParameters) {
  TickType_t xLastWakeTime = xTaskGetTickCount();
  uint32_t prevTimeMs = millis();
  bool ledState = false;

  for (;;) {
    vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(LED_PERIOD_MS));

    uint32_t nowMs = millis();
    ledState = !ledState;
    digitalWrite(LED_PIN, ledState ? HIGH : LOW);

    telemetry.ledPeriodMs    = nowMs - prevTimeMs;
    telemetry.ledTimestampMs = nowMs;

    prevTimeMs = nowMs;
  }
}

void TaskSerialReport(void *pvParameters) {
  TickType_t xLastWakeTime = xTaskGetTickCount();
  uint32_t prevTimeMs = millis();

  Serial.println("==========================================================================");
  Serial.println("Time(ms) | Report_dt | Sensor_dt (t_last) | LED_dt (t_last) | Accel (m/s^2)");
  Serial.println("==========================================================================");

  for (;;) {
    vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(REPORT_PERIOD_MS));

    uint32_t nowMs = millis();
    uint32_t reportPeriodMs = nowMs - prevTimeMs;
    prevTimeMs = nowMs;

    Serial.printf(
      "%8lu | %6lu ms | %6lu ms (%6lu) | %4lu ms (%6lu) | X:%5.2f Y:%5.2f Z:%5.2f\n",
      nowMs,
      reportPeriodMs,
      telemetry.sensorPeriodMs,
      telemetry.sensorTimestampMs,
      telemetry.ledPeriodMs,
      telemetry.ledTimestampMs,
      telemetry.ax,
      telemetry.ay,
      telemetry.az
    );
  }
}

void setup() {
  Serial.begin(115200);
  delay(200);

  pinMode(LED_PIN, OUTPUT);
  pinMode(BTN_PIN, INPUT_PULLUP);

  Wire.begin(21, 22);
  if (!mpu.begin()) {
    Serial.println("[ERROR] Failed to find MPU6050 chip! Check wiring.");
    while (true) {
      vTaskDelay(pdMS_TO_TICKS(1000));
    }
  }

  mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
  mpu.setGyroRange(MPU6050_RANGE_500_DEG);
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);

  Serial.println("[BOOT] MPU6050 initialized. Launching FreeRTOS tasks...");

  xTaskCreate(TaskSensorRead,   "SensorRead",   4096, nullptr, 3, &sensorTaskHandle);
  xTaskCreate(TaskHeartbeatLED, "HeartbeatLED", 2048, nullptr, 2, &ledTaskHandle);
  xTaskCreate(TaskSerialReport, "SerialReport", 4096, nullptr, 1, &reportTaskHandle);
}

void loop() {
  vTaskDelay(pdMS_TO_TICKS(1000));
}