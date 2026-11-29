# Input & Output Control - Intelligent AI

**Project: Smart Parking Barrier System (Arduino Uno + ESP32)**
**Outputs used: red LEDs and an RGB LED only**

**Author:** Praise Ndukwe
** Matric Number:** U23MTE1043
**Course:** Mechatronics Engineering, AFIT Kaduna
**Simulator used:** Wokwi (https://wokwi.com)

---

## 1. Introduction

Input and output control is the basis of every embedded system: **inputs** (sensors, switches) tell the system what is happening, a **controller** (Arduino or ESP32) decides what to do, and **outputs** act on that decision.

This project builds a **Smart Parking Barrier System** made of two cooperating circuits, where all outputs are **red LEDs and an RGB LED**:

1. **Entrance Gate (Arduino Uno):** detects an approaching car with an ultrasonic sensor and shows the barrier state on an RGB LED (red = closed, blue = moving, green = open). A red LED shows that a car is detected.
2. **Parking Lot Monitor (ESP32):** monitors three parking slots with one red LED per slot (on = car parked), and an RGB LED that summarises the whole lot (green = all free, yellow = some free, blinking red = full). Yellow is made by mixing red and green on the RGB LED.

The "intelligent" part is the decision logic: a distance threshold, a hold timer, a safety re-check while the barrier is closing, and a lot-wide status that changes with the number of free slots.

---

## 2. App Used

**Wokwi Online Simulator** (https://wokwi.com)

Wokwi was chosen because it supports both Arduino Uno and ESP32, runs in a web browser (including on a phone), and has interactive parts (distance slider, slide switches) that make it easy to demonstrate inputs changing.

---

## 3. Components

### Circuit 1: Arduino Uno (Entrance Gate)

| Component | Quantity | Role |
|---|---|---|
| Arduino Uno | 1 | Controller |
| HC-SR04 ultrasonic sensor | 1 | Input: detects car distance |
| RGB LED (common cathode) | 1 | Output: barrier state |
| Red LED | 1 | Output: car detected |
| 220 ohm resistors | 4 | Current limiting (3 for RGB, 1 for red LED) |

### Circuit 2: ESP32 (Parking Lot)

| Component | Quantity | Role |
|---|---|---|
| ESP32 DevKit V1 | 1 | Controller |
| Slide switches | 3 | Input: car present in slot |
| Red LEDs | 3 | Output: slot occupied (on = car parked) |
| RGB LED (common cathode) | 1 | Output: whole-lot status |
| 220 ohm resistors | 6 | Current limiting (3 for slot LEDs, 3 for RGB) |

---

## 4. Procedure

### 4.1 Design approach

1. Chose a real-world problem (controlling access to a car park) that needs both inputs and outputs.
2. Split the system into two parts: one board controls the **gate**, the other monitors the **slots**.
3. Because only LEDs and RGB LEDs are used as outputs, the RGB colour is used to show the *state* of the system (closed, moving, open, full).
4. Wrote the decision rules first, then wired and tested each circuit separately in Wokwi, then recorded both.

### 4.2 Building the Arduino circuit (drag and drop)

1. Open Wokwi and click **New Project**, then select **Arduino Uno**.
2. Click the blue **+** button to add parts: HC-SR04, RGB LED, red LED and 4 resistors (set each to 220 ohm).
3. Drag each part onto the canvas and wire it as shown below.
4. Paste the code into `sketch.ino` and press the green **Start** button.
5. Click the ultrasonic sensor and move the distance slider to test.

**Wiring (Arduino Uno):**

| From | To |
|---|---|
| HC-SR04 VCC | 5V |
| HC-SR04 GND | GND |
| HC-SR04 TRIG | D9 |
| HC-SR04 ECHO | D10 |
| RGB LED R pin | D3 through a 220 ohm resistor |
| RGB LED G pin | D5 through a 220 ohm resistor |
| RGB LED B pin | D6 through a 220 ohm resistor |
| RGB LED COM pin | GND |
| Red LED anode (+) | D7 through a 220 ohm resistor |
| Red LED cathode (-) | GND |

### 4.3 Building the ESP32 circuit (drag and drop)

1. Create a second project: **New Project**, then select **ESP32**.
2. Add parts: 3 slide switches, 3 red LEDs, 1 RGB LED and 6 resistors (220 ohm).
3. Wire as shown below, paste the code, and press **Start**.
4. Click the slide switches to park or remove "cars".

**Wiring (ESP32):**

| From | To |
|---|---|
| Slot 1 switch pin 2 (middle) | GPIO 32 |
| Slot 2 switch pin 2 (middle) | GPIO 33 |
| Slot 3 switch pin 2 (middle) | GPIO 14 |
| Slot switches pin 1 | GND |
| Red LED 1 / 2 / 3 anode (slot occupied) through 220 ohm | GPIO 18 / 19 / 23 |
| All slot LED cathodes | GND |
| RGB LED R pin | GPIO 4 through a 220 ohm resistor |
| RGB LED G pin | GPIO 16 through a 220 ohm resistor |
| RGB LED B pin | GPIO 17 through a 220 ohm resistor |
| RGB LED COM pin | GND |

---

## 5. Code

### 5.1 Arduino Uno: Entrance Gate (`arduino/gate.ino`)

```cpp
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
```

### 5.2 ESP32: Parking Lot Monitor (`esp32/parking.ino`)

```cpp
const int TOTAL_SLOTS = 3;
const int slotPin[TOTAL_SLOTS] = {32, 33, 14};  // inputs (switch to GND = car parked)
const int redPin[TOTAL_SLOTS]  = {18, 19, 23};  // LED on = slot occupied

const int RGB_R = 4;
const int RGB_G = 16;
const int RGB_B = 17;

int lastFree = -1;   // last free-slot count printed

// Set the RGB LED (1 = on, 0 = off). Common cathode.
void setRGB(int r, int g, int b) {
  digitalWrite(RGB_R, r);
  digitalWrite(RGB_G, g);
  digitalWrite(RGB_B, b);
}

void setup() {
  Serial.begin(115200);

  for (int i = 0; i < TOTAL_SLOTS; i++) {
    pinMode(slotPin[i], INPUT_PULLUP);
    pinMode(redPin[i], OUTPUT);
  }
  pinMode(RGB_R, OUTPUT);
  pinMode(RGB_G, OUTPUT);
  pinMode(RGB_B, OUTPUT);
}

void loop() {
  int freeSlots = 0;

  // Read inputs and set the slot LEDs
  for (int i = 0; i < TOTAL_SLOTS; i++) {
    bool occupied = (digitalRead(slotPin[i]) == LOW);
    digitalWrite(redPin[i], occupied);
    if (!occupied) freeSlots++;
  }

  // Lot-wide status on the RGB LED
  if (freeSlots == TOTAL_SLOTS) {
    setRGB(0, 1, 0);                       // green: all free
  } else if (freeSlots > 0) {
    setRGB(1, 1, 0);                       // yellow: some free
  } else {
    bool blinkOn = (millis() / 400) % 2;   // blinking red: lot full
    setRGB(blinkOn, 0, 0);
  }

  // Print only when the count changes
  if (freeSlots != lastFree) {
    Serial.print("Free slots: ");
    Serial.println(freeSlots);
    lastFree = freeSlots;
  }

  delay(50);
}
```

---

## 6. How It Works (Decision Logic)

### Entrance Gate (Arduino)

| Condition | Red LED | RGB LED |
|---|---|---|
| No car, gate closed | Off | Red (closed) |
| Car closer than 20 cm | On | Blue for 1.5 s (opening), then green (open) |
| Car still present | On | Green, hold timer keeps resetting |
| No car for 5 seconds | Off | Blue for 1.5 s (closing), then red |
| Car appears while closing | On | Flashes red 3 times, then back to green (safety) |

### Parking Lot (ESP32)

| Condition | Slot LEDs | RGB LED |
|---|---|---|
| All 3 slots free | All off | Green |
| 1 or 2 slots free | On only for occupied slots | Yellow (red + green mixed) |
| All slots occupied | All on | Blinking red (lot full) |

---

## 7. Results

### Arduino circuit (Entrance Gate)

![Arduino circuit](images/arduino-circuit.jpg)

Screen recording: [arduino-demo.mp4](videos/arduino-demo.mp4)

Wokwi project link: https://wokwi.com/projects/481967755182028801

### ESP32 circuit (Parking Lot)

![ESP32 circuit](images/esp32-circuit.jpg)

Screen recording: [esp32-demo.mp4](videos/esp32-demo.mp4)

Wokwi project link: https://wokwi.com/projects/481998636084599809

### Observations

- Moving the ultrasonic distance slider below 20 cm turned on the red LED, and the RGB LED went blue then green as the gate opened.
- Moving the slider back above 20 cm closed the gate after the 5-second hold time (blue, then red).
- Moving the slider below 20 cm during closing made the RGB LED flash red and the gate reopened.
- Toggling the slot switches turned each slot's red LED on or off, and the RGB LED moved from green to yellow to blinking red as the lot filled.

---

## 8. Conclusion

This project shows how sensors (inputs) combined with decision logic can control simple outputs in a useful way. Even with only LEDs and RGB LEDs as outputs, colour and blinking patterns communicate the system's state clearly. Two boards were used for two roles: the Arduino Uno handles real-time gate control, and the ESP32 handles slot monitoring. Possible future improvements include linking the two boards over Wi-Fi so the gate stays shut when the lot is full, and adding an RFID reader for authorised cars.

---

## 9. Repository Structure

```
.
├── README.md
├── arduino/
│   └── gate.ino
├── esp32/
│   └── parking.ino
├── images/
│   ├── arduino-circuit.jpg
│   └── esp32-circuit.jpg
└── videos/
    ├── arduino-demo.mp4
    └── esp32-demo.mp4
```
