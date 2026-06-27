#include <Servo.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// --- MOTOR PINS ---
int enA = 11; int in1 = 9; int in2 = 8;
int enB = 5;  int in3 = 7; int in4 = 6;

// --- SENSOR PINS ---
int trigPin = A0; int echoPin = A1;
int leftIR_Front = 2; int rightIR_Front = 3;
int leftIR_Back = 4;  int rightIR_Back = 10;

// --- EXTRAS ---
int servoPin = 12;
int buzzer = A2;
int lights = A3;
Servo scanServo;

// --- SYSTEM VARIABLES ---
char currentCommand = 'S'; 
char carMode = 'M'; 

// NEW: Independent Sensor Toggles
bool usEnabled = true; // Ultrasonic Toggle (Button X)
bool irEnabled = true; // IR Toggle (Button Y)

// NEW: Bluetooth Connection Tracker
bool btConnected = false; 

// --- DISPLAY & TIMER VARIABLES ---
String displayMode = "MANUAL";
String displayAction = "STOP";
String lastMode = "";
String lastAction = "";

unsigned long rotateStartTime = 0;
bool isRotating = false;

void setup() {
  Serial.begin(9600); 
  
  pinMode(buzzer, OUTPUT);
  // 1. STARTUP BEEP
  beepBuzzer(); 
  
  // Initialize OLED
  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) { 
    Serial.println(F("SSD1306 allocation failed"));
  }
  
  // 2. I2C NOISE TIMEOUT FIX (Added right after display starts)
  Wire.setWireTimeout(3000 /* microseconds */, true /* reset_on_timeout */);

  showHappyFace(); // Show the welcome screen!
  delay(2000);
  
  pinMode(enA, OUTPUT); pinMode(enB, OUTPUT);
  pinMode(in1, OUTPUT); pinMode(in2, OUTPUT);
  pinMode(in3, OUTPUT); pinMode(in4, OUTPUT);

  pinMode(trigPin, OUTPUT); pinMode(echoPin, INPUT);
  
  pinMode(leftIR_Front, INPUT); pinMode(rightIR_Front, INPUT);
  pinMode(leftIR_Back, INPUT);  pinMode(rightIR_Back, INPUT);

  pinMode(lights, OUTPUT);

  scanServo.attach(servoPin);
  scanServo.write(90); 
}

void loop() {
  // 3. READ BLUETOOTH APP
  if (Serial.available() > 0) {
    
    // Check for First Connection
    if (!btConnected) {
      btConnected = true;
      beepBuzzer();
      display.clearDisplay();
      display.setTextSize(2);
      display.setTextColor(WHITE);
      display.setCursor(10, 25);
      display.print("CONNECTED!");
      display.display();
      delay(1000); // Show connection message for 1 second
      updateScreenForce(); // Return to normal screen
    }

    char incoming = Serial.read();
    
    if (incoming == 'A') { carMode = 'A'; displayMode = "AUTO"; stopCar(); beepBuzzer(); }
    else if (incoming == 'I') { carMode = 'I'; displayMode = "LINE"; stopCar(); beepBuzzer(); }
    else if (incoming == 'M') { carMode = 'M'; displayMode = "MANUAL"; stopCar(); beepBuzzer(); } 
    
    // 4. TOGGLE ULTRASONIC SENSOR (Button X)
    else if (incoming == 'X') { 
      usEnabled = !usEnabled; 
      if(usEnabled) { beepBuzzer(); } // 1 Beep = ON
      else { beepBuzzer(); delay(100); beepBuzzer(); } // 2 Beeps = OFF
    }
    
    // 5. TOGGLE IR SENSORS (Button Y)
    else if (incoming == 'Y') { 
      irEnabled = !irEnabled; 
      if(irEnabled) { beepBuzzer(); } // 1 Beep = ON
      else { beepBuzzer(); delay(100); beepBuzzer(); } // 2 Beeps = OFF
    }
    
    if (carMode == 'M' && (incoming == 'F' || incoming == 'B' || incoming == 'L' || incoming == 'R' || incoming == 'S')) {
      currentCommand = incoming;
    }
  }

  // ==========================================
  // MODE 'M': MANUAL DRIVING
  // ==========================================
  if (carMode == 'M') {
    bool canMoveForward = true;
    bool canMoveBackward = true;

    // --- 10 SECOND DIZZY CHECK ---
    if (currentCommand == 'L' || currentCommand == 'R') {
      if (!isRotating) {
        isRotating = true;
        rotateStartTime = millis();
      } else if (millis() - rotateStartTime >= 6000) {
        stopCar(); currentCommand = 'S'; displayAction = "STOP";
        showAngryFace(); delay(4000); isRotating = false; lastAction = ""; 
      }
    } else { isRotating = false; }

    // --- SENSOR CHECKS ---
    int distance = 999;
    int fLeft = LOW, fRight = LOW, bLeft = LOW, bRight = LOW;

    if (usEnabled) { distance = getDistance(); }
    if (irEnabled) {
      fLeft = digitalRead(leftIR_Front); fRight = digitalRead(rightIR_Front);
      bLeft = digitalRead(leftIR_Back);  bRight = digitalRead(rightIR_Back);
    }

    // FRONT CLIFF / OBSTACLE CHECK
    if ((irEnabled && (fLeft == HIGH || fRight == HIGH)) || (usEnabled && distance > 0 && distance <= 15)) {
      if (currentCommand == 'F') {
        stopCar(); beepBuzzer();
        displayAction = "CLIFF/OBS!"; updateScreenForce();
        driveBackward(255); delay(350);
        stopCar(); currentCommand = 'S'; 
      }
      canMoveForward = false;
    }

    // BACK CLIFF CHECK
    if (irEnabled && (bLeft == HIGH || bRight == HIGH)) {
      if (currentCommand == 'B') {
        stopCar(); beepBuzzer();
        displayAction = "CLIFF!"; updateScreenForce();
        driveForward(255); delay(350);
        stopCar(); currentCommand = 'S'; 
      }
      canMoveBackward = false;
    }

    // EXECUTE COMMANDS
    if (currentCommand == 'F' && canMoveForward) { driveForward(240); displayAction = "FORWARD"; }
    else if (currentCommand == 'B' && canMoveBackward) { driveBackward(230); displayAction = "REVERSE"; }
    else if (currentCommand == 'L') { driveLeft(200); displayAction = "LEFT"; }
    else if (currentCommand == 'R') { driveRight(200); displayAction = "RIGHT"; }
    else if (currentCommand == 'S' || (!canMoveForward && currentCommand == 'F') || (!canMoveBackward && currentCommand == 'B')) { 
      stopCar(); displayAction = "STOP"; 
    }
  }

  // ==========================================
  // MODE 'A': AUTONOMOUS OBSTACLE & CLIFF AVOIDANCE
  // ==========================================
  else if (carMode == 'A') {
    int fLeft = LOW, fRight = LOW, distance = 999;
    
    if (irEnabled) {
      fLeft = digitalRead(leftIR_Front);
      fRight = digitalRead(rightIR_Front);
    }

    // 1st Priority: Cliff Detection (Only if IR is ON)
    if (irEnabled && (fLeft == HIGH || fRight == HIGH)) {
        stopCar();
        displayAction = "CLIFF!"; updateScreenForce();
        driveBackward(255); delay(400); // Back up from edge
        driveRight(200); delay(600);    // Turn around
        stopCar();
    }
    // 2nd Priority: Obstacle Detection (Only if US is ON)
    else {
      if (usEnabled) { distance = getDistance(); }
      
      if (usEnabled && distance > 0 && distance <= 25) { 
        stopCar();
        displayAction = "SCANNING"; updateScreenForce();
        delay(200);
        scanServo.write(180); delay(400);
        int leftDist = getDistance();
        scanServo.write(0); delay(600);
        int rightDist = getDistance();
        scanServo.write(90); delay(400);

        if (leftDist > rightDist && leftDist > 25) {
          displayAction = "TURN L"; updateScreenForce();
          driveLeft(200); delay(400); 
        } else if (rightDist > leftDist && rightDist > 25) {
          displayAction = "TURN R"; updateScreenForce();
          driveRight(200); delay(400); 
        } else {
          displayAction = "TURN AROUND"; updateScreenForce();
          driveBackward(200); delay(500);
          driveRight(200); delay(800); 
        }
        stopCar();
      } else {
        driveForward(150); 
        displayAction = "FORWARD";
      }
    }
  }

  // ==========================================
  // MODE 'I': LINE FOLLOWER
  // ==========================================
  else if (carMode == 'I') {
    if (irEnabled) {
      int leftVal = digitalRead(leftIR_Front);
      int rightVal = digitalRead(rightIR_Front);
      int lineSpeed = 160; 

      if (leftVal == LOW && rightVal == LOW) { driveForward(lineSpeed); displayAction = "FORWARD"; }
      else if (leftVal == HIGH && rightVal == LOW) { driveLeft(lineSpeed + 60); displayAction = "LEFT"; }
      else if (leftVal == LOW && rightVal == HIGH) { driveRight(lineSpeed + 60); displayAction = "RIGHT"; }
      else { stopCar(); displayAction = "STOP"; }
    } else {
      stopCar();
      displayAction = "IR IS OFF!"; // Warn user that line following requires IR
    }
  }

  // ONLY UPDATE SCREEN IF SOMETHING CHANGED
  if (displayMode != lastMode || displayAction != lastAction) {
    updateScreenForce();
  }
}

// --- DISPLAY FUNCTIONS ---
void updateScreenForce() {
  display.clearDisplay();
  display.setTextSize(2);
  display.setTextColor(WHITE);
  
  display.setCursor(0, 0);
  display.print(displayMode);
  
  display.setCursor(0, 35);
  display.print(displayAction);
  
  display.display();
  lastMode = displayMode;
  lastAction = displayAction;
}

void showHappyFace() {
  display.clearDisplay();
  display.fillCircle(40, 25, 10, WHITE);
  display.fillCircle(88, 25, 10, WHITE);
  
  display.drawFastHLine(44, 50, 40, WHITE);
  display.drawPixel(43, 49, WHITE); display.drawPixel(84, 49, WHITE);
  display.drawPixel(42, 48, WHITE); display.drawPixel(85, 48, WHITE);
  
  display.setTextSize(1);
  display.setCursor(30, 2);
  display.print("WELCOME DEV!");
  display.display();
}

void showAngryFace() {
  display.clearDisplay();
  display.fillTriangle(30, 15, 50, 25, 30, 25, WHITE); 
  display.fillTriangle(98, 15, 78, 25, 98, 25, WHITE); 
  display.fillRect(35, 26, 15, 8, WHITE);
  display.fillRect(78, 26, 15, 8, WHITE);
  display.fillRect(44, 50, 40, 3, WHITE);
  
  display.setTextSize(2);
  display.setCursor(5, 0);
  display.print("TOO DIZZY!");
  display.display();
}

// --- SENSOR FUNCTIONS ---
int getDistance() {
  digitalWrite(trigPin, LOW); delayMicroseconds(2);
  digitalWrite(trigPin, HIGH); delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  long duration = pulseIn(echoPin, HIGH, 25000); 
  int cm = duration * 0.034 / 2;
  return (cm == 0) ? 999 : cm;
}

void beepBuzzer() {
  digitalWrite(buzzer, HIGH); delay(150); digitalWrite(buzzer, LOW);
}

// --- MOTOR FUNCTIONS ---
void driveForward(int speed) {
  digitalWrite(in1, HIGH); digitalWrite(in2, LOW);
  digitalWrite(in3, HIGH); digitalWrite(in4, LOW);
  analogWrite(enA, speed); analogWrite(enB, speed); 
}
void driveBackward(int speed) {
  digitalWrite(in1, LOW);  digitalWrite(in2, HIGH);
  digitalWrite(in3, LOW);  digitalWrite(in4, HIGH);
  analogWrite(enA, speed); analogWrite(enB, speed);
}
void driveLeft(int speed) {
  digitalWrite(in1, LOW);  digitalWrite(in2, HIGH);
  digitalWrite(in3, HIGH); digitalWrite(in4, LOW);
  analogWrite(enA, speed); analogWrite(enB, speed);
}
void driveRight(int speed) {
  digitalWrite(in1, HIGH); digitalWrite(in2, LOW);
  digitalWrite(in3, LOW);  digitalWrite(in4, HIGH);
  analogWrite(enA, speed); analogWrite(enB, speed);
}
void stopCar() {
  analogWrite(enA, 0);   analogWrite(enB, 0);
  digitalWrite(in1, LOW); digitalWrite(in2, LOW);
  digitalWrite(in3, LOW); digitalWrite(in4, LOW);
}