
#include <Wire.h>

#define MPU_ADDR 0x68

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

void setup() {
  Serial.begin(115200);
  Wire.begin();

  delay(1000);

  writeRegister(0x6B, 0x01); // Wake sensor
  writeRegister(0x1B, 0x08); // Gyro +/-500 dps
  writeRegister(0x1C, 0x00); // Accel +/-2g

  delay(500);

  long sumX = 0, sumY = 0, sumZ = 0;

  Serial.println("Keep sensor completely still...");
  delay(2000);

  for (int i = 0; i < 500; i++) {
    sumX += read16(0x43);
    sumY += read16(0x45);
    sumZ += read16(0x47);
    delay(5);
  }

  Serial.println("GYRO RAW BIAS:");

  Serial.print("X: ");
  Serial.println(sumX / 500.0);

  Serial.print("Y: ");
  Serial.println(sumY / 500.0);

  Serial.print("Z: ");
  Serial.println(sumZ / 500.0);
}

void loop() {
}
