
#include <Wire.h>

/*
  SELF-BALANCING TOWER
  PHASE 1: MPU6050 + L298N INTERFERENCE DIAGNOSTIC

  BOARD: Arduino UNO R4 WiFi
  SERIAL MONITOR: 115200 baud

  PURPOSE:
  Identify whether operating the L298N motors interrupts
  communication between Arduino and MPU6050.

  MOTOR CONNECTIONS:
  ENA -> Pin 5
  IN1 -> Pin 12
  IN2 -> Pin 11

  IN3 -> Pin 10
  IN4 -> Pin 9
  ENB -> Pin 6

  MPU6050:
  SDA -> SDA
  SCL -> SCL
  VCC -> 5V (breakout board)
  GND -> GND

  MOTOR DIRECTION:
  Motor A: Reversed electrical direction
  Motor B: Normal electrical direction

  IMPORTANT:
  1. Keep both wheels lifted throughout testing.
  2. Keep a way to disconnect motor power immediately.
  3. Do not touch rotating wheels.
  4. Do not change wiring while powered.
  5. Motor speed is limited to PWM 110.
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
// MPU CONFIGURATION
// ==================================================

const byte MPU_ADDR = 0x68;

const byte REG_PWR_MGMT_1 = 0x6B;
const byte REG_GYRO_CONFIG = 0x1B;
const byte REG_ACCEL_CONFIG = 0x1C;
const byte REG_WHO_AM_I = 0x75;

// ==================================================
// TEST CONFIGURATION
// ==================================================

const int MOTOR_SPEED = 110;

const unsigned long TEST_DURATION = 10000;
const unsigned long PRINT_INTERVAL = 500;

const int MAX_READ_ATTEMPTS = 3;

// ==================================================
// RAW SENSOR VALUES
// ==================================================

int16_t axRaw, ayRaw, azRaw;
int16_t gxRaw, gyRaw, gzRaw;

// ==================================================
// DIAGNOSTIC STATISTICS
// ==================================================

struct DiagnosticStats {

  unsigned long successfulReads;
  unsigned long failedReads;

  unsigned long i2cErrors;
  unsigned long shortReads;

  unsigned long recoveredReads;

  byte lastErrorCode;
  int lastReceivedBytes;
};

DiagnosticStats stats;

// ==================================================
// STAGE RESULTS
// ==================================================

struct StageResult {

  const char* name;

  unsigned long successfulReads;
  unsigned long failedReads;
  unsigned long i2cErrors;
  unsigned long shortReads;
  unsigned long recoveredReads;

  bool completed;
};

StageResult results[4];

// ==================================================
// MOTOR CONTROL
// ==================================================

void stopMotors() {

  analogWrite(ENA, 0);
  analogWrite(ENB, 0);

  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);

  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}

void motorAForward(int speedValue) {

  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);

  analogWrite(ENA, speedValue);
}

void motorBForward(int speedValue) {

  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);

  analogWrite(ENB, speedValue);
}

void bothMotorsForward() {

  motorAForward(MOTOR_SPEED);
  motorBForward(MOTOR_SPEED);
}

// ==================================================
// SENSOR REGISTER WRITE
// ==================================================

bool writeRegister(byte reg, byte value) {

  Wire.beginTransmission(MPU_ADDR);

  Wire.write(reg);
  Wire.write(value);

  return Wire.endTransmission() == 0;
}

// ==================================================
// SENSOR REGISTER READ
// ==================================================

bool readRegister(byte reg, byte &value) {

  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);

  if (Wire.endTransmission(false) != 0) {
    return false;
  }

  if (Wire.requestFrom(MPU_ADDR, (uint8_t)1) != 1) {
    return false;
  }

  value = Wire.read();

  return true;
}

// ==================================================
// RESET STATISTICS
// ==================================================

void resetStats() {

  stats.successfulReads = 0;
  stats.failedReads = 0;

  stats.i2cErrors = 0;
  stats.shortReads = 0;

  stats.recoveredReads = 0;

  stats.lastErrorCode = 0;
  stats.lastReceivedBytes = 0;
}

// ==================================================
// MPU SENSOR READ
// ==================================================

bool readSensorData() {

  for (int attempt = 0;
       attempt < MAX_READ_ATTEMPTS;
       attempt++) {

    // Select starting register

    Wire.beginTransmission(MPU_ADDR);
    Wire.write(0x3B);

    byte error = Wire.endTransmission(false);

    if (error != 0) {

      stats.i2cErrors++;

      stats.lastErrorCode = error;
      stats.lastReceivedBytes = 0;

      delay(2);
      continue;
    }

    // Request 14 bytes

    uint8_t received =
        Wire.requestFrom(MPU_ADDR, (uint8_t)14);

    if (received != 14) {

      stats.shortReads++;

      stats.lastReceivedBytes = received;
      stats.lastErrorCode = 100 + received;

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

    // Accelerometer

    axRaw = (int16_t)((data[0] << 8) | data[1]);
    ayRaw = (int16_t)((data[2] << 8) | data[3]);
    azRaw = (int16_t)((data[4] << 8) | data[5]);

    // Bytes 6 and 7 are temperature

    // Gyroscope

    gxRaw = (int16_t)((data[8] << 8) | data[9]);
    gyRaw = (int16_t)((data[10] << 8) | data[11]);
    gzRaw = (int16_t)((data[12] << 8) | data[13]);

    stats.successfulReads++;

    if (attempt > 0) {
      stats.recoveredReads++;
    }

    return true;
  }

  // All three attempts failed

  stats.failedReads++;

  return false;
}

// ==================================================
// PRINT CURRENT STATISTICS
// ==================================================

void printLiveStatus() {

  Serial.print("MPU: OK");

  Serial.print(" | Accel Y: ");
  Serial.print(ayRaw);

  Serial.print(" | Gyro X: ");
  Serial.print(gxRaw);

  Serial.print(" | Successful: ");
  Serial.print(stats.successfulReads);

  Serial.print(" | Failed: ");
  Serial.print(stats.failedReads);

  Serial.print(" | Recovered: ");
  Serial.println(stats.recoveredReads);
}

// ==================================================
// PRINT STAGE SUMMARY
// ==================================================

void printStageSummary(int stage) {

  Serial.println();
  Serial.println("================================");
  Serial.println("STAGE DIAGNOSTIC SUMMARY");
  Serial.println("================================");

  Serial.print("Test: ");
  Serial.println(results[stage].name);

  Serial.print("Successful MPU reads: ");
  Serial.println(stats.successfulReads);

  Serial.print("Failed MPU reads: ");
  Serial.println(stats.failedReads);

  Serial.print("I2C transaction errors: ");
  Serial.println(stats.i2cErrors);

  Serial.print("Incomplete I2C reads: ");
  Serial.println(stats.shortReads);

  Serial.print("Recovered reads: ");
  Serial.println(stats.recoveredReads);

  Serial.print("Last I2C error code: ");
  Serial.println(stats.lastErrorCode);

  Serial.println("================================");

  results[stage].successfulReads = stats.successfulReads;
  results[stage].failedReads = stats.failedReads;
  results[stage].i2cErrors = stats.i2cErrors;
  results[stage].shortReads = stats.shortReads;
  results[stage].recoveredReads = stats.recoveredReads;

  results[stage].completed = (stats.failedReads == 0);
}

// ==================================================
// WAIT FOR ENTER
// ==================================================

void waitForEnter() {

  // Clear previous Serial input

  while (Serial.available()) {
    Serial.read();
  }

  Serial.println();
  Serial.println("Press ENTER when ready...");

  while (true) {

    if (Serial.available()) {

      char c = Serial.read();

      if (c == '\n' || c == '\r') {
        return;
      }
    }

    delay(10);
  }
}

// ==================================================
// SENSOR FAILURE - SAFETY ABORT
// ==================================================

void sensorErrorAbort(int stage) {

  stopMotors();

  Serial.println();
  Serial.println("!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!");
  Serial.println("MPU6050 COMMUNICATION FAILURE!");
  Serial.println("!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!");

  Serial.println("ALL MOTORS STOPPED.");
  Serial.println("DIAGNOSTIC ABORTED.");

  printStageSummary(stage);

  Serial.println();
  Serial.println("Check the following:");
  Serial.println("1. 5V supply stability.");
  Serial.println("2. Common GND connections.");
  Serial.println("3. MPU SDA and SCL wiring.");
  Serial.println("4. Motor electrical interference.");
  Serial.println("5. Power supply current capacity.");

  while (true) {

    stopMotors();
    delay(100);
  }
}

// ==================================================
// RUN ONE DIAGNOSTIC STAGE
// ==================================================

void runStage(
    int stage,
    const char* stageName,
    int motorMode) {

  stopMotors();

  results[stage].name = stageName;
  results[stage].completed = false;

  Serial.println();
  Serial.println("================================");
  Serial.println(stageName);
  Serial.println("================================");

  if (motorMode == 0) {

    Serial.println("Motor condition: BOTH STOPPED");
  }

  else if (motorMode == 1) {

    Serial.println("Motor condition: MOTOR A ONLY");
  }

  else if (motorMode == 2) {

    Serial.println("Motor condition: MOTOR B ONLY");
  }

  else if (motorMode == 3) {

    Serial.println("Motor condition: BOTH MOTORS");
  }

  Serial.println();
  Serial.println("Test duration: 10 seconds");
  Serial.println("Motor PWM: 110");
  Serial.println();
  Serial.println("Keep wheels lifted!");
  Serial.println("Press ENTER to start.");
  Serial.println("Send 's' to stop the current test.");
  
  waitForEnter();

  resetStats();

  Serial.println();
  Serial.println("TEST STARTED!");

  // Start selected motor condition

  if (motorMode == 1) {
    motorAForward(MOTOR_SPEED);
  }

  else if (motorMode == 2) {
    motorBForward(MOTOR_SPEED);
  }

  else if (motorMode == 3) {
    bothMotorsForward();
  }

  unsigned long stageStart = millis();
  unsigned long lastPrint = 0;

  bool manuallyStopped = false;

  while (millis() - stageStart < TEST_DURATION) {

    // Read MPU continuously

    if (!readSensorData()) {

      sensorErrorAbort(stage);
    }

    // Live output every 500ms

    if (millis() - lastPrint >= PRINT_INTERVAL) {

      lastPrint = millis();

      printLiveStatus();
    }

    // Manual stop command

    while (Serial.available()) {

      char c = Serial.read();

      if (c == 's' || c == 'S') {

        manuallyStopped = true;
        break;
      }
    }

    if (manuallyStopped) {
      break;
    }

    delay(5);
  }

  // Stop motors after test

  stopMotors();

  Serial.println();

  if (manuallyStopped) {
    Serial.println("MANUAL STOP REQUESTED.");
  }
  else {
    Serial.println("TEST COMPLETED.");
  }

  printStageSummary(stage);

  if (manuallyStopped) {

    Serial.println();
    Serial.println("This stage was stopped early.");
    Serial.println("Its results are not a full-duration test.");

    results[stage].completed = false;
  }
}

// ==================================================
// FINAL DIAGNOSTIC REPORT
// ==================================================

void printFinalReport() {

  Serial.println();
  Serial.println();
  Serial.println("################################");
  Serial.println("FINAL DIAGNOSTIC REPORT");
  Serial.println("################################");

  for (int i = 0; i < 4; i++) {

    Serial.println();

    Serial.print("STAGE ");
    Serial.print(i + 1);
    Serial.print(": ");

    Serial.println(results[i].name);

    Serial.print("Successful reads: ");
    Serial.println(results[i].successfulReads);

    Serial.print("Failed reads: ");
    Serial.println(results[i].failedReads);

    Serial.print("I2C errors: ");
    Serial.println(results[i].i2cErrors);

    Serial.print("Recovered reads: ");
    Serial.println(results[i].recoveredReads);

    if (results[i].completed) {
      Serial.println("Status: COMPLETED");
    }
    else {
      Serial.println("Status: INCOMPLETE");
    }
  }

  Serial.println();
  Serial.println("################################");

  Serial.println("DIAGNOSTIC FINISHED.");
  Serial.println("ALL MOTORS STOPPED.");

  Serial.println();
  Serial.println("Compare the failed and recovered");
  Serial.println("read counts across all four stages.");

  Serial.println("################################");
}

// ==================================================
// SETUP
// ==================================================

void setup() {

  Serial.begin(115200);

  // This diagnostic requires Serial Monitor.

  while (!Serial) {
    delay(10);
  }

  delay(1000);

  Serial.println();
  Serial.println("================================");
  Serial.println("SELF-BALANCING TOWER");
  Serial.println("MPU6050 + L298N DIAGNOSTIC");
  Serial.println("================================");

  // Configure motor pins

  pinMode(ENA, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);

  pinMode(ENB, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  stopMotors();

  // Initialize I2C

  Wire.begin();
  Wire.setClock(100000);

  Serial.println();
  Serial.println("Checking MPU6050...");

  Wire.beginTransmission(MPU_ADDR);

  if (Wire.endTransmission() != 0) {

    Serial.println("MPU6050 NOT DETECTED!");

    while (true) {
      stopMotors();
      delay(100);
    }
  }

  // Read sensor identity

  byte whoAmI = 0;

  if (!readRegister(REG_WHO_AM_I, whoAmI)) {

    Serial.println("WHO_AM_I READ FAILED!");

    while (true) {
      stopMotors();
      delay(100);
    }
  }

  Serial.print("Sensor WHO_AM_I: 0x");
  Serial.println(whoAmI, HEX);

  if (whoAmI != 0x68) {

    Serial.println("WARNING: Unexpected sensor ID.");
    Serial.println("Continuing with direct-register setup.");
  }

  // Configure sensor

  if (!writeRegister(REG_PWR_MGMT_1, 0x01)) {

    Serial.println("MPU WAKE-UP FAILED!");

    while (true) {
      stopMotors();
      delay(100);
    }
  }

  if (!writeRegister(REG_GYRO_CONFIG, 0x08)) {

    Serial.println("GYRO CONFIGURATION FAILED!");

    while (true) {
      stopMotors();
      delay(100);
    }
  }

  if (!writeRegister(REG_ACCEL_CONFIG, 0x00)) {

    Serial.println("ACCEL CONFIGURATION FAILED!");

    while (true) {
      stopMotors();
      delay(100);
    }
  }

  delay(100);

  // Initial sensor read

  resetStats();

  if (!readSensorData()) {

    Serial.println("INITIAL SENSOR READ FAILED!");

    while (true) {
      stopMotors();
      delay(100);
    }
  }

  Serial.println();
  Serial.println("MPU6050 INITIALIZATION SUCCESSFUL!");

  Serial.print("Initial Accel Y: ");
  Serial.println(ayRaw);

  Serial.print("Initial Gyro X: ");
  Serial.println(gxRaw);

  Serial.println();
  Serial.println("MOTOR OUTPUTS ARE STOPPED.");

  // User instructions

  Serial.println();
  Serial.println("IMPORTANT PRE-TEST CHECKLIST");
  Serial.println("--------------------------------");
  Serial.println("1. Keep both wheels lifted.");
  Serial.println("2. Connect the 12V motor supply.");
  Serial.println("3. Ensure L298N is powered.");
  Serial.println("4. Keep all wiring connected.");
  Serial.println("5. Keep a motor power cutoff ready.");
  Serial.println("6. Do not touch rotating wheels.");
  Serial.println("--------------------------------");

  Serial.println();
  Serial.println("FOUR TESTS WILL BE PERFORMED:");
  Serial.println("1. Driver ON, motors STOPPED.");
  Serial.println("2. Motor A running alone.");
  Serial.println("3. Motor B running alone.");
  Serial.println("4. Both motors running.");

  Serial.println();
  Serial.println("Each test lasts 10 seconds.");
  Serial.println("Motor speed is PWM 110.");

  waitForEnter();

  // ==================================================
  // STAGE 1: DRIVER POWERED, MOTORS STOPPED
  // ==================================================

  runStage(
    0,
    "STAGE 1: DRIVER ON - MOTORS STOPPED",
    0
  );

  // ==================================================
  // STAGE 2: MOTOR A ONLY
  // ==================================================

  runStage(
    1,
    "STAGE 2: MOTOR A ONLY",
    1
  );

  // ==================================================
  // STAGE 3: MOTOR B ONLY
  // ==================================================

  runStage(
    2,
    "STAGE 3: MOTOR B ONLY",
    2
  );

  // ==================================================
  // STAGE 4: BOTH MOTORS
  // ==================================================

  runStage(
    3,
    "STAGE 4: BOTH MOTORS",
    3
  );

  // Final report

  stopMotors();

  printFinalReport();
}

// ==================================================
// MAIN LOOP
// ==================================================

void loop() {

  stopMotors();
  delay(100);
}
