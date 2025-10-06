/*
 * ESP32 BLE Mouse Control with BNO055 IMU (DFRobot_BNO055)
 *
 * This is the main sketch using the fixed BleMouse.cpp
 *
 * Hardware: ESP32 + DFRobot BNO055 (I2C)
 * Libraries: DFRobot_BNO055, ESP32-BLE-Mouse (patched)
 */

#include <Wire.h>
#include <DFRobot_BNO055.h>
#include <BleMouse.h>

// ========== Configuration ==========
#define SENSITIVITY 1.8
#define TRIGGER_THRESHOLD 2.0
#define MAX_SPEED 20.0
#define CALIBRATION_SAMPLES 30
#define POLL_INTERVAL 20

// ========== Objects ==========
typedef DFRobot_BNO055_IIC BNO;
BNO bno(&Wire, 0x28);
BleMouse bleMouse("Rayeed's Air Mouse", "ESP32", 100);

// ========== Calibration State ==========
struct CalibrationData {
  float rollOffset;
  float pitchOffset;
  bool isCalibrated;
} calibration = {0.0, 0.0, false};

// ========== Function Prototypes ==========
void calculateRollPitch(float &roll, float &pitch);
void calibrateIMU();
float calculateSpeed(float angle, float triggerThreshold, float maxSpeed, float sensitivity);

// ========== Setup ==========
void setup() {
  Serial.begin(115200);
  delay(1000);
  Wire.begin();

  Serial.println("\n========================================");
  Serial.println("IMU Mouse Control - ESP32 BLE");
  Serial.println("========================================");

  // Initialize BNO055
  Serial.println("Initializing BNO055...");
  BNO::eStatus_t status = bno.begin();
  while (status != BNO::eStatusOK) {
    Serial.println("BNO055 init failed! Check wiring. Retrying...");
    delay(1000);
    status = bno.begin();
  }
  Serial.println("BNO055 initialized successfully!");

  delay(100);

  // Start BLE Mouse
  Serial.println("Starting BLE Mouse...");
  bleMouse.begin();
  Serial.println("BLE Mouse started. Waiting for connection...");

  while (!bleMouse.isConnected()) {
    Serial.print(".");
    delay(500);
  }
  Serial.println("\nBLE Mouse connected!");

  // Calibrate IMU
  delay(1000);
  calibrateIMU();

  Serial.println("\n========================================");
  Serial.println("CONTROLS:");
  Serial.println("  - Tilt device to move mouse");
  Serial.println("  - Return to neutral to stop");
  Serial.println("  - Movement starts at 5° from neutral");
  Serial.println("========================================\n");
}

// ========== Main Loop ==========
void loop() {
  if (bleMouse.isConnected()) {
    float roll = 0.0, pitch = 0.0;
    calculateRollPitch(roll, pitch);

    float calibratedRoll = roll - calibration.rollOffset;
    float calibratedPitch = pitch - calibration.pitchOffset ;

    float speedX = calculateSpeed(calibratedRoll, TRIGGER_THRESHOLD, MAX_SPEED, SENSITIVITY);
    float speedY = calculateSpeed(calibratedPitch, TRIGGER_THRESHOLD, MAX_SPEED, SENSITIVITY);

    if (speedX != 0 || speedY != 0) {
      bleMouse.move((int8_t)speedX, (int8_t)speedY);

      static unsigned long lastPrint = 0;
      if (millis() - lastPrint > 500) {
        Serial.printf("Roll: %6.2f° | Pitch: %6.2f° | Speed: (%6.2f, %6.2f)\n", 
                      calibratedRoll, calibratedPitch, speedX, speedY);
        lastPrint = millis();
      }
    }
  } else {
    Serial.println("BLE disconnected. Waiting...");
    delay(1000);
  }

  delay(POLL_INTERVAL);
}

// ========== Calculate Roll and Pitch ==========
void calculateRollPitch(float &roll, float &pitch) {
  auto eul = bno.getEul();
  const float tiny = 1e-4;
  if (fabs(eul.roll) > tiny || fabs(eul.pitch) > tiny) {
    roll = eul.roll;
    pitch = eul.pitch;
    return;
  }

  auto lia = bno.getAxis(BNO::eAxisLia);
  if (fabs(lia.x) > tiny || fabs(lia.y) > tiny || fabs(lia.z) > tiny) {
    float ax = lia.x;
    float ay = lia.y;
    float az = lia.z;

    roll = atan2(ay, az) * 180.0 / PI;
    pitch = atan2(-ax, sqrt(ay * ay + az * az)) * 180.0 / PI;
    return;
  }

  auto grav = bno.getAxis(BNO::eAxisGrv);
  if (fabs(grav.x) > tiny || fabs(grav.y) > tiny || fabs(grav.z) > tiny) {
    float gx = grav.x;
    float gy = grav.y;
    float gz = grav.z;

    roll = atan2(gy, gz) * 180.0 / PI;
    pitch = atan2(-gx, sqrt(gy * gy + gz * gz)) * 180.0 / PI;
    return;
  }

  roll = 0.0;
  pitch = 0.0;
}

// ========== Calibrate IMU ==========
void calibrateIMU() {
  Serial.println("\n========================================");
  Serial.println("Calibrating IMU - Keep sensor STILL!");
  Serial.printf("Taking %d samples...\n", CALIBRATION_SAMPLES);
  Serial.println("========================================");

  float rollSum = 0.0;
  float pitchSum = 0.0;
  int validSamples = 0;

  for (int i = 0; i < CALIBRATION_SAMPLES; i++) {
    float roll = 0.0, pitch = 0.0;
    calculateRollPitch(roll, pitch);

    rollSum += roll;
    pitchSum += pitch;
    validSamples++;

    Serial.printf("  Sample %2d/%2d: Roll=%6.2f°, Pitch=%6.2f°\n", 
                  i + 1, CALIBRATION_SAMPLES, roll, pitch);

    delay(50);
  }

  if (validSamples > 0) {
    calibration.rollOffset = rollSum / validSamples;
    calibration.pitchOffset = pitchSum / validSamples;
    calibration.isCalibrated = true;

    Serial.println("\n========================================");
    Serial.println("Calibration complete!");
    Serial.printf("Neutral: Roll=%.2f°, Pitch=%.2f°\n", 
                  calibration.rollOffset, calibration.pitchOffset);
    Serial.println("========================================");
  } else {
    Serial.println("Calibration failed! Using 0,0");
    calibration.rollOffset = 0.0;
    calibration.pitchOffset = 0.0;
  }
}

// ========== Calculate Speed ==========
float calculateSpeed(float angle, float triggerThreshold, float maxSpeed, float sensitivity) {
  float absAngle = abs(angle);

  if (absAngle < triggerThreshold) {
    return 0.0;
  }

  float normalized = (absAngle - triggerThreshold) / (90.0 - triggerThreshold);
  normalized = constrain(normalized, 0.0, 1.0);

  float speed = normalized * maxSpeed * sensitivity;

  return (angle > 0) ? speed : -speed;
}