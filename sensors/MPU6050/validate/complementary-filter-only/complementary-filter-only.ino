
#include <Wire.h>
#include <math.h>

#define MPU_ADDR 0x68

const float ACCEL_SCALE = 16384.0;
const float GYRO_SCALE = 65.5;
const float ALPHA = 0.98;

float gyroBiasX = 0;
float uprightAngle = 0;
float filteredAngle = 0;

unsigned long previousTime = 0;

struct StageData {
  int samples = 0;

  double accelSum = 0;
  double filteredSum = 0;
  double gyroSum = 0;

  float minAngle = 999;
  float maxAngle = -999;

  float finalAngle = 0;
};

int16_t read16(byte reg) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);

  if (Wire.endTransmission(false) != 0) return 0;
  if (Wire.requestFrom(MPU_ADDR, (byte)2) != 2) return 0;

  uint8_t hi = Wire.read();
  uint8_t lo = Wire.read();

  return (int16_t)(((uint16_t)hi << 8) | lo);
}

void writeRegister(byte reg, byte value) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);
  Wire.write(value);
  Wire.endTransmission();
}

float readAccelAngle() {
  float ay = read16(0x3D) / ACCEL_SCALE;
  float az = read16(0x3F) / ACCEL_SCALE;

  return atan2(ay, az) * 180.0 / PI;
}

void waitForEnter() {
  while (Serial.available()) Serial.read();

  while (!Serial.available()) {
    delay(10);
  }

  while (Serial.available()) Serial.read();
}

void calibrateSensor() {

  Serial.println();
  Serial.println("CALIBRATION");
  Serial.println("Place tower upright and keep it completely still.");
  Serial.println("Press ENTER when ready.");

  waitForEnter();

  long gyroSum = 0;
  double angleSum = 0;

  for (int i = 0; i < 1000; i++) {
    gyroSum += read16(0x43);
    angleSum += readAccelAngle();
    delay(5);
  }

  gyroBiasX = gyroSum / 1000.0;
  uprightAngle = angleSum / 1000.0;

  Serial.println("Calibration completed!");

  Serial.print("Upright angle offset: ");
  Serial.println(uprightAngle, 2);

  Serial.print("Gyro X bias: ");
  Serial.println(gyroBiasX, 2);

  filteredAngle = readAccelAngle() - uprightAngle;
}

void runStage(const char* stageName, const char* instruction) {

  Serial.println();
  Serial.println("--------------------------------");
  Serial.println(stageName);
  Serial.println(instruction);
  Serial.println("Press ENTER to START 5-second measurement.");

  waitForEnter();

  StageData d;

  unsigned long startTime = millis();
  previousTime = micros();

  while (millis() - startTime < 5000) {

    unsigned long now = micros();
    float dt = (now - previousTime) / 1000000.0;
    previousTime = now;

    if (dt <= 0 || dt > 0.1) continue;

    float accel = readAccelAngle() - uprightAngle;

    float gyro =
      (read16(0x43) - gyroBiasX) / GYRO_SCALE;

    float gyroAngle = filteredAngle + gyro * dt;

    filteredAngle =
      ALPHA * gyroAngle + (1.0 - ALPHA) * accel;

    d.samples++;

    d.accelSum += accel;
    d.filteredSum += filteredAngle;
    d.gyroSum += gyro;

    if (filteredAngle < d.minAngle)
      d.minAngle = filteredAngle;

    if (filteredAngle > d.maxAngle)
      d.maxAngle = filteredAngle;

    d.finalAngle = filteredAngle;

    delay(5);
  }

  Serial.println();
  Serial.println("STAGE RESULTS");

  Serial.print("Samples collected: ");
  Serial.println(d.samples);

  if (d.samples == 0) {
    Serial.println("ERROR: No valid samples collected.");
    return;
  }

  Serial.print("Average accelerometer angle: ");
  Serial.print(d.accelSum / d.samples, 2);
  Serial.println(" deg");

  Serial.print("Average filtered angle: ");
  Serial.print(d.filteredSum / d.samples, 2);
  Serial.println(" deg");

  Serial.print("Final filtered angle: ");
  Serial.print(d.finalAngle, 2);
  Serial.println(" deg");

  Serial.print("Filtered angle min/max: ");
  Serial.print(d.minAngle, 2);
  Serial.print(" / ");
  Serial.print(d.maxAngle, 2);
  Serial.println(" deg");

  Serial.print("Average gyro rate: ");
  Serial.print(d.gyroSum / d.samples, 2);
  Serial.println(" deg/s");

  Serial.println("--------------------------------");
}

void setup() {

  Serial.begin(115200);
  Wire.begin();

  delay(1000);

  writeRegister(0x6B, 0x01);
  writeRegister(0x1B, 0x08);
  writeRegister(0x1C, 0x00);

  delay(500);

  Serial.println();
  Serial.println("COMPLEMENTARY FILTER DIAGNOSTIC");
  Serial.println("Serial Monitor: 115200 baud");

  calibrateSensor();

  runStage(
    "STAGE 1: UPRIGHT STATIONARY",
    "Keep tower upright and completely still."
  );

  runStage(
    "STAGE 2: FORWARD TILT",
    "Slowly tilt FORWARD 15-20 degrees and HOLD."
  );

  runStage(
    "STAGE 3: RETURN UPRIGHT",
    "Return tower to upright position and HOLD."
  );

  runStage(
    "STAGE 4: BACKWARD TILT",
    "Slowly tilt BACKWARD 15-20 degrees and HOLD."
  );

  runStage(
    "STAGE 5: FINAL UPRIGHT",
    "Return tower upright and HOLD."
  );

  Serial.println();
  Serial.println("================================");
  Serial.println("ALL COMPLEMENTARY FILTER TESTS COMPLETED!");
  Serial.println("Copy the complete report and share it.");
  Serial.println("================================");
}

void loop() {
}
