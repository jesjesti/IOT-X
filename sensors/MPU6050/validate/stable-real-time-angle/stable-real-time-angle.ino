
#include <Wire.h>

void setup() {
  Serial.begin(115200);
  Wire.begin();

  delay(1000);

  Wire.beginTransmission(0x68);
  Wire.write(0x75);  // WHO_AM_I register

  if (Wire.endTransmission(false) != 0) {
    Serial.println("Register communication failed!");
    return;
  }

  Wire.requestFrom(0x68, 1);

  if (Wire.available()) {
    byte identity = Wire.read();

    Serial.print("WHO_AM_I: 0x");
    Serial.println(identity, HEX);

    if (identity == 0x68) {
      Serial.println("MPU6050 identity confirmed!");
    }
  } else {
    Serial.println("No register data received!");
  }
}

void loop() {
}
