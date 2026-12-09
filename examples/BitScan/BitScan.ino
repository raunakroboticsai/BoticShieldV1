/**
 * BitScan.ino — Botic Shield V1 hardware diagnostic (no library needed)
 * ─────────────────────────────────────────────────────────────────────
 * Turns ON one 74HC595 output at a time (Q0 … Q7) with ALL FOUR speed
 * pins ON, so you can see exactly which wheel each output moves.
 *
 * Expected (schematic Rev 1.2):
 *   Q0 → M1 backward     Q1 → M1 forward
 *   Q2 → M2 forward      Q3 → M2 backward
 *   Q4 → M3 backward     Q5 → M3 forward
 *   Q6 → M4 forward      Q7 → M4 backward
 *
 * Serial Monitor 9600. Wheels off the ground!
 * Type a number 0–7 to hold that output ON (for multimeter checks),
 * type  a  to go back to automatic scanning, type  s  to stop.
 * ─────────────────────────────────────────────────────────────────────
 */

const uint8_t DATA_PIN  = 11;
const uint8_t CLOCK_PIN = 13;
const uint8_t LATCH_PIN = 10;
const uint8_t EN_PINS[4] = { 3, 5, 6, 9 };

const char *const EXPECTED[8] = {
  "M1 (front left)  BACKWARD", "M1 (front left)  FORWARD",
  "M2 (front right) FORWARD",  "M2 (front right) BACKWARD",
  "M3 (rear left)   BACKWARD", "M3 (rear left)   FORWARD",
  "M4 (rear right)  FORWARD",  "M4 (rear right)  BACKWARD"
};

bool autoScan = true;

void sendByte(uint8_t v) {
  digitalWrite(LATCH_PIN, LOW);
  shiftOut(DATA_PIN, CLOCK_PIN, MSBFIRST, v);
  digitalWrite(LATCH_PIN, HIGH);
}

void enables(bool on) {
  for (uint8_t i = 0; i < 4; i++) digitalWrite(EN_PINS[i], on ? HIGH : LOW);
}

void showBit(uint8_t q) {
  Serial.print(F("Q")); Serial.print(q);
  Serial.print(F(" ON  (74HC595 pin "));
  Serial.print(q == 0 ? 15 : q);          // Q0 = pin 15, Q1–Q7 = pins 1–7
  Serial.print(F(")  expected: "));
  Serial.println(EXPECTED[q]);
  sendByte(1 << q);
  enables(true);
}

void allOff() {
  enables(false);
  sendByte(0);
}

void setup() {
  Serial.begin(9600);
  for (uint8_t i = 0; i < 4; i++) pinMode(EN_PINS[i], OUTPUT);
  pinMode(DATA_PIN, OUTPUT);
  pinMode(CLOCK_PIN, OUTPUT);
  pinMode(LATCH_PIN, OUTPUT);
  allOff();
  Serial.println(F("\n=== Botic Shield V1 — Bit Scan ==="));
  Serial.println(F("0-7 = hold one output, a = auto scan, s = stop\n"));
  delay(2000);
}

void loop() {
  if (Serial.available()) {
    char c = Serial.read();
    if (c >= '0' && c <= '7') { autoScan = false; allOff(); delay(200); showBit(c - '0'); }
    else if (c == 'a' || c == 'A') { autoScan = true; Serial.println(F("Auto scan")); }
    else if (c == 's' || c == 'S') { autoScan = false; allOff(); Serial.println(F("Stopped")); }
  }

  if (autoScan) {
    for (uint8_t q = 0; q < 8 && autoScan; q++) {
      showBit(q);
      delay(2000);
      allOff();
      delay(700);
      if (Serial.available()) return;     // let loop() read the command
    }
    if (autoScan) Serial.println(F("---- repeat ----\n"));
  }
}
