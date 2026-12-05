/**
 * NonBlocking.ino
 * ─────────────────────────────────────────────────────────────────────
 * Example: Timed moves without delay() – the Arduino stays free to
 *          read sensors, Bluetooth, buttons... while the robot moves.
 * Library: BoticShieldV1 v2.0.0
 * Author : Raunak Choudhary
 * ─────────────────────────────────────────────────────────────────────
 * startMove(direction, ms) starts a move that stops by itself.
 * robot.update() MUST be called on every loop().
 *
 * Direction letters:
 *   F forward   B backward   L left        R right
 *   S sharp left            T sharp right  X brake   (other = stop)
 * ─────────────────────────────────────────────────────────────────────
 */

#include <BoticShieldV1.h>

BoticShieldV1 robot;

// A little route: letter + time in ms
const char          routeDir[]  = { 'F',  'S', 'F',  'T', 'B' };
const unsigned long routeTime[] = { 2000, 600, 1500, 600, 1000 };
const uint8_t       routeLen    = sizeof(routeDir);

uint8_t       step     = 0;
unsigned long lastBlink = 0;

void setup() {
  Serial.begin(9600);
  pinMode(LED_BUILTIN, OUTPUT);
  robot.begin(180);
  Serial.println(F("Botic Shield V1 — Non-blocking route"));
}

void loop() {
  // Keep the timer running (stops the motors when time is up)
  robot.update();

  // Start the next step when the previous one finished
  if (!robot.isMoving()) {
    if (step < routeLen) {
      Serial.print(F("Step ")); Serial.print(step + 1);
      Serial.print(F(": ")); Serial.println(routeDir[step]);
      robot.startMove(routeDir[step], routeTime[step]);
      step++;
    } else {
      step = 0;                       // restart the route
      robot.startMove('P', 2000);     // 'P' = pause (stop) 2 s
    }
  }

  // Meanwhile, do other work – here we just blink the LED
  if (millis() - lastBlink >= 250) {
    lastBlink = millis();
    digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
  }
}
