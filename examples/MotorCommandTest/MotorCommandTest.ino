/**
 * MotorCommandTest.ino
 * ─────────────────────────────────────────────────────────────────────
 * Test every motor of the Botic Shield V1 by typing commands in the
 * Serial Monitor (9600 baud, any line ending).
 * Library: BoticShieldV1 v2.1.0
 * ─────────────────────────────────────────────────────────────────────
 * COMMANDS  (n = motor 1–4, or "a" for all motors)
 *
 *   nf          motor n forward          e.g.  1f   af
 *   nb          motor n backward         e.g.  3b   ab
 *   ns          motor n stop (coast)     e.g.  2s
 *   nx          motor n brake            e.g.  4x
 *   nf 2000     forward for 2000 ms, then stop by itself
 *   nb 1500     backward for 1500 ms, then stop by itself
 *
 *   s           stop all motors
 *   v180        speed of all motors (0–255)
 *   nv150       speed of one motor      e.g.  2v150
 *   in          invert motor n (toggle) e.g.  i3
 *   nt95        trim motor n to 95 %    e.g.  2t95   (same-speed tuning)
 *   c           print your settings as code to paste in setup()
 *   r16         send a raw byte to the 74HC595 (hardware check)
 *   t           auto test: every motor forward, then backward
 *   p           print status of all motors
 *   ?           help
 *
 *   M1 = Front Left   M2 = Front Right   M3 = Rear Left   M4 = Rear Right
 *
 * SAME SPEED ON ALL WHEELS:
 *   1. Type  af  and watch the wheels.
 *   2. The fastest wheel gets a lower trim, e.g.  3t92
 *   3. Repeat until all look the same, then type  c  and paste the
 *      printed lines into your own sketch's setup().
 *
 * Lift the robot so the wheels are off the ground before testing!
 * ─────────────────────────────────────────────────────────────────────
 */

#include <BoticShieldV1.h>

BoticShieldV1 robot;

const char *const NAMES[] = {
  "", "M1 Front Left ", "M2 Front Right", "M3 Rear Left  ", "M4 Rear Right "
};

// Timed run: stop after this time (0 = no timer)
unsigned long stopAt = 0;
uint8_t       timedMotor = 0;   // 0 = all

// ── Helpers ───────────────────────────────────────────────────────
const __FlashStringHelper *cmdName(uint8_t cmd) {
  switch (cmd) {
    case FORWARD:  return F("FORWARD");
    case BACKWARD: return F("BACKWARD");
    case BRAKE:    return F("BRAKE");
    default:       return F("STOP");
  }
}

void printStatus() {
  Serial.println(F("──────────── Status ────────────"));
  for (uint8_t n = 1; n <= 4; n++) {
    BoticMotor *m = robot.getMotor(n);
    Serial.print(NAMES[n]);
    Serial.print(F("  "));
    Serial.print(cmdName(m->getCommand()));
    Serial.print(F("  speed="));
    Serial.print(m->getSpeed());
    Serial.print(F("  pin=D"));
    Serial.print(m->getEnablePin());
    Serial.print(F("  trim="));
    Serial.print(m->getTrim());
    Serial.print(F("%"));
    if (m->isInverted()) Serial.print(F("  (inverted)"));
    Serial.println();
  }
  Serial.print(F("74HC595 byte: 0b"));
  for (int8_t b = 7; b >= 0; b--) Serial.print((robot.getRaw() >> b) & 1);
  Serial.println();
  Serial.println(F("────────────────────────────────"));
}

void printCode() {
  Serial.println(F("\n// Paste into setup(), after robot.begin():"));
  for (uint8_t n = 1; n <= 4; n++) {
    BoticMotor *m = robot.getMotor(n);
    if (m->isInverted()) {
      Serial.print(F("robot.setMotorInverted(")); Serial.print(n); Serial.println(F(", true);"));
    }
    if (m->getTrim() != 100) {
      Serial.print(F("robot.setMotorTrim(")); Serial.print(n); Serial.print(F(", "));
      Serial.print(m->getTrim()); Serial.println(F(");"));
    }
  }
  Serial.println(F("// (nothing above = no changes needed)\n"));
}

void printHelp() {
  Serial.println(F("\nCommands (n = 1-4 or a = all):"));
  Serial.println(F("  nf / nb        forward / backward     e.g. 1f, ab"));
  Serial.println(F("  ns / nx        stop / brake           e.g. 2s, 4x"));
  Serial.println(F("  nf 2000        run 2000 ms then stop  e.g. 3b 1500"));
  Serial.println(F("  s              stop all"));
  Serial.println(F("  v180 / nv150   speed all / one motor"));
  Serial.println(F("  in             invert motor n         e.g. i3"));
  Serial.println(F("  ntXX           trim motor n to XX %   e.g. 2t95"));
  Serial.println(F("  c              print settings as code"));
  Serial.println(F("  rXX            raw 74HC595 byte       e.g. r16"));
  Serial.println(F("  t              auto test all motors"));
  Serial.println(F("  p              status"));
  Serial.println(F("  ?              this help\n"));
}

// Run one motor (n = 1–4) or all (n = 0)
void runMotor(uint8_t n, uint8_t cmd) {
  if (n == 0) {
    robot.runAll(cmd, cmd, cmd, cmd);
    Serial.print(F("ALL motors"));
  } else {
    robot.getMotor(n)->run(cmd);
    Serial.print(NAMES[n]);
  }
  Serial.print(F(" → "));
  Serial.println(cmdName(cmd));
}

void autoTest() {
  Serial.println(F("\nAuto test: each motor 1.5 s forward, 1.5 s backward"));
  for (uint8_t n = 1; n <= 4; n++) {
    runMotor(n, FORWARD);
    delay(1500);
    runMotor(n, RELEASE);
    delay(400);
    runMotor(n, BACKWARD);
    delay(1500);
    runMotor(n, RELEASE);
    delay(700);
  }
  Serial.println(F("Auto test done. Wrong direction? Type i<n>, e.g. i3\n"));
}

// ── Command parser ────────────────────────────────────────────────
void handle(String line) {
  line.trim();
  line.toLowerCase();
  if (line.length() == 0) return;

  char c0 = line.charAt(0);

  // Single-letter commands
  if (line == "s")  { robot.stop(); stopAt = 0; Serial.println(F("ALL motors → STOP")); return; }
  if (line == "t")  { stopAt = 0; autoTest(); return; }
  if (line == "p")  { printStatus(); return; }
  if (line == "c")  { printCode(); return; }

  // r16 → raw byte to the 74HC595 (enables follow it)
  if (c0 == 'r') {
    int v = constrain(line.substring(1).toInt(), 0, 255);
    stopAt = 0;
    robot.sendRaw((uint8_t)v);
    Serial.print(F("Raw byte = ")); Serial.print(v);
    Serial.print(F("  (Q7..Q0 = "));
    for (int8_t b = 7; b >= 0; b--) Serial.print((v >> b) & 1);
    Serial.println(F(")"));
    return;
  }
  if (line == "?" || line == "h") { printHelp(); return; }

  // v180 → speed all
  if (c0 == 'v') {
    int s = constrain(line.substring(1).toInt(), 0, 255);
    robot.setSpeed(s);
    Serial.print(F("Speed ALL = ")); Serial.println(s);
    return;
  }

  // i3 → invert motor 3
  if (c0 == 'i' && line.length() >= 2) {
    uint8_t n = line.charAt(1) - '0';
    if (n >= 1 && n <= 4) {
      BoticMotor *m = robot.getMotor(n);
      m->setInverted(!m->isInverted());
      Serial.print(NAMES[n]);
      Serial.println(m->isInverted() ? F(" inverted") : F(" normal"));
      return;
    }
  }

  // n + action  (1f, ab, 3x, 2v150, 1f 2000)
  uint8_t n;
  if (c0 == 'a')                   n = 0;
  else if (c0 >= '1' && c0 <= '4') n = c0 - '0';
  else { Serial.print(F("Unknown: ")); Serial.println(line); printHelp(); return; }

  if (line.length() < 2) { Serial.println(F("Add an action: f, b, s, x or v")); return; }
  char act = line.charAt(1);

  // 2t95 → trim
  if (act == 't' && n != 0) {
    int t = constrain(line.substring(2).toInt(), 0, 100);
    robot.setMotorTrim(n, t);
    Serial.print(NAMES[n]); Serial.print(F(" trim = ")); Serial.print(t); Serial.println(F("%"));
    return;
  }

  if (act == 'v') {
    int s = constrain(line.substring(2).toInt(), 0, 255);
    if (n == 0) robot.setSpeed(s);
    else        robot.setMotorSpeed(n, s);
    Serial.print(n == 0 ? F("Speed ALL") : F("Speed M"));
    if (n) Serial.print(n);
    Serial.print(F(" = ")); Serial.println(s);
    return;
  }

  uint8_t cmd;
  switch (act) {
    case 'f': cmd = FORWARD;  break;
    case 'b': cmd = BACKWARD; break;
    case 's': cmd = RELEASE;  break;
    case 'x': cmd = BRAKE;    break;
    default:
      Serial.print(F("Unknown action: ")); Serial.println(act);
      return;
  }

  runMotor(n, cmd);

  // Optional time: "1f 2000"
  long ms = line.substring(2).toInt();
  if (ms > 0 && (cmd == FORWARD || cmd == BACKWARD)) {
    stopAt = millis() + (unsigned long)ms;
    timedMotor = n;
    if (stopAt == 0) stopAt = 1;
    Serial.print(F("  (stops in ")); Serial.print(ms); Serial.println(F(" ms)"));
  } else {
    stopAt = 0;
  }
}

// ── Setup / loop ──────────────────────────────────────────────────
void setup() {
  Serial.begin(9600);
  Serial.setTimeout(50);       // works with "No line ending" too
  robot.begin(200);

  Serial.println(F("\n=== Botic Shield V1 — Motor Command Test ==="));
  Serial.println(F("Lift the wheels off the ground!"));
  printHelp();
  printStatus();
}

void loop() {
  if (Serial.available()) {
    handle(Serial.readStringUntil('\n'));
  }

  // Timed run finished?
  if (stopAt && (long)(millis() - stopAt) >= 0) {
    stopAt = 0;
    Serial.print(F("Time up → "));
    runMotor(timedMotor, RELEASE);
  }
}
