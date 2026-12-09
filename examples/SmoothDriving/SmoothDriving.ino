/**
 * SmoothDriving.ino
 * ─────────────────────────────────────────────────────────────────────
 * Example: Smooth curves, soft start and drive-straight calibration
 * Library: BoticShieldV1 v2.1.0
 * Author : Raunak Choudhary
 * ─────────────────────────────────────────────────────────────────────
 * tankDrive(left, right)      each side -255 … 255
 * arcadeDrive(throttle, turn) like a joystick: forward/back + left/right
 * setMotorTrim(n, percent)    slow down a faster motor so you go straight
 * ─────────────────────────────────────────────────────────────────────
 */

#include <BoticShieldV1.h>

BoticShieldV1 robot;

void setup() {
  Serial.begin(9600);
  robot.begin();

  // Drive-straight calibration: if the robot drifts LEFT, the right
  // side is faster → trim the right motors a little (and vice versa).
  // robot.setMotorTrim(2, 95);   // front right at 95 %
  // robot.setMotorTrim(4, 95);   // rear right  at 95 %

  Serial.println(F("Botic Shield V1 — Smooth Driving"));
}

void loop() {
  // 1. Soft start: ramp up instead of jumping to full speed
  Serial.println(F("Soft start"));
  for (int s = 0; s <= 220; s += 10) {
    robot.tankDrive(s, s);
    delay(30);
  }
  delay(1000);

  // 2. Gentle curve right: left side faster than right side
  Serial.println(F("Curve right"));
  robot.tankDrive(220, 110);
  delay(1500);

  // 3. Gentle curve left
  Serial.println(F("Curve left"));
  robot.tankDrive(110, 220);
  delay(1500);

  // 4. Joystick style: half throttle, a bit of right turn
  Serial.println(F("Arcade: forward + right"));
  robot.arcadeDrive(150, 60);
  delay(1500);

  // 5. Spin in place with arcade (throttle 0)
  Serial.println(F("Spin left"));
  robot.arcadeDrive(0, -180);
  delay(800);

  // 6. Soft stop: ramp down, then brake
  Serial.println(F("Soft stop"));
  for (int s = 220; s >= 0; s -= 10) {
    robot.tankDrive(s, s);
    delay(30);
  }
  robot.brake();
  delay(300);
  robot.stop();

  Serial.println(F("Done, again in 3 s\n"));
  delay(3000);
}
