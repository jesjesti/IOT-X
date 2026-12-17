
/*
  SELF-BALANCING TOWER
  VERSION 1: L298N MOTOR TEST

  Arduino UNO R4 WiFi

  ENA -> Pin 5
  IN1 -> Pin 12
  IN2 -> Pin 11

  IN3 -> Pin 10
  IN4 -> Pin 9
  ENB -> Pin 6

  Motor A direction is REVERSED
  Motor B direction is NORMAL
*/

const int ENA = 5;
const int IN1 = 12;
const int IN2 = 11;

const int IN3 = 10;
const int IN4 = 9;
const int ENB = 6;

const int MOTOR_SPEED = 110;
const unsigned long TEST_DURATION = 2000;

unsigned long testStartTime = 0;
bool testRunning = false;

void stopMotors() {
  analogWrite(ENA, 0);
  analogWrite(ENB, 0);

  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);

  testRunning = false;

  Serial.println("Motors STOPPED.");
}

// Motor A: reversed direction mapping
void motorA(bool forward, int speedValue) {
  digitalWrite(IN1, forward ? LOW : HIGH);
  digitalWrite(IN2, forward ? HIGH : LOW);

  analogWrite(ENA, speedValue);
}

// Motor B: normal direction mapping
void motorB(bool forward, int speedValue) {
  digitalWrite(IN3, forward ? HIGH : LOW);
  digitalWrite(IN4, forward ? LOW : HIGH);

  analogWrite(ENB, speedValue);
}

void startTest(char command) {
  stopMotors();

  switch (command) {

    case 'a':
      Serial.println("Motor A - FORWARD");
      motorA(true, MOTOR_SPEED);
      break;

    case 'A':
      Serial.println("Motor A - REVERSE");
      motorA(false, MOTOR_SPEED);
      break;

    case 'b':
      Serial.println("Motor B - FORWARD");
      motorB(true, MOTOR_SPEED);
      break;

    case 'B':
      Serial.println("Motor B - REVERSE");
      motorB(false, MOTOR_SPEED);
      break;

    case 'f':
      Serial.println("BOTH MOTORS - FORWARD");
      motorA(true, MOTOR_SPEED);
      motorB(true, MOTOR_SPEED);
      break;

    case 'r':
      Serial.println("BOTH MOTORS - REVERSE");
      motorA(false, MOTOR_SPEED);
      motorB(false, MOTOR_SPEED);
      break;

    case 's':
      Serial.println("Manual stop requested.");
      return;

    default:
      Serial.println("Unknown command.");
      return;
  }

  testStartTime = millis();
  testRunning = true;
}

void setup() {
  Serial.begin(115200);

  pinMode(ENA, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);

  pinMode(ENB, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  stopMotors();

  Serial.println();
  Serial.println("================================");
  Serial.println("SELF-BALANCING TOWER");
  Serial.println("L298N MOTOR TEST");
  Serial.println("================================");

  Serial.println("Ensure wheels are lifted!");
  Serial.println();
  Serial.println("a = Motor A forward");
  Serial.println("A = Motor A reverse");
  Serial.println("b = Motor B forward");
  Serial.println("B = Motor B reverse");
  Serial.println("f = Both forward");
  Serial.println("r = Both reverse");
  Serial.println("s = Stop");
  Serial.println();
  Serial.println("Each test runs for 2 seconds.");
}

void loop() {
  if (Serial.available() > 0) {
    char command = Serial.read();

    if (command != '\n' && command != '\r') {
      startTest(command);
    }
  }

  if (testRunning &&
      millis() - testStartTime >= TEST_DURATION) {
    stopMotors();
    Serial.println("Ready for next command.");
  }
}
