#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <SoftwareSerial.h>

SoftwareSerial bt(2,3); // RX, TX
LiquidCrystal_I2C lcd(0x27, 16, 2);

// ===== IR Sensors =====
#define IR_LEFT 5
#define IR_RIGHT 4
#define IR_CENTER 12

// ===== Motor Driver =====
#define IN1 6
#define IN2 7
#define IN3 8
#define IN4 9

// ===== Others =====
#define BUTTON 10
#define BUZZER 11

// ===== Ultrasonic =====
#define TRIG A0
#define ECHO A1

long duration;
int distance;

int targetRoom = 0;
int junctionCount = 0;

bool missionActive = false;
bool returning = false;

// ===== MOTOR FUNCTIONS =====
void forward() {
  Serial.println("Moving Forward");
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
}

void leftTurn() {
  Serial.println("Turning Left");
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
}

void rightTurn() {
  Serial.println("Turning Right");
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
}

void stopMotor() {
  Serial.println("Motor Stopped");
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}

// ===== BUZZER =====
void beep(int times) {
  for (int i = 0; i < times; i++) {
    digitalWrite(BUZZER, HIGH);
    delay(200);
    digitalWrite(BUZZER, LOW);
    delay(200);
  }
}

// ===== ULTRASONIC FUNCTION =====
int getDistance() {

  digitalWrite(TRIG, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);

  digitalWrite(TRIG, LOW);

  duration = pulseIn(ECHO, HIGH);
  distance = duration * 0.034 / 2;

  return distance;
}

void setup() {

  Serial.begin(9600);
  bt.begin(9600);

  pinMode(IR_LEFT, INPUT);
  pinMode(IR_RIGHT, INPUT);
  pinMode(IR_CENTER, INPUT);

  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  pinMode(BUTTON, INPUT_PULLUP);
  pinMode(BUZZER, OUTPUT);

  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);

  lcd.init();
  lcd.backlight();

  lcd.setCursor(0, 0);
  lcd.print("Medicine Robot");
  lcd.setCursor(0, 1);
  lcd.print("Waiting BT...");

  Serial.println("System Ready - Waiting Bluetooth");
}

void loop() {

  // ===== BLUETOOTH INPUT =====
  if (bt.available()) {

    char data = bt.read();
    Serial.print("Received from BT: ");
    Serial.println(data);

    if (data >= '1' && data <= '4') {

      targetRoom = data - '0';
      junctionCount = 0;
      missionActive = true;
      returning = false;

      Serial.print("Target Room Set To: ");
      Serial.println(targetRoom);

      lcd.clear();
      lcd.print("Target Room:");
      lcd.setCursor(0, 1);
      lcd.print(targetRoom);
      delay(1500);
    }
  }

  // 🚫 If no mission, don't move
  if (!missionActive) {
    stopMotor();
    return;
  }

  // ===== OBSTACLE DETECTION =====
  int dist = getDistance();
  Serial.print("Distance: ");
  Serial.println(dist);

  if (dist > 0 && dist < 15) {

    Serial.println("Obstacle Detected!");

    stopMotor();
    lcd.clear();
    lcd.print("Obstacle!");
    lcd.setCursor(0,1);
    lcd.print("Waiting...");

    beep(1);

    while (getDistance() < 15) {
      delay(100);
    }

    lcd.clear();
  }

  int L = digitalRead(IR_LEFT);
  int R = digitalRead(IR_RIGHT);
  int C = digitalRead(IR_CENTER);

  Serial.print("IR Left: ");
  Serial.print(L);
  Serial.print(" IR Center: ");
  Serial.print(C);
  Serial.print(" IR Right: ");
  Serial.println(R);

  // ===== LINE FOLLOWING =====
  if (L == 0 && R == 0) {
    forward();
  }
  else if (L == 1 && R == 0) {
    leftTurn();
  }
  else if (L == 0 && R == 1) {
    rightTurn();
  }
  else if (L == 1 && C == 0 && R == 1) {

    junctionCount++;

    Serial.print("Junction Detected: ");
    Serial.println(junctionCount);

    beep(1);
    forward();

    // ===== ROOM DELIVERY =====
    if (junctionCount == targetRoom && !returning) {

      Serial.println("Reached Target Room");

      stopMotor();

      lcd.clear();
      lcd.print("Room ");
      lcd.print(targetRoom);
      lcd.setCursor(0,1);
      lcd.print("Take Medicine");

      beep(2);

      Serial.println("Waiting Button");

      while (digitalRead(BUTTON) == HIGH);

      Serial.println("Button Pressed");
      delay(500);

      lcd.clear();
      lcd.print("Returning...");
      delay(1000);

      returning = true;
    }

    // ===== END POINT =====
    if (junctionCount == 5) {

      Serial.println("Reached End Point");

      stopMotor();

      lcd.clear();
      lcd.print("End Point");
      lcd.setCursor(0,1);
      lcd.print("Task Complete");

      beep(3);

      missionActive = false;

      while (1);
    }
  }
}

