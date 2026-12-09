<div align="center">

# BoticShieldV1

**Arduino library for the Botic Shield V1 — control all 4 DC motors with independent direction and speed.**

[![CI](https://github.com/raunakroboticsai/BoticShieldV1/actions/workflows/ci.yml/badge.svg)](https://github.com/raunakroboticsai/BoticShieldV1/actions/workflows/ci.yml)
[![Version](https://img.shields.io/badge/version-2.1.0-blue)](CHANGELOG.md)
[![License: MIT](https://img.shields.io/badge/license-MIT-green)](LICENSE)
[![Boards](https://img.shields.io/badge/boards-UNO%20%7C%20Nano%20%7C%20Mega%20%7C%20Leonardo-orange)](#board-compatibility)

<img src="extras/images/botic-shield-v1.jpg" alt="Botic Shield V1 on an Arduino UNO" width="420">

</div>

```cpp
#include <BoticShieldV1.h>

BoticShieldV1 robot;

void setup() { robot.begin(); }
void loop()  { robot.forward(); }
```

---

## Contents

- [Features](#features)
- [The hardware](#the-hardware)
- [Installation](#installation)
- [Quick start](#quick-start)
- [First run: test every motor](#first-run-test-every-motor)
- [API reference](#api-reference)
- [Examples](#examples)
- [Using a servo with the motors](#using-a-servo-with-the-motors)
- [Other connectors on the shield](#other-connectors-on-the-shield)
- [Troubleshooting](#troubleshooting)
- [Board compatibility](#board-compatibility)
- [Upgrading from v1.x](#upgrading-from-v1x)
- [Repository layout](#repository-layout)
- [Contributing](#contributing) · [Changelog](CHANGELOG.md) · [License](#license)

---

## Features

- **Adafruit Motor Shield style API** — `getMotor(n)`, `run(FORWARD | BACKWARD | BRAKE | RELEASE)`, `setSpeed()`
- **Independent speed for every motor** (4 PWM enable pins)
- **Robot commands** — `forward()`, `backward()`, soft `left()` / `right()`, tank-turn `sharpLeft()` / `sharpRight()`, `brake()`, `stop()`
- **Smooth driving** — `tankDrive(left, right)` and joystick-style `arcadeDrive(throttle, turn)` with signed speeds
- **Real brake vs. real coast** — uses the L293D enable correctly
- **Drive-straight calibration** — per-motor trim
- **Fix reversed motors in software** — `setMotorInverted()`
- **Timed moves** — blocking `moveFor()` or non-blocking `startMove()` + `update()`
- Glitch-free updates, works with any board that has `analogWrite()` and `shiftOut()`
- Unit-tested and compile-checked on every push (GitHub Actions)

---

## The hardware

<img src="extras/images/botic-shield-v1-pcb.jpg" alt="Botic Shield V1 PCB, assembled and bare" width="520">

The shield uses one **74HC595** shift register for the 8 direction lines and two **L293D** drivers for 4 DC motors. Each L293D has two enable pins, and each enable has its own Arduino PWM pin — so every motor has its own speed.

📄 **Schematic:** [PDF](extras/schematic/BoticShieldV1-schematic-rev1.2.pdf) · [PNG](extras/images/schematic.png)

### Pin mapping

| Signal | Arduino pin | Goes to |
|---|:---:|---|
| Shift register data (SER) | **D11** | 74HC595 pin 14 |
| Shift register clock (SRCLK) | **D13** | 74HC595 pin 11 |
| Shift register latch (RCLK) | **D10** | 74HC595 pin 12 |
| **M1** speed (PWM) | **D3** | L293D U2 1,2EN |
| **M2** speed (PWM) | **D5** | L293D U2 3,4EN |
| **M3** speed (PWM) | **D6** | L293D U4 1,2EN |
| **M4** speed (PWM) | **D9** | L293D U4 3,4EN |

74HC595 `G` (output enable) is tied to GND, `SRCLR` to +5 V. L293D logic supply (VCC1) is +5 V; motor supply (VCC2) is **VIN**, through switch S1 and reverse-polarity diode D1.

### Motor layout

```
            FRONT
   M1 ┌───────────────┐ M2
 (left)│               │(right)
       │               │
   M3 └───────────────┘ M4
            REAR

 Left side  = M1 + M3
 Right side = M2 + M4
```

### 74HC595 bit map

`shiftOut(MSBFIRST)` puts byte bit *n* on output Q*n*.

| Bit / Q | 7 | 6 | 5 | 4 | 3 | 2 | 1 | 0 |
|---|---|---|---|---|---|---|---|---|
| L293D input | U4 3A | U4 4A | U4 2A | U4 1A | U2 3A | U2 4A | U2 2A | U2 1A |
| Motor | M4 back | **M4 fwd** | **M3 fwd** | M3 back | M2 back | **M2 fwd** | **M1 fwd** | M1 back |
| Speed pin | D9 | D9 | D6 | D6 | D5 | D5 | D3 | D3 |

| Command | Binary | Hex |
|---|---|:---:|
| `forward()` | `01100110` | `0x66` |
| `backward()` | `10011001` | `0x99` |
| `left()` | `01000100` | `0x44` |
| `right()` | `00100010` | `0x22` |
| `sharpLeft()` | `01010101` | `0x55` |
| `sharpRight()` | `10101010` | `0xAA` |
| `brake()` | `11111111` | `0xFF` |
| `stop()` | `00000000` | `0x00` |

### How the L293D is driven

| Enable | Fwd bit | Back bit | Motor | Library |
|:---:|:---:|:---:|---|---|
| PWM (speed) | 1 | 0 | forward | `run(FORWARD)` |
| PWM (speed) | 0 | 1 | backward | `run(BACKWARD)` |
| HIGH | 1 | 1 | **brake** (fast stop) | `run(BRAKE)` / `brake()` |
| LOW | 0 | 0 | **coast** (spins freely) | `run(RELEASE)` / `stop()` |

> On an L293D, "both inputs LOW" with the enable HIGH is a brake, not a coast. A real coast needs the enable LOW — the library handles this.

---

## Installation

**Arduino IDE — ZIP (easiest)**

1. On this page click **Code → Download ZIP**.
2. Arduino IDE: **Sketch → Include Library → Add .ZIP Library…** and pick the downloaded file.
3. Check: **File → Examples → BoticShieldV1** should list the examples.

**Manual** — unzip into your `Arduino/libraries/` folder so that the path is `Arduino/libraries/BoticShieldV1/src/BoticShieldV1.h`, then restart the IDE.

**Git**

```bash
cd ~/Arduino/libraries      # Windows: Documents\Arduino\libraries
git clone https://github.com/raunakroboticsai/BoticShieldV1.git
```

**PlatformIO** — in `platformio.ini`:

```ini
lib_deps = https://github.com/raunakroboticsai/BoticShieldV1.git
```

---

## Quick start

```cpp
#include <BoticShieldV1.h>

BoticShieldV1 robot;          // default pins = Botic Shield V1

void setup() {
  robot.begin(180);           // all motors released, speed 180 (0–255)
}

void loop() {
  robot.forward();     delay(2000);
  robot.sharpLeft();   delay(600);
  robot.backward();    delay(1000);
  robot.stop();        delay(1000);
}
```

Each motor on its own, Adafruit style:

```cpp
BoticMotor *m1 = robot.getMotor(1);   // 1 FL, 2 FR, 3 RL, 4 RR
m1->setSpeed(150);
m1->run(FORWARD);                     // FORWARD, BACKWARD, BRAKE, RELEASE
```

---

## First run: test every motor

1. Lift the robot so the wheels are off the ground.
2. Upload **File → Examples → BoticShieldV1 → MotorTest** and open the Serial Monitor (9600 baud).
3. Each motor spins forward, then backward. "Forward" must push the robot to the front.
4. If a wheel spins the wrong way, swap its two wires **or** add this after `robot.begin()`:

```cpp
robot.setMotorInverted(3, true);   // e.g. motor 3 was reversed
```

If a motor doesn't move at all, check its speed pin (D3 / D5 / D6 / D9) and solder joints. **HardwareTestNoLibrary** tests the board without the library.

---

## API reference

### Setup

| Function | Description |
|---|---|
| `BoticShieldV1 robot;` | Default Botic Shield V1 pins |
| `BoticShieldV1 robot(data, clock, latch, en1, en2, en3, en4);` | Custom pins (defaults 11, 13, 10, 3, 5, 6, 9). Enables must be PWM pins |
| `robot.begin(speed = 200)` | Call once in `setup()`. Enables LOW, all motors released, speed stored for every motor |

### Robot movement

| Function | Left side (M1, M3) | Right side (M2, M4) |
|---|---|---|
| `forward()` | forward | forward |
| `backward()` | backward | backward |
| `left()` | coast | forward |
| `right()` | forward | coast |
| `sharpLeft()` | backward | forward |
| `sharpRight()` | forward | backward |
| `leftForward()` | forward | coast |
| `rightForward()` | coast | forward |
| `brake()` | brake | brake |
| `stop()` | coast | coast |
| `drive(leftCmd, rightCmd)` | `leftCmd` | `rightCmd` |
| `runAll(m1, m2, m3, m4)` | — set all four commands in one update — | |

These use each motor's current speed.

### One motor — `BoticMotor *m = robot.getMotor(n)`

`n` is 1–4 (or `BOTIC_FRONT_LEFT`, `BOTIC_FRONT_RIGHT`, `BOTIC_REAR_LEFT`, `BOTIC_REAR_RIGHT`). Returns `NULL` for any other number.

| Method | Description |
|---|---|
| `m->run(cmd)` | `FORWARD`, `BACKWARD`, `BRAKE`, `RELEASE` |
| `m->setSpeed(0–255)` / `m->getSpeed()` | Speed of this motor only |
| `m->setVelocity(-255…255)` | Signed speed: negative = backward, 0 = release |
| `m->setTrim(0–100)` / `m->getTrim()` | Percent of the speed actually sent (calibration) |
| `m->setInverted(bool)` / `m->isInverted()` | Flip direction |
| `m->getCommand()` | Last command |
| `m->getNumber()` / `m->getEnablePin()` | 1–4 / its PWM pin |

### Speed

| Function | Description |
|---|---|
| `setSpeed(s)` / `getSpeed()` | Same speed for all 4 motors |
| `setMotorSpeed(n, s)` / `getMotorSpeed(n)` | One motor |
| `setSideSpeed(left, right)` | Left (M1, M3) and right (M2, M4) |
| `setMotorTrim(n, percent)` | Calibration, 100 = no change |

PWM actually written = `speed × trim / 100`. Changing the speed of a released motor does not start it.

### Smooth driving

| Function | Description |
|---|---|
| `tankDrive(left, right)` | Each side −255…255 (negative = backward, 0 = coast) |
| `arcadeDrive(throttle, turn)` | Joystick: throttle −255…255, turn −255 (left) … 255 (right) |

```cpp
robot.tankDrive(220, 110);     // curve right
robot.tankDrive(-150, 150);    // spin left in place
robot.arcadeDrive(150, -60);   // forward, turning left
```

`tankDrive()`, `arcadeDrive()` and `setVelocity()` store new per-motor speeds, so call `setSpeed()` again before using `forward()` etc. at a fixed speed.

### Timed moves

| Function | Description |
|---|---|
| `move(letter)` | Run a motion by letter, no timer |
| `moveFor(letter, ms)` | Move, wait (`delay`), stop — **blocking** |
| `startMove(letter, ms)` | Start a move that stops by itself — **non-blocking** |
| `update()` | Call every `loop()` when using `startMove()`; returns `true` while moving |
| `isMoving()` | `true` while a timed move runs |

Letters: `F` forward · `B` backward · `L` left · `R` right · `S` sharp left · `T` sharp right · `X` brake · anything else = stop. Any other motion command cancels a running timed move.

```cpp
void loop() {
  robot.update();                       // always
  if (!robot.isMoving()) robot.startMove('F', 2000);
  // read sensors here — nothing is blocked
}
```

### Configuration and raw access

| Function | Description |
|---|---|
| `setMotorInverted(n, bool)` | Flip a motor |
| `configureMotor(n, fwdBit, backBit, enablePin)` | Custom wiring for one motor |
| `sendRaw(byte)` | Write a byte to the 74HC595; enables follow it (one bit = run, both = brake, none = coast) |
| `getRaw()` | Byte currently on the 74HC595 |
| `refresh()` | Re-write the shift register and all 4 enables |
| `matchPwmFrequency()` | UNO/Nano: same ~980 Hz PWM on D3/D5/D6/D9 (called by `begin()`) |

### Constants

`FORWARD` `BACKWARD` `BRAKE` `RELEASE` (same values as the Adafruit libraries; also available as `BOTIC_CMD_*`), `BOTIC_FORWARD` … `BOTIC_BRAKE` raw bytes (see the bit map), `BOTICSHIELDV1_VERSION`.

---

## Examples

**File → Examples → BoticShieldV1**

| Example | What it shows |
|---|---|
| **MotorTest** | Spins each motor alone — run this first |
| **MotorCommandTest** | Type commands in the Serial Monitor (`2f`, `3b`, `af`, `2t95`…) to test, trim and debug each motor |
| **BasicControl** | forward, backward, soft and sharp turns |
| **IndividualMotors** | Adafruit-style per-motor control, 4 different speeds, brake vs coast |
| **SmoothDriving** | `tankDrive`, `arcadeDrive`, soft start / stop, trim |
| **NonBlocking** | A route with `startMove()` + `update()`, LED keeps blinking |
| **BluetoothControl** | HC-05/HC-06 or Serial Monitor; works with "Bluetooth RC Car" style apps |
| **SpeedTest** | Ramp 0 → 255 → 0 to find your motors' minimum speed |
| **ObstacleAvoidance** | Ultrasonic sensor on a servo, picks the clearer side |
| **HardwareTestNoLibrary** | Raw PCB test without the library |
| **BitScan** | Turns on each 74HC595 output (Q0–Q7) alone to find a broken line — no library needed |

**BluetoothControl commands:** `F` `B` forward/back · `L` `R` spin in place · `G` `I` forward-left/right curves · `H` `J` backward-left/right · `S` stop · `X` brake · `0`–`9`, `q` speed 0–100 % · `+` `-` speed ±20.

---

## Using a servo with the motors

On **UNO / Nano** the standard `Servo` library uses **Timer1**, which is also the PWM timer for **D9 = M4's speed pin**. While a servo is attached, M4 speed control does not work.

The **ObstacleAvoidance** example shows the fix: attach the servo only while the motors are stopped (to scan), then detach it, put Timer1 back and call `robot.refresh()`:

```cpp
scanner.detach();
TIMSK1 &= ~_BV(OCIE1A);           // stop the Servo interrupt
robot.matchPwmFrequency();        // M4 speed works again
```

Also note: `tone()` uses Timer2, which drives **D3 = M1**. On the **Mega** these conflicts don't exist (Servo uses Timer5 first).

**Same PWM on all 4 motors (v2.1.0+):** on UNO/Nano, D5/D6 normally run at ~980 Hz and D3/D9 at ~490 Hz, so the same speed value gave different wheel speeds. `begin()` now calls `matchPwmFrequency()`, which puts all four at ~980 Hz. (It leaves a timer alone while Servo or `tone()` is using it — call it again after `Servo.detach()`.)

---

## Other connectors on the shield

| Connector | Pins | Meant for |
|---|---|---|
| P3, P4, P5, P6 (3-pin) | D2, D4, D7, A0 + 5 V + GND | Servos |
| P1, P2 (3-pin) | D8, D12 + **VIN** + GND | Extra outputs (note: VIN, not 5 V) |
| U7, U8, U9 (JST 4-pin) | A0/A1, A2/A3, A4/A5 + 5 V + GND | Ultrasonic sensors (TRIG/ECHO) |
| U3 (JST 4-pin) | SDA, SCL + 5 V + GND | I2C |
| U6 (JST 4-pin) | RX, TX + 5 V + GND | Serial / Bluetooth / ESP32-S3 |

**Things to know (from the schematic):**

- **A0** is shared by servo header P6 and ultrasonic connector U7 — use only one of them.
- On UNO R3, **SDA/SCL are the same pins as A4/A5**, so I2C (U3) and ultrasonic U9 can't be used together.
- **ESP32-S3 on U6:** the Arduino TX is 5 V; ESP32 RX pins are 3.3 V. Use a level shifter or a voltage divider.
- RX/TX (D0/D1) are also the USB serial — unplug the Bluetooth/ESP module while uploading.

---

## Troubleshooting

| Problem | Fix |
|---|---|
| Nothing moves | Did you call `robot.begin()`? Is S1 switched on and VIN/battery connected? Is the speed high enough (TT motors often need ≥ 80–100)? |
| One motor never moves | Run **MotorTest**. Check that motor's speed pin (D3/D5/D6/D9) and its L293D solder joints. |
| A wheel spins backwards | Swap its wires or `robot.setMotorInverted(n, true)`. |
| Wheels turn at different speeds | Motors are never identical. Open **MotorCommandTest**, type `af`, lower the trim of faster wheels (`3t92`), then type `c` and paste the printed lines into `setup()`. Exactly equal speed under load needs wheel encoders. |
| A motor runs one way but not the other | The library is fine if the other direction works. Run **BitScan** to see which output fails, then use a multimeter: e.g. M3 backward = `r16` → 74HC595 Q4 (pin 4) and L293D U4 pin 2 should be ~5 V. A 0 V reading means a bad solder joint / trace on that line. |
| `left()` / `right()` hardly turn | On a 4-wheel skid-steer robot soft turns are weak; use `sharpLeft()` / `sharpRight()` or `tankDrive()`. |
| Motors jerk when the board resets / uploads | The enable pins float until `begin()` runs. A 10 kΩ pull-down from each enable pin to GND fixes it in hardware. |
| M4 speed is wrong when using a servo | See [Using a servo with the motors](#using-a-servo-with-the-motors). |
| L293D gets hot | Each motor can draw at most ~600 mA from the L293D. Don't stall the motors, lower the speed, keep the battery ≤ 9 V for TT motors. The L293D drops ~1.5–2.5 V, so motors get less than the battery voltage. |
| Arduino resets when motors start | Battery too weak or empty; motors and Arduino share VIN. Use a fresh 2S Li-ion (7.4 V) pack. |
| Random behaviour with Bluetooth | Unplug the module while uploading; check the 9600 baud setting. |

---

## Board compatibility

| Board | Status | Notes |
|---|---|---|
| Arduino UNO R3 | ✅ | Primary target |
| Arduino Nano | ✅ | Same pins as UNO |
| Arduino Mega 2560 | ✅ | D3, D5, D6, D9 are PWM; no Servo/Timer1 conflict on D9 |
| Arduino Leonardo | ✅ compiles | D3, D5, D6, D9 are PWM |
| UNO R4, ESP32, others | ⚠️ | Library compiles anywhere with `analogWrite()`; 3.3 V boards need level shifting for the 5 V shield |

CI compiles every example for UNO, Nano, Mega and Leonardo on every push.

---

## Upgrading from v1.x

- Your sketches with `forward()`, `left()`, `sharpLeft()`, `moveFor()`, `setSpeed()`… keep working.
- `sharpLeft()` / `sharpRight()` now really spin the robot (the old byte values drove the wrong wheels).
- **M2 and M4 speed now actually works** (D5 and D9 were never set before). Re-tune speeds and turn times — v1.x effectively ran M2/M4 at full speed.
- `stop()` now coasts freely; use `brake()` for a quick stop.
- Custom-pin constructor is now `(data, clock, latch, en1, en2, en3, en4)`.

Full list: [CHANGELOG.md](CHANGELOG.md).

---

## Repository layout

```
BoticShieldV1/
├── src/                          Library source (BoticShieldV1.h / .cpp)
├── examples/                     11 example sketches
├── extras/
│   ├── images/                   Shield photos, schematic PNG
│   ├── schematic/                Schematic PDF (Rev 1.2)
│   └── tests/                    Host unit tests + mock Arduino core
├── .github/workflows/ci.yml      Lint, unit tests, compile all examples
├── library.properties            Arduino Library Manager metadata
├── keywords.txt                  IDE syntax highlighting
├── CHANGELOG.md · CONTRIBUTING.md · LICENSE
```

---

## Contributing

Bug reports, examples and fixes are welcome — see [CONTRIBUTING.md](CONTRIBUTING.md). Please run the unit tests ([extras/tests](extras/tests/README.md)) before opening a pull request.

## License

MIT © Raunak Choudhary — see [LICENSE](LICENSE).
