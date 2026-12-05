/**
 * ObstacleAvoidance.ino
 * ─────────────────────────────────────────────────────────────────────
 * Project: Obstacle-avoiding robot with an ultrasonic sensor on a servo
 * Library: BoticShieldV1 v2.0.0
 * Author : Raunak Choudhary
 * ─────────────────────────────────────────────────────────────────────
 * Wiring on the Botic Shield V1:
 *   HC-SR04 ultrasonic → JST connector U8   (TRIG = A2, ECHO = A3)
 *   SG90 servo         → servo header P4    (signal = D4)
 *
 * How it works:
 *   - Drive forward while the path is clear.
 *   - Obstacle closer than OBSTACLE_DIST → stop, look left and right
 *     with the servo, turn towards the side with more space.
 *   - Both sides blocked → back up and turn.
 *
 * ⚠️ Servo + motor speed on UNO/Nano:
 *   The Servo library uses Timer1, and Timer1 also makes the PWM on D9
 *   (motor M4's speed pin). So the servo is attached ONLY while scanning
 *   (motors are stopped then) and detached again afterwards; then
 *   restoreTimer1() + robot.refresh() give M4 its speed control back.
 * ─────────────────────────────────────────────────────────────────────
 */

#include <BoticShieldV1.h>
#include <Servo.h>

BoticShieldV1 robot;
Servo scanner;

// ── Pins ──────────────────────────────────────────────────────────
const uint8_t TRIG_PIN  = A2;
const uint8_t ECHO_PIN  = A3;
const uint8_t SERVO_PIN = 4;

// ── Tuning ────────────────────────────────────────────────────────
const uint8_t  DRIVE_SPEED   = 120;  // 0–255, raise it if the robot is too slow
const uint8_t  TURN_SPEED    = 170;
const long     OBSTACLE_DIST = 30;   // cm
const long     CLEAR_MARGIN  = 5;    // cm difference needed to pick a side
const uint16_t TURN_TIME     = 320;  // ms for a tank turn (~90°, tune it)
const uint16_t BACKUP_TIME   = 300;  // ms
const uint8_t  SERVO_CENTER  = 90;
const uint8_t  SERVO_LEFT    = 150;
const uint8_t  SERVO_RIGHT   = 30;

int lastTurn = 0;   // -1 = left, +1 = right, 0 = none yet

// ── Ultrasonic ────────────────────────────────────────────────────
long readOnce() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  unsigned long duration = pulseIn(ECHO_PIN, HIGH, 20000UL);  // ~3.4 m max
  if (duration == 0) return 999;                               // nothing seen
  return (long)(duration * 0.034 / 2);
}

long getDistance() {
  long d1 = readOnce();
  delay(10);
  long d2 = readOnce();
  return (d1 + d2) / 2;
}

// ── Servo helpers ─────────────────────────────────────────────────
void restoreTimer1() {
#if defined(__AVR_ATmega328P__) || defined(__AVR_ATmega168__)
  // Put Timer1 back the way Arduino sets it up, so analogWrite(9) works.
  TIMSK1 &= ~_BV(OCIE1A);            // stop the Servo interrupt
  TCCR1A = _BV(WGM10);               // 8-bit phase-correct PWM
  TCCR1B = _BV(CS11) | _BV(CS10);    // prescaler 64 (~490 Hz)
#endif
}

long lookAt(uint8_t angle, uint16_t settleMs) {
  if (!scanner.attached()) scanner.attach(SERVO_PIN);
  scanner.write(angle);
  delay(settleMs);
  return getDistance();
}

void servoOff() {
  scanner.detach();
  restoreTimer1();
  robot.refresh();                   // re-write motor speed pins
}

// ── Moves ─────────────────────────────────────────────────────────
void driveForward() {
  robot.setSpeed(DRIVE_SPEED);
  robot.forward();
}

void turn(int dir) {                 // -1 left, +1 right
  robot.setSpeed(TURN_SPEED);
  if (dir < 0) robot.sharpLeft();
  else         robot.sharpRight();
  delay(TURN_TIME);
  robot.brake();
  delay(60);
  robot.stop();
  lastTurn = dir;
}

// ── Setup ─────────────────────────────────────────────────────────
void setup() {
  Serial.begin(9600);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  robot.begin(DRIVE_SPEED);

  lookAt(SERVO_CENTER, 400);         // point the sensor forward
  servoOff();

  Serial.println(F("Botic Shield V1 — Obstacle Avoidance"));
  delay(1000);
}

// ── Loop ──────────────────────────────────────────────────────────
void loop() {
  long front = getDistance();

  if (front > OBSTACLE_DIST) {       // path clear
    driveForward();
    return;
  }

  delay(40);                         // confirm (ignore one bad reading)
  if (getDistance() > OBSTACLE_DIST) {
    driveForward();
    return;
  }

  // Real obstacle
  robot.brake();
  delay(120);
  robot.stop();

  long left  = lookAt(SERVO_LEFT,   250);
  long right = lookAt(SERVO_RIGHT,  300);
  lookAt(SERVO_CENTER, 200);
  servoOff();

  Serial.print(F("Obstacle! left=")); Serial.print(left);
  Serial.print(F(" cm  right="));     Serial.print(right);
  Serial.println(F(" cm"));

  // Pick a side
  int dir;
  if (abs(left - right) > CLEAR_MARGIN) dir = (left > right) ? -1 : +1;
  else if (lastTurn != 0)                dir = lastTurn;     // avoid zig-zag
  else                                   dir = (left > right) ? -1 : +1;

  long chosen = (dir < 0) ? left : right;

  if (chosen > OBSTACLE_DIST) {
    turn(dir);
  } else {
    // Both sides blocked: back up, then turn the other way than last time
    robot.setSpeed(DRIVE_SPEED);
    robot.backward();
    delay(BACKUP_TIME);
    turn(lastTurn <= 0 ? +1 : -1);
  }
}
