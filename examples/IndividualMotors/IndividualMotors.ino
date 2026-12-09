/**
 * IndividualMotors.ino
 * ─────────────────────────────────────────────────────────────────────
 * Example: Control each motor separately – Adafruit Motor Shield style
 * Library: BoticShieldV1 v2.1.0
 * Author : Raunak Choudhary
 * ─────────────────────────────────────────────────────────────────────
 * Every motor has its own direction AND its own speed:
 *   M1 Front Left  → speed pin D3      M2 Front Right → speed pin D5
 *   M3 Rear  Left  → speed pin D6      M4 Rear  Right → speed pin D9
 *
 * Commands: FORWARD, BACKWARD, BRAKE (fast stop), RELEASE (free coast)
 * ─────────────────────────────────────────────────────────────────────
 */

#include <BoticShieldV1.h>

BoticShieldV1 shield;

BoticMotor *frontLeft;
BoticMotor *frontRight;
BoticMotor *rearLeft;
BoticMotor *rearRight;

void setup() {
  Serial.begin(9600);
  shield.begin(150);

  frontLeft  = shield.getMotor(1);
  frontRight = shield.getMotor(2);
  rearLeft   = shield.getMotor(3);
  rearRight  = shield.getMotor(4);

  Serial.println(F("Botic Shield V1 — Individual Motor Control"));
}

void loop() {
  // 1. One motor at a time
  Serial.println(F("Front-left forward"));
  frontLeft->setSpeed(200);
  frontLeft->run(FORWARD);
  delay(1000);
  frontLeft->run(RELEASE);

  Serial.println(F("Rear-right backward"));
  rearRight->setSpeed(120);
  rearRight->run(BACKWARD);
  delay(1000);
  rearRight->run(RELEASE);

  // 2. Four different speeds at the same time
  Serial.println(F("All forward, 4 different speeds"));
  frontLeft->setSpeed(255);
  frontRight->setSpeed(200);
  rearLeft->setSpeed(150);
  rearRight->setSpeed(100);
  shield.forward();
  delay(1500);

  // 3. Signed speed: -255 … 255 (negative = backward)
  Serial.println(F("setVelocity: left back, right forward"));
  frontLeft->setVelocity(-180);
  rearLeft->setVelocity(-180);
  frontRight->setVelocity(180);
  rearRight->setVelocity(180);
  delay(800);

  // 4. Hard brake vs. coast
  Serial.println(F("Brake!"));
  shield.brake();               // fast stop
  delay(500);
  shield.stop();                // release: wheels spin freely

  // 5. All four commands in one update
  Serial.println(F("Diagonal pattern"));
  shield.setSpeed(170);
  shield.runAll(FORWARD,    // M1 front left
                RELEASE,    // M2 front right
                RELEASE,    // M3 rear left
                FORWARD);   // M4 rear right
  delay(1000);

  shield.stop();
  Serial.println(F("Loop done\n"));
  delay(2000);
}
