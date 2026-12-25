#include <LiquidCrystal.h>

const int trigPin = 13;
const int echoPin = 12;

const int motorPin = 0;

const int buzzerPin = 1;

const int callButton1Pin = 2;
const int callButton2Pin = 3;
const int levelButton0Pin = 4;
const int levelButton1Pin = 5;

const int doorSwitch0Pin = 6;
const int doorSwitch1Pin = 7;
const int emergencySwitchPin = 8;

const int ledCallButton1Pin = 9;
const int ledCallButton2Pin = 10;
const int ledLevelButtonPin = 11;

const int lcdRS = A0;
const int lcdEN = A1;
const int lcdD4 = A2;
const int lcdD5 = A3;
const int lcdD6 = A4;
const int lcdD7 = A5;

LiquidCrystal lcd(lcdRS, lcdEN, lcdD4, lcdD5, lcdD6, lcdD7);

bool door0Closed = true;
bool door1Closed = true;
bool emergencyStop = false;

void setup() {
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
  pinMode(motorPin, OUTPUT);
  pinMode(buzzerPin, OUTPUT);

  pinMode(callButton1Pin, INPUT_PULLUP);
  pinMode(callButton2Pin, INPUT_PULLUP);
  pinMode(levelButton0Pin, INPUT_PULLUP);
  pinMode(levelButton1Pin, INPUT_PULLUP);

  pinMode(doorSwitch0Pin, INPUT_PULLUP);
  pinMode(doorSwitch1Pin, INPUT_PULLUP);
  pinMode(emergencySwitchPin, INPUT_PULLUP);

  pinMode(ledCallButton1Pin, OUTPUT);
  pinMode(ledCallButton2Pin, OUTPUT);
  pinMode(ledLevelButtonPin, OUTPUT);

  lcd.begin(16, 2);
}

void loop() {
  if (!emergencyStop) {
    checkCallButtons();
    checkLevelButtons();
    checkEmergencySwitch();
  }
}

void checkCallButtons() {
  if (digitalRead(callButton1Pin) == LOW) {
    activateButton(ledCallButton1Pin, "Door ready to open", 3, 2, 0);
  } else if (digitalRead(callButton2Pin) == LOW) {
    if (door0Closed && door1Closed) {
      moveLift(1);
    }
  }
}

void checkLevelButtons() {
  if (digitalRead(levelButton0Pin) == LOW) {
    activateButton(ledLevelButtonPin, "Door ready to open", 3, 2, 0);
  } else if (digitalRead(levelButton1Pin) == LOW) {
    if (door0Closed && door1Closed) {
      moveLift(0);
    }
  }
}

void checkEmergencySwitch() {
  if (digitalRead(emergencySwitchPin) == LOW) {
    emergencyStop = true;
    lcd.clear();
    lcd.print("Emergency");
    for (int i = 0; i < 3; i++) {
      flashLEDandBuzzer(3);
    }
  } else {
    emergencyStop = false;
  }
}

void moveLift(int targetLevel) {
  lcd.clear();
  lcd.print("Lift moving");
  
  // Acceleration phase
  delay(7000);

  // Deceleration based on ultrasonic sensor
  int distance = measureDistance();
  if (distance <= 10) {
    delay(3000);  // Simulate 3 seconds of deceleration
  }

  // Stop the lift
  stopLift();

  lcd.setCursor(0, 1);
  lcd.print("Door ready to open");
  flashLEDandBuzzer(3);
  delay(3000);  // Short time delay before door opening
}

void stopLift() {
  digitalWrite(motorPin, LOW);
}

int measureDistance() {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  return pulseIn(echoPin, HIGH) * 0.034 / 2;
}

void activateButton(int ledPin, const char* lcdMessage, int lcdDelay, int buzzerDuration, int buzzerDelay) {
  digitalWrite(ledPin, HIGH);
  lcd.clear();
  lcd.print(lcdMessage);
  flashLEDandBuzzer(buzzerDuration);
  delay(lcdDelay * 1000);
  digitalWrite(ledPin, LOW);
}

void flashLEDandBuzzer(int flashes) {
  for (int i = 0; i < flashes; i++) {
    digitalWrite(buzzerPin, HIGH);
    delay(200);
    digitalWrite(buzzerPin, LOW);
    delay(200);
  }
}
