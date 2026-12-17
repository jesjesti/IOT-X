
#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>

Adafruit_MPU6050 mpu;

void setup() {
  Serial.begin(115200);
  delay(2000);

  Serial.println("Starting MPU6050 test...");

  Wire.begin();

  Serial.println("Checking sensor...");

  if (!mpu.begin(0x68, &Wire)) {
    Serial.println("MPU6050 NOT DETECTED!");
    return;
  }

  Serial.println("MPU6050 connected successfully!");
}

void loop() {
  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);

  Serial.print("Gyro X: ");
  Serial.print(g.gyro.x, 4);

  Serial.print(" | Gyro Y: ");
  Serial.print(g.gyro.y, 4);

  Serial.print(" | Gyro Z: ");
  Serial.println(g.gyro.z, 4);

  delay(50);
}
