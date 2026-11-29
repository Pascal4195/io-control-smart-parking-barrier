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
