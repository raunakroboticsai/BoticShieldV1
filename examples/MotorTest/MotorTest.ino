/**
 * MotorTest.ino
 * ─────────────────────────────────────────────────────────────────────
 * Example: Test every motor one by one  (RUN THIS FIRST!)
 * Library: BoticShieldV1 v2.0.0
 * Author : Raunak Choudhary
 * ─────────────────────────────────────────────────────────────────────
 * Lift the robot so the wheels are off the ground, open Serial Monitor
 * (9600 baud) and watch each wheel:
 *
 *   M1 = Front Left  (Q0/Q1, speed D3)   M2 = Front Right (Q2/Q3, speed D5)
 *   M3 = Rear  Left  (Q4/Q5, speed D6)   M4 = Rear  Right (Q6/Q7, speed D9)
 *
 * If a motor does not move at all, check its speed pin wire / solder.
 *
 * Each motor spins FORWARD for 1.5 s, then BACKWARD for 1.5 s.
 * "Forward" must push the robot to the FRONT.
 *
 * If a wheel spins the wrong way, either swap its two motor wires, or
 * fix it in code (no rewiring) by adding this after robot.begin():
 *
 *     robot.setMotorInverted(3, true);   // e.g. motor 3 is reversed
 * ─────────────────────────────────────────────────────────────────────
 */

#include <BoticShieldV1.h>

BoticShieldV1 robot;

const char *const motorNames[] = {
  "", "M1 Front Left", "M2 Front Right", "M3 Rear Left", "M4 Rear Right"
};

void setup() {
  Serial.begin(9600);
  robot.begin(200);

  // Put your fixes here, e.g.:
  // robot.setMotorInverted(1, true);

  Serial.println(F("Botic Shield V1 — Motor Test"));
  Serial.println(F("Wheels off the ground! Starting in 3 s..."));
  delay(3000);
}

void loop() {
  for (uint8_t n = 1; n <= 4; n++) {
    BoticMotor *m = robot.getMotor(n);

    Serial.print(motorNames[n]);
    Serial.print(F(" (speed pin D"));
    Serial.print(m->getEnablePin());
    Serial.println(F(")  → FORWARD"));
    m->run(FORWARD);
    delay(1500);

    m->run(RELEASE);
    delay(400);

    Serial.print(motorNames[n]);
    Serial.println(F("  ← BACKWARD"));
    m->run(BACKWARD);
    delay(1500);

    m->run(RELEASE);
    delay(800);
  }

  Serial.println(F("All 4 motors together: FORWARD"));
  robot.forward();
  delay(1500);
  robot.stop();

  Serial.println(F("Done. Repeating in 4 s...\n"));
  delay(4000);
}
