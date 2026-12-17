
#include <Wire.h>
#include <math.h>

#define MPU_ADDR 0x68

const float ACCEL_SCALE = 16384.0;
const float GYRO_SCALE = 65.5;

float gyroBiasX = 0;
float gyroBiasY = 0;
float gyroBiasZ = 0;

float uprightAngle = 0;

struct TestData {
  long count = 0;

  double axSum = 0;
  double aySum = 0;
  double azSum = 0;

  double gxSum = 0;
  double gySum = 0;
  double gzSum = 0;

  float gxMin = 9999;
  float gxMax = -9999;
  float gyMin = 9999;
  float gyMax = -9999;
  float gzMin = 9999;
  float gzMax = -9999;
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

float getAccelAngle() {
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
  Serial.println("Keep tower upright and completely still.");
  Serial.println("Press ENTER when ready.");

  waitForEnter();

  double angleSum = 0;
  long gxSum = 0;
  long gySum = 0;
  long gzSum = 0;

  for (int i = 0; i < 1000; i++) {
    angleSum += getAccelAngle();

    gxSum += read16(0x43);
    gySum += read16(0x45);
    gzSum += read16(0x47);

    delay(5);
  }

  uprightAngle = angleSum / 1000.0;

  gyroBiasX = gxSum / 1000.0;
  gyroBiasY = gySum / 1000.0;
  gyroBiasZ = gzSum / 1000.0;

  Serial.println("Calibration completed!");

  Serial.print("Upright angle: ");
  Serial.println(uprightAngle, 2);

  Serial.print("Gyro bias raw X/Y/Z: ");
  Serial.print(gyroBiasX, 2);
  Serial.print(" / ");
  Serial.print(gyroBiasY, 2);
  Serial.print(" / ");
  Serial.println(gyroBiasZ, 2);
}

void runTest(String stageName) {

  Serial.println();
  Serial.println("--------------------------------");
  Serial.println(stageName);
  Serial.println("Prepare your tower.");
  Serial.println("Press ENTER to START 5-second capture.");
  waitForEnter();

  TestData d;

  unsigned long start = millis();

  while (millis() - start < 5000) {

    float ax = read16(0x3B) / ACCEL_SCALE;
    float ay = read16(0x3D) / ACCEL_SCALE;
    float az = read16(0x3F) / ACCEL_SCALE;

    float gx = (read16(0x43) - gyroBiasX) / GYRO_SCALE;
    float gy = (read16(0x45) - gyroBiasY) / GYRO_SCALE;
    float gz = (read16(0x47) - gyroBiasZ) / GYRO_SCALE;

    d.count++;

    d.axSum += ax;
    d.aySum += ay;
    d.azSum += az;

    d.gxSum += gx;
    d.gySum += gy;
    d.gzSum += gz;

    d.gxMin = min(d.gxMin, gx);
    d.gxMax = max(d.gxMax, gx);

    d.gyMin = min(d.gyMin, gy);
    d.gyMax = max(d.gyMax, gy);

    d.gzMin = min(d.gzMin, gz);
    d.gzMax = max(d.gzMax, gz);

    delay(10);
  }

  float avgAX = d.axSum / d.count;
  float avgAY = d.aySum / d.count;
  float avgAZ = d.azSum / d.count;

  float avgGX = d.gxSum / d.count;
  float avgGY = d.gySum / d.count;
  float avgGZ = d.gzSum / d.count;

  float angle = atan2(avgAY, avgAZ) * 180.0 / PI;
  angle -= uprightAngle;

  Serial.println();
  Serial.println("CAPTURE COMPLETE");
  Serial.print("Samples: ");
  Serial.println(d.count);

  Serial.println("Average accelerometer (g):");
  Serial.print("X: "); Serial.print(avgAX, 3);
  Serial.print(" | Y: "); Serial.print(avgAY, 3);
  Serial.print(" | Z: "); Serial.println(avgAZ, 3);

  Serial.println("Average corrected gyro (deg/s):");
  Serial.print("X: "); Serial.print(avgGX, 2);
  Serial.print(" | Y: "); Serial.print(avgGY, 2);
  Serial.print(" | Z: "); Serial.println(avgGZ, 2);

  Serial.println("Gyro minimum / maximum (deg/s):");
  Serial.print("X: "); Serial.print(d.gxMin, 2);
  Serial.print(" / "); Serial.println(d.gxMax, 2);

  Serial.print("Y: "); Serial.print(d.gyMin, 2);
  Serial.print(" / "); Serial.println(d.gyMax, 2);

  Serial.print("Z: "); Serial.print(d.gzMin, 2);
  Serial.print(" / "); Serial.println(d.gzMax, 2);

  Serial.print("Average tilt angle: ");
  Serial.print(angle, 2);
  Serial.println(" degrees");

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

  Serial.println("MPU6050 MOVEMENT DIAGNOSTIC");
  Serial.println("Serial Monitor: 115200 baud");

  calibrateSensor();

  runTest("STAGE 1: UPRIGHT STATIONARY");
  runTest("STAGE 2: FORWARD TILT");
  runTest("STAGE 3: RETURN UPRIGHT");
  runTest("STAGE 4: BACKWARD TILT");
  runTest("STAGE 5: FINAL UPRIGHT");

  Serial.println();
  Serial.println("ALL TESTS COMPLETED!");
  Serial.println("Copy the complete summary and share it.");
}

void loop() {
}
