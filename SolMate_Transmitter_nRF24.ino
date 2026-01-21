/*
 * SolMate - Remote Controller
 * TRANSMITTER CODE (Remote Side)
 * Arduino Nano/Uno + nRF24L01+ Module + Joystick + Buttons
 */

#include <SPI.h>
#include <RF24.h>

// ===== nRF24L01 PIN DEFINITIONS =====
#define CE_PIN    9
#define CSN_PIN   10
// SPI Pins (Arduino): MOSI=11, MISO=12, SCK=13

// ===== JOYSTICK PINS =====
#define JOY_X_PIN     A0  // Joystick X-axis
#define JOY_Y_PIN     A1  // Joystick Y-axis
#define JOY_BTN_PIN   2   // Joystick button (not used)

// ===== CONTROL BUTTONS =====
#define CLEAN_BTN     3   // Cleaning toggle button
#define ESTOP_BTN     4   // Emergency stop button

// ===== STATUS LEDS =====
#define LED_POWER     5   // Power indicator
#define LED_TX        6   // Transmission indicator
#define LED_ERROR     7   // Error indicator

// ===== RF24 SETUP =====
RF24 radio(CE_PIN, CSN_PIN);
const byte address[6] = "SOLMT";

// ===== DATA STRUCTURE =====
struct ControlData {
  int8_t joyX;
  int8_t joyY;
  bool cleanBtn;
  bool emergencyStop;
  uint8_t checksum;
};

ControlData controlData;

// ===== JOYSTICK CALIBRATION =====
int joyXCenter = 512;
int joyYCenter = 512;
const int joyDeadZone = 50;

// ===== BUTTON STATES =====
bool cleanBtnState = false;
bool cleanBtnLastState = false;
bool cleanToggle = false;

unsigned long lastTransmitTime = 0;
const unsigned long transmitInterval = 50; // 20Hz transmission rate

// ===== SETUP =====
void setup() {
  Serial.begin(115200);
  Serial.println("\n=== SolMate Remote Controller ===");
  
  // Initialize pins
  setupPins();
  
  // Initialize RF24
  setupRF24();
  
  // Calibrate joystick (read center position)
  calibrateJoystick();
  
  Serial.println("=== Remote Ready ===");
  digitalWrite(LED_POWER, HIGH);
}

// ===== MAIN LOOP =====
void loop() {
  // Read joystick
  readJoystick();
  
  // Read buttons
  readButtons();
  
  // Transmit data at regular intervals
  if (millis() - lastTransmitTime >= transmitInterval) {
    transmitData();
    lastTransmitTime = millis();
  }
  
  delay(10);
}

// ===== PIN SETUP =====
void setupPins() {
  // Buttons with pull-up resistors
  pinMode(JOY_BTN_PIN, INPUT_PULLUP);
  pinMode(CLEAN_BTN, INPUT_PULLUP);
  pinMode(ESTOP_BTN, INPUT_PULLUP);
  
  // LEDs
  pinMode(LED_POWER, OUTPUT);
  pinMode(LED_TX, OUTPUT);
  pinMode(LED_ERROR, OUTPUT);
  
  // Joystick analog pins (INPUT by default)
}

// ===== RF24 SETUP =====
void setupRF24() {
  if (!radio.begin()) {
    Serial.println("nRF24L01 initialization FAILED!");
    digitalWrite(LED_ERROR, HIGH);
    while (1); // Halt
  }
  
  radio.openWritingPipe(address);
  radio.setPALevel(RF24_PA_HIGH);
  radio.setDataRate(RF24_250KBPS);
  radio.setChannel(108);
  radio.stopListening();
  
  Serial.println("nRF24L01 initialized successfully");
}

// ===== CALIBRATE JOYSTICK =====
void calibrateJoystick() {
  Serial.println("Calibrating joystick...  (center position)");
  delay(500);
  
  long xSum = 0, ySum = 0;
  for (int i = 0; i < 10; i++) {
    xSum += analogRead(JOY_X_PIN);
    ySum += analogRead(JOY_Y_PIN);
    delay(50);
  }
  
  joyXCenter = xSum / 10;
  joyYCenter = ySum / 10;
  
  Serial.printf("Joystick Center: X=%d, Y=%d\n", joyXCenter, joyYCenter);
}

// ===== READ JOYSTICK =====
void readJoystick() {
  int xRaw = analogRead(JOY_X_PIN);
  int yRaw = analogRead(JOY_Y_PIN);
  
  // Calculate offset from center
  int xOffset = xRaw - joyXCenter;
  int yOffset = yRaw - joyYCenter;
  
  // Apply dead zone
  if (abs(xOffset) < joyDeadZone) xOffset = 0;
  if (abs(yOffset) < joyDeadZone) yOffset = 0;
  
  // Map to -100 to 100 range
  controlData.joyX = map(xOffset, -512, 512, -100, 100);
  controlData.joyY = map(yOffset, -512, 512, -100, 100);
  
  // Constrain values
  controlData.joyX = constrain(controlData.joyX, -100, 100);
  controlData.joyY = constrain(controlData. joyY, -100, 100);
}

// ===== READ BUTTONS =====
void readButtons() {
  // Emergency stop (active low - pressed = LOW)
  controlData.emergencyStop = (digitalRead(ESTOP_BTN) == LOW);
  
  // Cleaning button with toggle
  cleanBtnState = (digitalRead(CLEAN_BTN) == LOW);
  
  // Detect button press (rising edge)
  if (cleanBtnState && !cleanBtnLastState) {
    cleanToggle = ! cleanToggle;
    Serial.printf("Clean Toggle: %s\n", cleanToggle ? "ON" : "OFF");
  }
  cleanBtnLastState = cleanBtnState;
  
  controlData.cleanBtn = cleanToggle;
}

// ===== TRANSMIT DATA =====
void transmitData() {
  // Calculate checksum
  controlData.checksum = (controlData.joyX + controlData.joyY + 
                          controlData.cleanBtn + controlData.emergencyStop) & 0xFF;
  
  // Transmit
  digitalWrite(LED_TX, HIGH);
  bool success = radio.write(&controlData, sizeof(controlData));
  digitalWrite(LED_TX, LOW);
  
  if (success) {
    digitalWrite(LED_ERROR, LOW);
    
    // Debug output (every 500ms)
    static unsigned long lastDebug = 0;
    if (millis() - lastDebug > 500) {
      Serial.printf("TX: X=%d Y=%d Clean=%d Stop=%d\n",
                    controlData.joyX, controlData.joyY,
                    controlData.cleanBtn, controlData.emergencyStop);
      lastDebug = millis();
    }
  } else {
    digitalWrite(LED_ERROR, HIGH);
    Serial.println("Transmission FAILED");
  }
}