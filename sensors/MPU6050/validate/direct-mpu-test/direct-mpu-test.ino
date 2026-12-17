
#include <Wire.h>

#define MPU_ADDR 0x68

void writeRegister(byte reg, byte value) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);
  Wire.write(value);
  Wire.endTransmission();
}

int16_t read16(byte reg) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);
  Wire.endTransmission(false);

  Wire.requestFrom(MPU_ADDR, (byte)2);

  if (Wire.available() < 2) return 0;

  int16_t value = Wire.read() << 8;
  value |= Wire.read();

  return value;
}

void setup() {
  Serial.begin(115200);
  Wire.begin();

  delay(1000);

  Serial.println("Direct MPU Sensor Test");

  // Wake up sensor
  writeRegister(0x6B, 0x01);

  // Accelerometer: +/- 2g
  writeRegister(0x1C, 0x00);

  // Gyroscope: +/- 500 degrees/sec
  writeRegister(0x1B, 0x08);

  delay(100);

  Serial.println("Sensor initialized!");
}

void loop() {
  int16_t ax = read16(0x3B);
  int16_t ay = read16(0x3D);
  int16_t az = read16(0x3F);

  int16_t gx = read16(0x43);
  int16_t gy = read16(0x45);
  int16_t gz = read16(0x47);

  Serial.print("Accel X: ");
  Serial.print(ax / 16384.0);

  Serial.print(" | Y: ");
  Serial.print(ay / 16384.0);

  Serial.print(" | Z: ");
  Serial.print(az / 16384.0);

  Serial.print(" || Gyro X: ");
  Serial.print(gx / 65.5);

  Serial.print(" | Y: ");
  Serial.print(gy / 65.5);

  Serial.print(" | Z: ");
  Serial.println(gz / 65.5);

  delay(100);
}
