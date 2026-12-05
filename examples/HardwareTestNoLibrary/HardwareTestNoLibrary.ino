/**
 * HardwareTestNoLibrary.ino
 * ─────────────────────────────────────────────────────────────────────
 * Raw hardware test for the Botic Shield V1 — does NOT use the library.
 * Use it to check the PCB itself (soldering, 74HC595, L293D, motors).
 * Author : Raunak Choudhary
 * ─────────────────────────────────────────────────────────────────────
 * Pins (schematic Rev 1.2):
 *   74HC595: SER = D11, SRCLK = D13, RCLK = D10
 *   Enables: M1 = D3, M2 = D5, M3 = D6, M4 = D9
 *
 * 74HC595 bits:
 *   M1 = Q0/Q1   M2 = Q2/Q3   M3 = Q4/Q5   M4 = Q6/Q7
 *   Forward bits: Q1, Q2, Q5, Q6  →  0b01100110
 * ─────────────────────────────────────────────────────────────────────
 */

const uint8_t DATA_PIN  = 11;
const uint8_t CLOCK_PIN = 13;
const uint8_t LATCH_PIN = 10;
const uint8_t EN_PINS[4] = { 3, 5, 6, 9 };   // M1, M2, M3, M4

const uint8_t TEST_SPEED = 200;

void sendData(uint8_t data) {
  digitalWrite(LATCH_PIN, LOW);
  shiftOut(DATA_PIN, CLOCK_PIN, MSBFIRST, data);
  digitalWrite(LATCH_PIN, HIGH);
}

void enableAll(uint8_t speed) {
  for (uint8_t i = 0; i < 4; i++) analogWrite(EN_PINS[i], speed);
}

void test(const __FlashStringHelper *name, uint8_t pattern, uint16_t ms) {
  Serial.print(name);
  Serial.print(F("  (0b"));
  for (int8_t b = 7; b >= 0; b--) Serial.print((pattern >> b) & 1);
  Serial.println(F(")"));

  sendData(pattern);
  enableAll(TEST_SPEED);
  delay(ms);

  enableAll(0);          // enables OFF = free coast
  sendData(0);
  delay(1000);
}

void setup() {
  Serial.begin(9600);

  for (uint8_t i = 0; i < 4; i++) {
    pinMode(EN_PINS[i], OUTPUT);
    digitalWrite(EN_PINS[i], LOW);
  }
  pinMode(DATA_PIN, OUTPUT);
  pinMode(CLOCK_PIN, OUTPUT);
  pinMode(LATCH_PIN, OUTPUT);
  sendData(0);

  Serial.println(F("Botic Shield V1 — raw hardware test"));
  delay(2000);
}

void loop() {
  // Each motor alone, forward
  test(F("M1 front-left  forward"), 0b00000010, 1500);
  test(F("M2 front-right forward"), 0b00000100, 1500);
  test(F("M3 rear-left   forward"), 0b00100000, 1500);
  test(F("M4 rear-right  forward"), 0b01000000, 1500);

  // Whole robot
  test(F("Forward"),     0b01100110, 2000);
  test(F("Backward"),    0b10011001, 2000);
  test(F("Left"),        0b01000100, 1500);
  test(F("Right"),       0b00100010, 1500);
  test(F("Sharp left"),  0b01010101, 1000);
  test(F("Sharp right"), 0b10101010, 1000);

  Serial.println(F("Done, again in 3 s\n"));
  delay(3000);
}
