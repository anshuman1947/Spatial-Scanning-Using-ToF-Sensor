#include <Wire.h>
#include <Adafruit_VL53L0X.h>
#include <Servo.h>
#include <Stepper.h>

Adafruit_VL53L0X lox;
VL53L0X_RangingMeasurementData_t measure;

Servo servo;
Stepper stepper(2048, 2, 4, 3, 5);
int stepDirection = 1;   // +1 or -1
float phi = 0;           // already exists, reused properly
bool isRunning = false;
int currentMode = 0; // 0 idle, 1=1D, 2=2D, 3=3D

float theta = 0;
float precisionDeg = 10;

const int moveDelay = 35;

void setup() {
  Serial.begin(9600);

  servo.attach(9);
  stepper.setSpeed(10);

  if (!lox.begin()) {
    Serial.println("ERROR");
  }

  Serial.println("READY");
}

float getDistance() {
  lox.rangingTest(&measure, false);
  if (measure.RangeStatus != 4) return measure.RangeMilliMeter;
  return -1;
}

void handleSerial() {
  if (!Serial.available()) return;

  String cmd = Serial.readStringUntil('\n');
  cmd.trim();
  cmd.toUpperCase();

  Serial.print("CMD:");
  Serial.println(cmd);

  if (cmd == "STOP") {
    isRunning = false;
    currentMode = 0;
    Serial.println("STOPPED");
    return;
  }

  if (isRunning) return;

  if (cmd.startsWith("MODE:")) {
    if (cmd.startsWith("MODE:3D:")) {
      precisionDeg = cmd.substring(8).toFloat();
      currentMode = 3;
    }
    else if (cmd == "MODE:2D") currentMode = 2;
    else if (cmd == "MODE:1D") currentMode = 1;

    Serial.print("MODE SET:");
    Serial.println(currentMode);
    return;
  }

  if (cmd == "START" && currentMode != 0) {
    isRunning = true;
    theta = 0;
    phi = 0;
    Serial.println("RUN");
  }
}

void loop() {

  handleSerial();

  if (!isRunning) return;

  if (currentMode == 1) {
    float d = getDistance();
    Serial.print("1D,");
    Serial.println(d);
    delay(50);
  }

  else if (currentMode == 2) {

  int stepSize = (2048 * precisionDeg) / 360.0;
  if (stepSize < 1) stepSize = 1;

  // Move stepper
  for (int i = 0; i < stepSize; i++) {
    stepper.step(stepDirection);
    handleSerial();
    if (!isRunning) return;
  }

  phi += stepDirection * precisionDeg;

  // Reverse direction at limits
  if (phi >= 360) {
    phi = 360;
    stepDirection = -1;
  }
  else if (phi <= 0) {
    phi = 0;
    stepDirection = 1;
  }

  float d = getDistance();

  Serial.print("2D,");
  Serial.print(phi);
  Serial.print(",");
  Serial.println(d);

  delay(moveDelay);
}

  else if (currentMode == 3) {

  int stepSize = (2048 * precisionDeg) / 360.0;
  if (stepSize < 1) stepSize = 1;

  for (int i = 0; i < stepSize; i++) {
    stepper.step(stepDirection);
    handleSerial();
    if (!isRunning) return;
  }

  phi += stepDirection * precisionDeg;

  // Reverse direction at limits
  if (phi >= 360) {
    phi = 360;
    stepDirection = -1;
  }
  else if (phi <= 0) {
    phi = 0;
    stepDirection = 1;
  }
  for (int angle = 0; angle <= 45; angle += precisionDeg) {

    servo.write(90-angle);

    unsigned long start = millis();
    while (millis() - start < moveDelay) {
      handleSerial();
      if (!isRunning) return;
    }

    float d = getDistance();
    float sensorTheta = angle * 2;

    Serial.print("3D,");
    Serial.print(90-sensorTheta);
    Serial.print(",");
    Serial.print(phi);
    Serial.print(",");
    Serial.println(d);
  }
  for (int angle = 45; angle >= 0; angle -= precisionDeg) {
    servo.write(90-angle);

    unsigned long start = millis();
    while (millis() - start < moveDelay) {
      handleSerial();
      if (!isRunning) return;
    }
  }
}
}
