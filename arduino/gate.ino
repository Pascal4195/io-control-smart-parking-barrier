// ---------- Pin definitions ----------
const int TRIG_PIN = 9;
const int ECHO_PIN = 10;
const int CAR_LED  = 7;   // red LED: car detected
const int RGB_R    = 3;
const int RGB_G    = 5;
const int RGB_B    = 6;

// ---------- Settings ----------
const int DETECT_CM = 20;              // car detected closer than this
const unsigned long HOLD_MS = 5000;    // keep gate open this long after car leaves
const unsigned long MOVE_MS = 1500;    // time the barrier takes to open/close

bool gateIsOpen = false;
unsigned long lastCarSeen = 0;

// Set the RGB LED (1 = on, 0 = off). Common cathode.
void setRGB(int r, int g, int b) {
  digitalWrite(RGB_R, r);
  digitalWrite(RGB_G, g);
  digitalWrite(RGB_B, b);
}

// Measure distance in cm using the HC-SR04
long readDistanceCm() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 30000);  // timeout 30 ms
  if (duration == 0) return 400;                   // nothing detected
  return duration * 0.034 / 2;
}

// Blue = barrier moving, then green = open
void openGate() {
  setRGB(0, 0, 1);
  delay(MOVE_MS);
  setRGB(0, 1, 0);
  gateIsOpen = true;
  Serial.println("Gate OPEN");
}

// Blue = barrier moving; if a car appears while closing, flash red and reopen
void closeGate() {
  setRGB(0, 0, 1);
  unsigned long start = millis();

  while (millis() - start < MOVE_MS) {
    if (readDistanceCm() < DETECT_CM) {
      Serial.println("Obstacle! Reopening");
      for (int i = 0; i < 3; i++) {
        setRGB(1, 0, 0);
        delay(150);
        setRGB(0, 0, 0);
        delay(150);
      }
      setRGB(0, 1, 0);          // back to open
      lastCarSeen = millis();
      return;
    }
    delay(50);
  }

  setRGB(1, 0, 0);              // red = closed
  gateIsOpen = false;
  Serial.println("Gate CLOSED");
}

void setup() {
  Serial.begin(9600);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(CAR_LED, OUTPUT);
  pinMode(RGB_R, OUTPUT);
  pinMode(RGB_G, OUTPUT);
  pinMode(RGB_B, OUTPUT);

  setRGB(1, 0, 0);              // start closed (red)
  Serial.println("Smart Parking Gate ready");
}

void loop() {
  long distance = readDistanceCm();
  bool carNear = (distance < DETECT_CM);

  digitalWrite(CAR_LED, carNear);

  if (carNear) {
    lastCarSeen = millis();
    if (!gateIsOpen) openGate();
  } else if (gateIsOpen && (millis() - lastCarSeen > HOLD_MS)) {
    closeGate();
  }

  delay(100);
}
