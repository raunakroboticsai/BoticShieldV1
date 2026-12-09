# 📋 Changelog

All notable changes to **BoticShieldV1** will be documented in this file.

The format follows [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),  
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

---

## [2.1.0] — 2026-12-09

### Added
- `matchPwmFrequency()` — on UNO/Nano all four enable pins now run at the same ~980 Hz
  PWM (D3/D9 were ~490 Hz, D5/D6 ~980 Hz), so the same speed value gives a much closer
  wheel speed. Called automatically by `begin()`; skips a timer while Servo/`tone()` uses it.
- Example **MotorCommandTest**: Serial Monitor commands to run, time, trim, invert and
  raw-test each motor, and print the resulting settings as code.
- Example **BitScan**: turns on one 74HC595 output at a time with all enables on, to find
  a broken output / trace / L293D channel (no library needed).

### Changed
- ObstacleAvoidance uses `matchPwmFrequency()` after `Servo.detach()`.

---

## [2.0.0] — 2026-12-05

Rebuilt against the shield schematic (Arduino Shield Arm 1, Rev 1.2).

### ⚠️ Breaking changes
- **Every motor now has its own enable pin.** The schematic wires M1 → D3, M2 → D5,
  M3 → D6, M4 → D9. Older versions only drove D3 and D6, so **M2 and M4 had a floating
  enable** and their speed was never controlled.
- Constructor is now `(data, clock, latch, en1, en2, en3, en4)`. Default pins are unchanged
  for the shield, but custom-pin users must check the new argument order.
- `stop()` / `RELEASE` now switches the enable OFF (true free coast). Before, enable
  stayed ON with both inputs LOW, which on an L293D is actually a brake.

### Added
- **Adafruit-style per-motor API**: `BoticMotor`, `getMotor(1–4)`,
  `run(FORWARD | BACKWARD | BRAKE | RELEASE)`, per-motor `setSpeed()`, `setVelocity(-255…255)`
- `tankDrive(left, right)` and `arcadeDrive(throttle, turn)` with signed speeds
- `setMotorSpeed()`, `getMotorSpeed()`, `setSideSpeed()`
- `setMotorTrim()` / `motor->setTrim()` — drive-straight calibration
- `brake()` — real brake (enable fully ON)
- `runAll()`, `drive()`, `move(char)`
- Non-blocking timed moves: `startMove()`, `update()`, `isMoving()` (millis-overflow safe)
- `setMotorInverted()` / `motor->setInverted()` — fix a reversed motor in software
- `configureMotor(n, fwdBit, bwdBit, enablePin)` — custom wiring
- `getRaw()`, `BOTICSHIELDV1_VERSION`, `BOTIC_FRONT_LEFT` … `BOTIC_REAR_RIGHT`
- Glitch-free updates: enables are turned down before direction bits change
- `refresh()` — re-write shift register and all enables (e.g. after `Servo.detach()`)
- Examples: `MotorTest`, `IndividualMotors`, `SmoothDriving`, `NonBlocking`,
  `ObstacleAvoidance` (servo + ultrasonic), `HardwareTestNoLibrary`
- Host unit tests (`extras/tests/`) and GitHub Actions CI (lint, unit tests, compile for
  Uno / Nano / Mega / Leonardo)

### Repository
- Clean Arduino library layout: `src/`, `examples/<Name>/<Name>.ino`, `extras/`
- Old upload leftovers removed (`Library/` zip copy, empty `Files`, extension-less sketches,
  schematic image inside `src/`, misplaced example `.ino` files)
- Shield photos and the schematic (PDF + PNG) moved to `extras/`

### Fixed
- **Sharp turns drove the wrong wheels.** `0x5A`/`0xA5` (v1.2) and `0x69`/`0x96` (v1.1)
  are replaced by `0x55`/`0xAA` (left side vs right side).
- `leftForward()` / `rightForward()` drove one motor backwards.
- `begin()` holds every enable LOW until the shift register is cleared.
- `sendRaw()` keeps the internal state and enables in sync.
- `keywords.txt` (multiple tabs, README text pasted inside) and `library.properties` version.
- Removed the duplicate nested `BoticShieldV1/BoticShieldV1/` folder.
- README: bit map, pin table, circuit diagram, L293D truth table and raw-byte examples
  now match the schematic.
- BluetoothControl: no speed wrap-around; smooth curves (G/I/H/J); speed keys re-apply the
  current motion; works with common Bluetooth RC car apps.

### Unchanged
- All v1.x robot functions (`forward()`, `left()`, `moveFor()`, `setSpeed()`, …) and the
  `BOTIC_*` byte constants work the same way.

---

## [1.0.0] — 2025-01-01

### 🎉 Initial Release

#### Added
- `BoticShieldV1` class with default pin constructor
- `begin(speed)` — initialise pins and set PWM speed safely
- `setSpeed(speed)` — change motor speed at runtime (0–255)
- `getSpeed()` — return current speed value
- `forward()` — all 4 motors forward
- `backward()` — all 4 motors reverse
- `left()` — pivot left (right side drives, left coasts)
- `right()` — pivot right (left side drives, right coasts)
- `stop()` — cut all motor output
- `moveFor(direction, ms)` — timed movement with automatic stop
- `sendRaw(byte)` — direct 74HC595 shift register access
- Named constants: `BOTIC_FORWARD`, `BOTIC_BACKWARD`, `BOTIC_LEFT`, `BOTIC_RIGHT`, `BOTIC_STOP`
- Example: `BasicControl` — simple timed move sequence
- Example: `BluetoothControl` — HC-05/HC-06 serial command interface
- Example: `SpeedTest` — PWM ramp 0 → 255 → 0
- Full API documentation via Doxygen-style comments in header
- `README.md` with wiring diagrams, API reference, troubleshooting
- `CONTRIBUTING.md` with PR guidelines
- `keywords.txt` for Arduino IDE syntax highlighting
- `library.properties` for Arduino Library Manager

---

## [Unreleased]

### Planned
- ESP32 / ESP8266 verified compatibility
- PlatformIO `platformio.ini` config
- GitHub Actions CI for compile check

---

*Maintained by Raunak Choudhary*
