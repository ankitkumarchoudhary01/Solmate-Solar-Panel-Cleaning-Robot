/*
 * SolMate - Solar Panel Cleaning Robot
 * RECEIVER CODE (Robot Side)
 * ESP32 + nRF24L01+ Module
 */

#include <SPI.h>
#include <RF24.h>

// ===== nRF24L01 PIN DEFINITIONS =====
#define CE_PIN    22
#define CSN_PIN   21
// SPI Pins (ESP32 default): MOSI=23, MISO=19, SCK=18

// ===== MOTOR PIN DEFINITIONS =====
#define MOTOR_LEFT_FWD    26
#define MOTOR_LEFT_BWD    27
#define MOTOR_RIGHT_FWD   32
#define MOTOR_RIGHT_BWD   33
#define MOTOR_LEFT_EN     25
#define MOTOR_RIGHT_EN    14

// ===== CLEANING SYSTEM PINS =====
#define BRUSH_MOTOR       13
#define WATER_PUMP        12

// ===== LED STATUS INDICATORS =====
#define LED_RED           2   // Error/Low Battery
#define LED_GREEN         4   // Ready/Operational
#define LED_BLUE          5   // Cleaning Active

// ===== BATTERY MONITORING =====
#define BATTERY_PIN       34  // ADC pin

// ===== RF24 SETUP =====
RF24 radio(CE_PIN, CSN_PIN);
const byte address[6] = "SOLMT";  // Communication address

// ===== DATA STRUCTURE =====
struct ControlData {
  int8_t joyX;          // Joystick X:  -100 to 100
  int8_t joyY;          // Joystick Y: -100 to 100
  bool cleanBtn;        // Cleaning button state
  bool emergencyStop;   // Emergency stop button
  uint8_t checksum;     // Data integrity check
};

struct TelemetryData {
  float batteryVoltage;
  uint8_t batteryPercent;
  bool cleaningActive;
  bool motorActive;
  uint8_t errorCode;
};

ControlData receivedData;
TelemetryData telemetry;

// ===== PWM CONFIGURATION =====
const int pwmFreq = 5000;
const int pwmResolution = 8;
const int pwmChannelLeft = 0;
const int pwmChannelRight = 1;
const int pwmChannelBrush = 2;

// ===== BATTERY CONFIGURATION =====
const float BATTERY_MIN = 10.5;
const float BATTERY_MAX = 12.6;
const float BATTERY_LOW = 11.1;

// ===== GLOBAL VARIABLES =====
bool cleaningActive = false;
bool motorActive = false;
unsigned long lastReceivedTime = 0;
const unsigned long RF_TIMEOUT = 1000;  // 1 second timeout

// ===== SETUP =====
void setup() {
  Serial.begin(115200);
  Serial.println("\n=== SolMate Robot - RF Receiver ===");
  
  // Initialize pins
  setupPins();
  
  // Initialize PWM
  setupPWM();
  
  // Initialize RF24
  setupRF24();
  
  // Initialize telemetry
  telemetry.errorCode = 0;
  telemetry.cleaningActive = false;
  telemetry.motorActive = false;
  
  Serial.println("=== Robot Ready - Waiting for Controller ===");
  blinkLED(LED_GREEN, 3);
}

// ===== MAIN LOOP =====
void loop() {
  // Check for incoming RF data
  if (radio.available()) {
    radio.read(&receivedData, sizeof(receivedData));
    lastReceivedTime = millis();
    
    // Verify checksum
    uint8_t calculatedChecksum = (receivedData.joyX + receivedData.joyY + 
                                   receivedData.cleanBtn + receivedData.emergencyStop) & 0xFF;
    
    if (calculatedChecksum == receivedData.checksum) {
      processControlData();
      Serial.printf("RX: X=%d Y=%d Clean=%d Stop=%d\n", 
                    receivedData.joyX, receivedData.joyY, 
                    receivedData.cleanBtn, receivedData. emergencyStop);
    } else {
      Serial.println("Checksum error!");
    }
  }
  
  // Check for connection timeout
  if (millis() - lastReceivedTime > RF_TIMEOUT) {
    if (motorActive || cleaningActive) {
      emergencyStop();
      Serial.println("RF TIMEOUT - Emergency Stop");
    }
  }
  
  // Monitor battery
  static unsigned long lastBatteryCheck = 0;
  if (millis() - lastBatteryCheck > 2000) {
    checkBattery();
    lastBatteryCheck = millis();
  }
  
  // Update LED status
  updateLEDStatus();
  
  delay(10);
}

// ===== PIN SETUP =====
void setupPins() {
  // Motor pins
  pinMode(MOTOR_LEFT_FWD, OUTPUT);
  pinMode(MOTOR_LEFT_BWD, OUTPUT);
  pinMode(MOTOR_RIGHT_FWD, OUTPUT);
  pinMode(MOTOR_RIGHT_BWD, OUTPUT);
  pinMode(MOTOR_LEFT_EN, OUTPUT);
  pinMode(MOTOR_RIGHT_EN, OUTPUT);
  
  // Cleaning system
  pinMode(BRUSH_MOTOR, OUTPUT);
  pinMode(WATER_PUMP, OUTPUT);
  
  // LEDs
  pinMode(LED_RED, OUTPUT);
  pinMode(LED_GREEN, OUTPUT);
  pinMode(LED_BLUE, OUTPUT);
  
  // Battery monitoring
  pinMode(BATTERY_PIN, INPUT);
  
  // Initialize outputs
  digitalWrite(BRUSH_MOTOR, LOW);
  digitalWrite(WATER_PUMP, LOW);
}

// ===== PWM SETUP =====
void setupPWM() {
  ledcSetup(pwmChannelLeft, pwmFreq, pwmResolution);
  ledcSetup(pwmChannelRight, pwmFreq, pwmResolution);
  ledcSetup(pwmChannelBrush, pwmFreq, pwmResolution);
  
  ledcAttachPin(MOTOR_LEFT_EN, pwmChannelLeft);
  ledcAttachPin(MOTOR_RIGHT_EN, pwmChannelRight);
  ledcAttachPin(BRUSH_MOTOR, pwmChannelBrush);
}

// ===== RF24 SETUP =====
void setupRF24() {
  if (!radio.begin()) {
    Serial.println("nRF24L01 initialization FAILED!");
    telemetry.errorCode = 1;
    digitalWrite(LED_RED, HIGH);
    while (1); // Halt
  }
  
  radio. openReadingPipe(1, address);
  radio.setPALevel(RF24_PA_HIGH);  // Max power
  radio.setDataRate(RF24_250KBPS); // Longer range
  radio.setChannel(108);           // 2.508 GHz
  radio.startListening();
  
  Serial.println("nRF24L01 initialized successfully");
}

// ===== PROCESS CONTROL DATA =====
void processControlData() {
  // Emergency stop has highest priority
  if (receivedData.emergencyStop) {
    emergencyStop();
    return;
  }
  
  // Check battery before any action
  if (telemetry.batteryVoltage < BATTERY_LOW) {
    emergencyStop();
    telemetry.errorCode = 2; // Low battery error
    return;
  }
  
  // Process cleaning button
  if (receivedData.cleanBtn && !cleaningActive) {
    startCleaning();
  } else if (!receivedData.cleanBtn && cleaningActive) {
    stopCleaning();
  }
  
  // Process joystick for movement
  processJoystick(receivedData.joyX, receivedData.joyY);
}

// ===== JOYSTICK PROCESSING =====
void processJoystick(int8_t x, int8_t y) {
  // Dead zone
  const int8_t deadZone = 10;
  if (abs(x) < deadZone) x = 0;
  if (abs(y) < deadZone) y = 0;
  
  // If joystick is centered, stop motors
  if (x == 0 && y == 0) {
    stopMotors();
    return;
  }
  
  // Calculate motor speeds using tank drive
  // Y = forward/backward, X = left/right
  int leftSpeed = y + x;
  int rightSpeed = y - x;
  
  // Constrain to -100 to 100
  leftSpeed = constrain(leftSpeed, -100, 100);
  rightSpeed = constrain(rightSpeed, -100, 100);
  
  // Map to PWM range (0-255)
  int leftPWM = map(abs(leftSpeed), 0, 100, 0, 255);
  int rightPWM = map(abs(rightSpeed), 0, 100, 0, 255);
  
  // Set motor directions and speeds
  setMotor(true, leftSpeed > 0, leftPWM);   // Left motor
  setMotor(false, rightSpeed > 0, rightPWM); // Right motor
  
  motorActive = (leftPWM > 0 || rightPWM > 0);
}

// ===== SET MOTOR =====
void setMotor(bool isLeft, bool forward, int speed) {
  if (isLeft) {
    digitalWrite(MOTOR_LEFT_FWD, forward ?  HIGH : LOW);
    digitalWrite(MOTOR_LEFT_BWD, forward ? LOW : HIGH);
    ledcWrite(pwmChannelLeft, speed);
  } else {
    digitalWrite(MOTOR_RIGHT_FWD, forward ? HIGH : LOW);
    digitalWrite(MOTOR_RIGHT_BWD, forward ? LOW : HIGH);
    ledcWrite(pwmChannelRight, speed);
  }
}

// ===== STOP MOTORS =====
void stopMotors() {
  digitalWrite(MOTOR_LEFT_FWD, LOW);
  digitalWrite(MOTOR_LEFT_BWD, LOW);
  digitalWrite(MOTOR_RIGHT_FWD, LOW);
  digitalWrite(MOTOR_RIGHT_BWD, LOW);
  ledcWrite(pwmChannelLeft, 0);
  ledcWrite(pwmChannelRight, 0);
  motorActive = false;
}

// ===== START CLEANING =====
void startCleaning() {
  if (telemetry.batteryVoltage < BATTERY_LOW) return;
  
  ledcWrite(pwmChannelBrush, 255);  // Full speed
  delay(500);
  digitalWrite(WATER_PUMP, HIGH);
  
  cleaningActive = true;
  telemetry.cleaningActive = true;
  Serial.println("Cleaning Started");
}

// ===== STOP CLEANING =====
void stopCleaning() {
  digitalWrite(WATER_PUMP, LOW);
  delay(1000);
  ledcWrite(pwmChannelBrush, 0);
  
  cleaningActive = false;
  telemetry.cleaningActive = false;
  Serial.println("Cleaning Stopped");
}

// ===== EMERGENCY STOP =====
void emergencyStop() {
  stopMotors();
  stopCleaning();
  Serial.println("EMERGENCY STOP");
}

// ===== CHECK BATTERY =====
void checkBattery() {
  int adcValue = analogRead(BATTERY_PIN);
  telemetry.batteryVoltage = (adcValue / 4095.0) * 3.3 * 2.0; // Voltage divider
  
  telemetry.batteryPercent = map(telemetry.batteryVoltage * 10, 
                                  BATTERY_MIN * 10, BATTERY_MAX * 10, 0, 100);
  telemetry.batteryPercent = constrain(telemetry.batteryPercent, 0, 100);
  
  static int counter = 0;
  if (counter++ % 15 == 0) {
    Serial.printf("Battery: %.2fV (%d%%)\n", 
                  telemetry.batteryVoltage, telemetry.batteryPercent);
  }
}

// ===== UPDATE LED STATUS =====
void updateLEDStatus() {
  digitalWrite(LED_RED, LOW);
  digitalWrite(LED_GREEN, LOW);
  digitalWrite(LED_BLUE, LOW);
  
  // Low battery - red blinking
  if (telemetry.batteryVoltage < BATTERY_LOW) {
    digitalWrite(LED_RED, (millis() / 500) % 2);
  }
  // Cleaning active - blue solid
  else if (cleaningActive) {
    digitalWrite(LED_BLUE, HIGH);
  }
  // Moving - green blinking
  else if (motorActive) {
    digitalWrite(LED_GREEN, (millis() / 300) % 2);
  }
  // Idle - green solid
  else {
    digitalWrite(LED_GREEN, HIGH);
  }
}

// ===== BLINK LED =====
void blinkLED(int pin, int times) {
  for (int i = 0; i < times; i++) {
    digitalWrite(pin, HIGH);
    delay(200);
    digitalWrite(pin, LOW);
    delay(200);
  }
}