/**
 * BluetoothControl.ino
 * ─────────────────────────────────────────────────────────────────────
 * Example: Control the robot via Serial / Bluetooth (HC-05 / HC-06)
 * Library: BoticShieldV1 v2.1.0
 * Author : Raunak Choudhary
 * ─────────────────────────────────────────────────────────────────────
 * Works with Serial Monitor and with the common "Arduino Bluetooth
 * RC Car" style apps.
 *
 *   F  Forward          B  Backward
 *   L  Turn left        R  Turn right        (tank turn, in place)
 *   G  Forward-left     I  Forward-right     (smooth curve)
 *   H  Backward-left    J  Backward-right
 *   S  Stop             X  Brake
 *   0–9  Speed 0 %…90 %     q  Speed 100 %
 *   +  Speed up (+20)   -  Speed down (-20)
 *
 * HC-05 wiring: TX → D0 (RX), RX → D1 (TX) through a voltage divider.
 * Unplug the HC-05 while uploading the sketch!
 * ─────────────────────────────────────────────────────────────────────
 */

#include <BoticShieldV1.h>

BoticShieldV1 robot;

int  currentSpeed = 200;   // int so +/- can't wrap around
char lastMotion   = 'S';   // re-applied when the speed changes

// Run a motion letter at the current speed.
void doMotion(char cmd) {
  int fast  = currentSpeed;
  int slow  = currentSpeed * 4 / 10;   // inner side of a curve: 40 %

  switch (cmd) {
    case 'F': robot.tankDrive( fast,  fast); break;
    case 'B': robot.tankDrive(-fast, -fast); break;
    case 'L': robot.tankDrive(-fast,  fast); break;   // tank turn
    case 'R': robot.tankDrive( fast, -fast); break;
    case 'G': robot.tankDrive( slow,  fast); break;   // forward-left curve
    case 'I': robot.tankDrive( fast,  slow); break;   // forward-right curve
    case 'H': robot.tankDrive(-slow, -fast); break;   // backward-left
    case 'J': robot.tankDrive(-fast, -slow); break;   // backward-right
    case 'X': robot.brake();                 break;
    default:  robot.stop();  cmd = 'S';      break;
  }
  lastMotion = cmd;
}

void setSpeedTo(int s) {
  currentSpeed = constrain(s, 0, 255);
  Serial.print(F("Speed → "));
  Serial.println(currentSpeed);
  if (lastMotion != 'S' && lastMotion != 'X') doMotion(lastMotion);
}

void setup() {
  Serial.begin(9600);
  robot.begin(currentSpeed);
  Serial.println(F("Botic Shield V1 — Bluetooth Control ready!"));
  Serial.println(F("Commands: F B L R G I H J S X 0-9 q + -"));
}

void loop() {
  if (!Serial.available()) return;

  char cmd = (char)Serial.read();
  if (cmd >= 'a' && cmd <= 'z' && cmd != 'q') cmd -= 32;   // to upper case

  switch (cmd) {
    case 'F': case 'B': case 'L': case 'R':
    case 'G': case 'I': case 'H': case 'J':
    case 'S': case 'X':
      doMotion(cmd);
      break;

    case '+': setSpeedTo(currentSpeed + 20); break;
    case '-': setSpeedTo(currentSpeed - 20); break;
    case 'q': case 'Q': setSpeedTo(255);     break;

    default:
      if (cmd >= '0' && cmd <= '9') setSpeedTo((cmd - '0') * 255 / 10);
      // Ignore everything else (newlines, spaces, app status bytes...)
      break;
  }
}
