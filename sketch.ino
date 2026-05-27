#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <ESP32Servo.h>

const int ledPin = 16;
const int buttonPin = 15;
const int buzzerPin = 17;
const int pirPin = 18;
const int trigPin = 19;
const int echoPin = 23;
const int servoPin = 25;

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
Servo scannerServo;

bool systemState = false;
bool lastButtonState = HIGH;
bool lastMotionState = LOW;

unsigned long lastDistanceUpdate = 0;
const unsigned long distanceUpdateInterval = 300;

unsigned long lastServoMove = 0;
const unsigned long servoMoveInterval = 35;

int servoAngle = 0;
int servoDirection = 1;

String lastThreatLevel = "NONE";
String currentMode = "OFF";

void showMessage(String line1, String line2) {
  display.clearDisplay();
  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 10);
  display.println(line1);
  display.println(line2);
  display.display();
}

void showDashboard(String mode, float distance, String threatLevel) {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print("MODE: ");
  display.println(mode);

  display.setCursor(0, 14);
  display.print("DIST: ");

  if (distance < 0) {
    display.println("NO READ");
  } else {
    display.print(distance);
    display.println(" cm");
  }

  display.setCursor(0, 28);
  display.print("THREAT: ");
  display.println(threatLevel);

  display.setCursor(0, 42);
  display.print("ANGLE: ");
  display.println(servoAngle);

  display.setCursor(0, 56);

  if (threatLevel == "HIGH") {
    display.print("STATUS: DANGER");
  } else if (threatLevel == "MEDIUM") {
    display.print("STATUS: WARNING");
  } else if (threatLevel == "LOW") {
    display.print("STATUS: WATCH");
  } else {
    display.print("STATUS: CLEAR");
  }

  display.display();
}

void beep(int frequency, int duration) {
  tone(buzzerPin, frequency);
  delay(duration);
  noTone(buzzerPin);
}

void bootSequence() {
  showMessage("BOOTING", "...");
  digitalWrite(ledPin, HIGH);
  scannerServo.write(0);
  beep(800, 100);
  delay(500);

  showMessage("LOADING", "AI CORE");
  digitalWrite(ledPin, LOW);
  scannerServo.write(45);
  beep(1200, 100);
  delay(700);

  showMessage("SYSTEM", "READY");
  digitalWrite(ledPin, HIGH);
  scannerServo.write(90);
  beep(1500, 150);
  delay(800);

  scannerServo.write(0);
  digitalWrite(ledPin, LOW);
  showMessage("GOOD BYE", "OFF");
}

float getDistanceCm() {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);

  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  long duration = pulseIn(echoPin, HIGH, 30000);

  if (duration == 0) {
    return -1;
  }

  float distance = duration * 0.034 / 2;
  return distance;
}

void moveScanner() {
  if (millis() - lastServoMove >= servoMoveInterval) {
    lastServoMove = millis();

    servoAngle += servoDirection;

    if (servoAngle >= 180) {
      servoAngle = 180;
      servoDirection = -1;
    }

    if (servoAngle <= 0) {
      servoAngle = 0;
      servoDirection = 1;
    }

    scannerServo.write(servoAngle);
  }
}

String getThreatLevel(float distance) {
  if (distance <= 0) {
    return "NONE";
  }

  if (distance < 10) {
    return "HIGH";
  }

  if (distance < 25) {
    return "MEDIUM";
  }

  if (distance < 50) {
    return "LOW";
  }

  return "NONE";
}

void playThreatSound(String level) {
  if (level == "LOW") {
    beep(1000, 100);
  }

  if (level == "MEDIUM") {
    beep(1500, 100);
    delay(80);
    beep(1700, 100);
  }

  if (level == "HIGH") {
    for (int i = 0; i < 3; i++) {
      digitalWrite(ledPin, HIGH);
      beep(2300, 80);
      digitalWrite(ledPin, LOW);
      delay(80);
    }

    digitalWrite(ledPin, HIGH);
  }
}

void analyzeThreat(String level, float distance) {
  showMessage("TARGET", "FOUND");
  digitalWrite(ledPin, HIGH);
  beep(2000, 80);
  delay(300);

  showMessage("ANALYZING", "...");
  beep(1500, 80);
  delay(250);
  beep(1800, 80);
  delay(250);
  beep(2100, 80);
  delay(400);

  playThreatSound(level);
}

void setup() {
  pinMode(ledPin, OUTPUT);
  pinMode(buttonPin, INPUT_PULLUP);
  pinMode(buzzerPin, OUTPUT);
  pinMode(pirPin, INPUT);
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);

  scannerServo.attach(servoPin);
  scannerServo.write(0);

  Wire.begin(21, 22);

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    while (true);
  }

  bootSequence();
}

void loop() {
  bool currentButtonState = digitalRead(buttonPin);

  // ON/OFF button
  if (lastButtonState == HIGH && currentButtonState == LOW) {
    systemState = !systemState;

    if (systemState) {
      digitalWrite(ledPin, LOW);
      servoAngle = 0;
      servoDirection = 1;
      lastThreatLevel = "NONE";
      currentMode = "SCAN";
      scannerServo.write(0);
      showMessage("SCANNER", "ON");
      beep(1200, 100);
      delay(500);
    } else {
      digitalWrite(ledPin, LOW);
      scannerServo.write(0);
      lastThreatLevel = "NONE";
      currentMode = "OFF";
      showMessage("GOOD BYE", "OFF");
      beep(600, 150);
    }

    delay(200);
  }

  lastButtonState = currentButtonState;

  if (systemState) {
    bool motionState = digitalRead(pirPin);

    if (motionState == HIGH && lastMotionState == LOW) {
      showMessage("MOTION", "DETECTED");
      beep(1500, 80);
      delay(80);
      beep(1800, 80);
    }

    lastMotionState = motionState;

    if (millis() - lastDistanceUpdate >= distanceUpdateInterval) {
      lastDistanceUpdate = millis();

      float distance = getDistanceCm();
      String threatLevel = getThreatLevel(distance);

      if (threatLevel != "NONE") {
        currentMode = "LOCK";
        digitalWrite(ledPin, HIGH);

        if (threatLevel != lastThreatLevel) {
          analyzeThreat(threatLevel, distance);
          lastThreatLevel = threatLevel;
        }

        showDashboard(currentMode, distance, threatLevel);

        if (threatLevel == "HIGH") {
          digitalWrite(ledPin, !digitalRead(ledPin));
          beep(2300, 50);
        }

      } else {
        currentMode = "SCAN";
        lastThreatLevel = "NONE";
        digitalWrite(ledPin, LOW);
        showDashboard(currentMode, distance, threatLevel);
      }
    }

    if (lastThreatLevel == "NONE") {
      moveScanner();
    }
  }
}