#include <Wire.h>
#include <math.h>

/*
  SELF-BALANCING TOWER
  PHASE 1: MPU6050 + L298N INTEGRATION
*/
/*
  SELF-BALANCING TOWER
  PHASE 1: MPU6050 + L298N INTEGRATION

  BOARD: Arduino UNO R4 WiFi
  SERIAL: 115200 baud

  MPU6050:
  SDA -> SDA
  SCL -> SCL
  VCC -> 5V (breakout board)
  GND -> GND

  L298N:
  ENA -> Pin 5
  IN1 -> Pin 12
  IN2 -> Pin 11

  IN3 -> Pin 10
  IN4 -> Pin 9
  ENB -> Pin 6

  Motor A: Reversed electrical direction
  Motor B: Normal electrical direction

  IMPORTANT:
  Keep wheels lifted throughout this test.
*/

// ==================================================
// MOTOR PINS
// ==================================================

const int ENA = 5;
const int IN1 = 12;
const int IN2 = 11;

const int IN3 = 10;
const int IN4 = 9;
const int ENB = 6;

// ==================================================
// MPU6050 CONFIGURATION
// ==================================================

const byte MPU_ADDR = 0x68;

const byte REG_PWR_MGMT_1 = 0x6B;
const byte REG_GYRO_CONFIG = 0x1B;
const byte REG_ACCEL_CONFIG = 0x1C;
const byte REG_WHO_AM_I = 0x75;

// Previous calibration values
const float UPRIGHT_OFFSET = 2.18;
const float GYRO_X_BIAS = 272.89;

// Sensor sensitivity assumptions
const float ACCEL_SCALE = 16384.0;
const float GYRO_SCALE = 65.5;

// ==================================================
// COMPLEMENTARY FILTER
// ==================================================

const float ALPHA = 0.98;

float filteredAngle = 0.0;
float accelAngle = 0.0;
float gyroRate = 0.0;

unsigned long previousMicros = 0;

// ==================================================
// MOTOR CONTROL
// ==================================================

const int MOTOR_SPEED = 110;

const float TILT_THRESHOLD = 4.0;

const unsigned long STAGE_DURATION = 10000;

// ==================================================
// SENSOR RAW VALUES
// ==================================================

int16_t axRaw, ayRaw, azRaw;
int16_t gxRaw, gyRaw, gzRaw;

// ==================================================
// MOTOR STOP
// ==================================================

void stopMotors() {

  analogWrite(ENA, 0);
  analogWrite(ENB, 0);

  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);

  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}

// ==================================================
// MOTOR A - REVERSED DIRECTION
// ==================================================

void motorAForward(int speedValue) {

  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);

  analogWrite(ENA, speedValue);
}

void motorAReverse(int speedValue) {

  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);

  analogWrite(ENA, speedValue);
}

// ==================================================
// MOTOR B - NORMAL DIRECTION
// ==================================================

void motorBForward(int speedValue) {

  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);

  analogWrite(ENB, speedValue);
}

void motorBReverse(int speedValue) {

  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);

  analogWrite(ENB, speedValue);
}

// ==================================================
// BOTH MOTORS
// ==================================================

void bothForward() {

  motorAForward(MOTOR_SPEED);
  motorBForward(MOTOR_SPEED);
}

void bothReverse() {

  motorAReverse(MOTOR_SPEED);
  motorBReverse(MOTOR_SPEED);
}

// ==================================================
// MPU6050 REGISTER WRITE
// ==================================================

bool writeRegister(byte reg, byte value) {

  Wire.beginTransmission(MPU_ADDR);

  Wire.write(reg);
  Wire.write(value);

  return Wire.endTransmission() == 0;
}

// ==================================================
// MPU6050 READ WITH THREE RETRIES
// ==================================================

bool readSensorData() {

  for (int attempt = 0; attempt < 3; attempt++) {

    Wire.beginTransmission(MPU_ADDR);
    Wire.write(0x3B);

    if (Wire.endTransmission(false) != 0) {

      delay(2);
      continue;
    }

    uint8_t received =
        Wire.requestFrom(MPU_ADDR, (uint8_t)14);

    if (received != 14) {

      while (Wire.available()) {
        Wire.read();
      }

      delay(2);
      continue;
    }

    uint8_t data[14];

    for (int i = 0; i < 14; i++) {
      data[i] = Wire.read();
    }

    axRaw = (int16_t)((data[0] << 8) | data[1]);
    ayRaw = (int16_t)((data[2] << 8) | data[3]);
    azRaw = (int16_t)((data[4] << 8) | data[5]);

    // Bytes 6 and 7 are temperature

    gxRaw = (int16_t)((data[8] << 8) | data[9]);
    gyRaw = (int16_t)((data[10] << 8) | data[11]);
    gzRaw = (int16_t)((data[12] << 8) | data[13]);

    return true;
  }

  return false;
}

// ==================================================
// COMPLEMENTARY FILTER UPDATE
// ==================================================

bool updateFilter() {

  if (!readSensorData()) {

    stopMotors();
    return false;
  }

  float ay = (float)ayRaw / ACCEL_SCALE;
  float az = (float)azRaw / ACCEL_SCALE;

  // Confirmed pitch axis
  accelAngle = atan2(ay, az) * 180.0 / PI;

  // Apply upright calibration
  accelAngle -= UPRIGHT_OFFSET;

  // Corrected Gyro X
  gyroRate =
      ((float)gxRaw - GYRO_X_BIAS) / GYRO_SCALE;

  unsigned long currentMicros = micros();

  float dt =
      (currentMicros - previousMicros) / 1000000.0;

  previousMicros = currentMicros;

  if (dt <= 0.0 || dt > 0.05) {
    return true;
  }

  // Complementary filter
  filteredAngle =
      ALPHA * (filteredAngle + gyroRate * dt)
      + (1.0 - ALPHA) * accelAngle;

  return true;
}

// ==================================================
// AUTOMATIC MOTOR RESPONSE
// ==================================================

void controlMotors() {

  if (filteredAngle < -TILT_THRESHOLD) {

    // Forward tilt
    bothForward();

  }

  else if (filteredAngle > TILT_THRESHOLD) {

    // Backward tilt
    bothReverse();

  }

  else {

    // Upright zone
    stopMotors();
  }
}

// ==================================================
// WAIT FOR ENTER
// ==================================================

void waitForEnter() {

  while (Serial.available()) {
    Serial.read();
  }

  while (true) {

    if (Serial.available()) {

      char c = Serial.read();

      if (c == '\n' || c == '\r') {
        break;
      }
    }

    if (!updateFilter()) {

      stopMotors();

      Serial.println("MPU READ ERROR WHILE WAITING!");

      while (true) {
        stopMotors();
        delay(100);
      }
    }

    delay(5);
  }
}

// ==================================================
// SENSOR ERROR - SAFE ABORT
// ==================================================

void sensorErrorAbort() {

  stopMotors();

  Serial.println();
  Serial.println("================================");
  Serial.println("MPU READ ERROR!");
  Serial.println("ALL MOTORS STOPPED.");
  Serial.println("TEST ABORTED FOR SAFETY.");
  Serial.println("Check I2C wiring and power.");
  Serial.println("================================");

  while (true) {

    stopMotors();
    delay(100);
  }
}

// ==================================================
// GUIDED MOTOR TEST STAGE
// ==================================================

void runStage(const char* stageName) {

  stopMotors();

  Serial.println();
  Serial.println("--------------------------------");
  Serial.println(stageName);
  Serial.println("Press ENTER to start 10-second test.");
  Serial.println("Send 's' to stop immediately.");
  Serial.println("--------------------------------");

  waitForEnter();

  unsigned long stageStart = millis();
  unsigned long lastPrint = 0;

  Serial.println("TEST STARTED!");

  while (millis() - stageStart < STAGE_DURATION) {

    if (!updateFilter()) {
      sensorErrorAbort();
    }

    controlMotors();

    if (millis() - lastPrint >= 500) {

      lastPrint = millis();

      Serial.print("Angle: ");
      Serial.print(filteredAngle, 2);

      Serial.println(" degrees");
    }

    if (Serial.available()) {

      char c = Serial.read();

      if (c == 's' || c == 'S') {

        stopMotors();

        Serial.println("MANUAL STOP!");
        return;
      }
    }

    delay(5);
  }

  stopMotors();

  Serial.println();
  Serial.println("TEST COMPLETED.");
  Serial.println("Motors stopped.");
}

// ==================================================
// SETUP
// ==================================================

void setup() {

  Serial.begin(115200);

  // Wait for Serial Monitor
  while (!Serial) {
    delay(10);
  }

  delay(1000);

  Serial.println();
  Serial.println("ARDUINO SERIAL CONNECTION SUCCESSFUL!");

  // Motor pins
  pinMode(ENA, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);

  pinMode(ENB, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  stopMotors();

  // I2C
  Wire.begin();

  // Reduced I2C speed
  Wire.setClock(100000);

  Serial.println();
  Serial.println("SELF-BALANCING TOWER");
  Serial.println("PHASE 1: MPU6050 + MOTOR TEST");
  Serial.println();

  // Check MPU connection
  Wire.beginTransmission(MPU_ADDR);

  if (Wire.endTransmission() != 0) {

    Serial.println("MPU6050 NOT FOUND!");

    sensorErrorAbort();
  }

  // Read WHO_AM_I
  byte whoAmI = 0;

  Wire.beginTransmission(MPU_ADDR);
  Wire.write(REG_WHO_AM_I);
  Wire.endTransmission(false);

  if (Wire.requestFrom(MPU_ADDR, (byte)1) == 1) {
    whoAmI = Wire.read();
  }

  Serial.print("Sensor WHO_AM_I: 0x");
  Serial.println(whoAmI, HEX);

  if (whoAmI != 0x68) {

    Serial.println("WARNING: Unexpected sensor ID.");
    Serial.println("Continuing with direct-register setup.");
  }

  // Wake sensor
  if (!writeRegister(REG_PWR_MGMT_1, 0x01)) {

    Serial.println("MPU CONFIGURATION ERROR!");

    sensorErrorAbort();
  }

  // Gyro +/-500 degrees/sec
  if (!writeRegister(REG_GYRO_CONFIG, 0x08)) {
    sensorErrorAbort();
  }

  // Accel +/-2g
  if (!writeRegister(REG_ACCEL_CONFIG, 0x00)) {
    sensorErrorAbort();
  }

  delay(100);

  // Initial sensor reading
  if (!readSensorData()) {
    sensorErrorAbort();
  }

  float ay = (float)ayRaw / ACCEL_SCALE;
  float az = (float)azRaw / ACCEL_SCALE;

  // Initialize filter
  filteredAngle = atan2(ay, az) * 180.0 / PI;
  filteredAngle -= UPRIGHT_OFFSET;

  previousMicros = micros();

  Serial.println();
  Serial.println("PREVIOUS CALIBRATION VALUES LOADED");

  Serial.print("Upright offset: ");
  Serial.println(UPRIGHT_OFFSET);

  Serial.print("Gyro X bias: ");
  Serial.println(GYRO_X_BIAS);

  Serial.println();
  Serial.println("Keep tower upright.");
  Serial.println("Motors are stopped.");
  Serial.println("Press ENTER to begin.");

  waitForEnter();

  // ==================================================
  // STAGE 1: UPRIGHT CHECK
  // ==================================================

  Serial.println();
  Serial.println("STAGE 1: UPRIGHT CHECK");
  Serial.println("Keep tower upright for 10 seconds.");

  unsigned long start = millis();

  while (millis() - start < STAGE_DURATION) {

    if (!updateFilter()) {
      sensorErrorAbort();
    }

    stopMotors();

    delay(5);
  }

  Serial.print("Upright angle: ");
  Serial.println(filteredAngle, 2);

  // ==================================================
  // STAGE 2: FORWARD TILT
  // ==================================================

  runStage("STAGE 2: FORWARD TILT");

  // ==================================================
  // STAGE 3: BACKWARD TILT
  // ==================================================

  runStage("STAGE 3: BACKWARD TILT");

  // ==================================================
  // STAGE 4: FINAL UPRIGHT
  // ==================================================

  Serial.println();
  Serial.println("STAGE 4: FINAL UPRIGHT CHECK");
  Serial.println("Return tower upright.");
  Serial.println("Press ENTER.");

  waitForEnter();

  start = millis();

  while (millis() - start < 3000) {

    if (!updateFilter()) {
      sensorErrorAbort();
    }

    stopMotors();

    delay(5);
  }

  stopMotors();

  Serial.println();
  Serial.println("================================");
  Serial.println("PHASE 1 TEST COMPLETED!");
  Serial.println("All motors stopped.");
  Serial.println("================================");
}

// ==================================================
// MAIN LOOP
// ==================================================

void loop() {

  stopMotors();
  delay(100);
}
