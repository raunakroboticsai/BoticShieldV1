/**
 * @file    BoticShieldV1.cpp
 * @brief   Implementation – Botic Shield V1 motor library
 * @author  Raunak Choudhary
 * @version 2.1.0
 */

#include "BoticShieldV1.h"

static int boticClamp(int v, int lo, int hi) {
  return v < lo ? lo : (v > hi ? hi : v);
}

// ════════════════════════════════════════════════════════════════
//  BoticMotor
// ════════════════════════════════════════════════════════════════

BoticMotor::BoticMotor()
  : _shield(NULL), _num(0), _fwdBit(0), _bwdBit(0), _enPin(0),
    _speed(200), _trim(100), _inverted(false), _cmd(RELEASE),
    _appliedPwm(-1) {}

uint8_t BoticMotor::_targetPwm() const {
  switch (_cmd) {
    case FORWARD:
    case BACKWARD: return (uint8_t)(((uint16_t)_speed * _trim) / 100);
    case BRAKE:    return 255;      // enable fully ON = hard brake
    default:       return 0;        // RELEASE: enable OFF = free coast
  }
}

void BoticMotor::run(uint8_t cmd) {
  if (!_shield) return;
  _shield->_timerActive = false;          // manual control cancels timed move
  _shield->_setMotorBits(*this, cmd);
  _shield->_commit();
}

void BoticMotor::setSpeed(uint8_t speed) {
  _speed = speed;
  if (_shield) _shield->_writeEnable(*this);
}

void BoticMotor::setVelocity(int velocity) {
  if (!_shield) return;
  _shield->_timerActive = false;
  _shield->_setSigned(*this, velocity);
  _shield->_commit();
}

void BoticMotor::setTrim(uint8_t percent) {
  _trim = percent > 100 ? 100 : percent;
  if (_shield) _shield->_writeEnable(*this);
}

void BoticMotor::setInverted(bool inverted) {
  if (inverted == _inverted) return;
  _inverted = inverted;
  if (_shield) {                          // re-apply current command
    _shield->_setMotorBits(*this, _cmd);
    _shield->_commit();
  }
}

// ════════════════════════════════════════════════════════════════
//  BoticShieldV1
// ════════════════════════════════════════════════════════════════

BoticShieldV1::BoticShieldV1(uint8_t dataPin, uint8_t clockPin, uint8_t latchPin,
                             uint8_t en1Pin, uint8_t en2Pin,
                             uint8_t en3Pin, uint8_t en4Pin)
  : _data(dataPin), _clock(clockPin), _latch(latchPin),
    _speed(200), _state(0), _begun(false),
    _timerActive(false), _timerStart(0), _timerDuration(0)
{
  // Botic Shield V1 wiring (schematic Rev 1.2).
  //               motor  fwdBit bwdBit  enable
  configureMotor(BOTIC_FRONT_LEFT,  1, 0, en1Pin);   // Q1/Q0 → U2 ch1-2
  configureMotor(BOTIC_FRONT_RIGHT, 2, 3, en2Pin);   // Q2/Q3 → U2 ch3-4
  configureMotor(BOTIC_REAR_LEFT,   5, 4, en3Pin);   // Q5/Q4 → U4 ch1-2
  configureMotor(BOTIC_REAR_RIGHT,  6, 7, en4Pin);   // Q6/Q7 → U4 ch3-4
}

// ── begin ───────────────────────────────────────────────────────
void BoticShieldV1::begin(uint8_t speed) {
  // 1. All enables LOW first: L293D outputs off, nothing can move.
  for (uint8_t i = 0; i < BOTIC_NUM_MOTORS; i++) {
    pinMode(_motors[i]._enPin, OUTPUT);
    digitalWrite(_motors[i]._enPin, LOW);
    _motors[i]._appliedPwm = 0;
  }

  // 2. Shift register pins.
  pinMode(_data,  OUTPUT);
  pinMode(_clock, OUTPUT);
  pinMode(_latch, OUTPUT);
  digitalWrite(_clock, LOW);
  digitalWrite(_latch, HIGH);

  _begun = true;
  _timerActive = false;

  // 3. Same PWM frequency on every enable pin (UNO / Nano).
  matchPwmFrequency();

  // 4. Speed for every motor, all released.
  _speed = speed;
  for (uint8_t i = 0; i < BOTIC_NUM_MOTORS; i++) _motors[i]._speed = speed;
  _setAll(RELEASE, RELEASE, RELEASE, RELEASE);
  _commit();
}

// ── Motor access / configuration ────────────────────────────────
BoticMotor *BoticShieldV1::getMotor(uint8_t num) {
  if (num < 1 || num > BOTIC_NUM_MOTORS) return NULL;
  return &_motors[num - 1];
}

void BoticShieldV1::configureMotor(uint8_t num, uint8_t forwardBit,
                                   uint8_t backwardBit, uint8_t enablePin) {
  if (num < 1 || num > BOTIC_NUM_MOTORS) return;
  if (forwardBit > 7 || backwardBit > 7 || forwardBit == backwardBit) return;

  BoticMotor &m = _motors[num - 1];

  if (m._shield) {
    // Moving an existing motor: clear its old bits and switch off old enable.
    _state &= (uint8_t)~((1 << m._fwdBit) | (1 << m._bwdBit));
    if (_begun && m._enPin != enablePin) digitalWrite(m._enPin, LOW);
  }

  m._shield = this;
  m._num    = num;
  m._fwdBit = forwardBit;
  m._bwdBit = backwardBit;
  m._enPin  = enablePin;

  _setMotorBits(m, m._cmd);
  if (_begun) {
    pinMode(enablePin, OUTPUT);
    m._appliedPwm = -1;            // force rewrite
    _commit();
  }
}

void BoticShieldV1::setMotorInverted(uint8_t num, bool inverted) {
  BoticMotor *m = getMotor(num);
  if (m) m->setInverted(inverted);
}

// ── Low level ───────────────────────────────────────────────────
void BoticShieldV1::_setMotorBits(BoticMotor &m, uint8_t cmd) {
  uint8_t fwd = m._inverted ? m._bwdBit : m._fwdBit;
  uint8_t bwd = m._inverted ? m._fwdBit : m._bwdBit;
  uint8_t mask = (uint8_t)((1 << fwd) | (1 << bwd));

  _state &= (uint8_t)~mask;
  switch (cmd) {
    case FORWARD:  _state |= (uint8_t)(1 << fwd); break;
    case BACKWARD: _state |= (uint8_t)(1 << bwd); break;
    case BRAKE:    _state |= mask;                break;
    case RELEASE:
    default:       cmd = RELEASE;                 break;
  }
  m._cmd = cmd;
}

void BoticShieldV1::_setAll(uint8_t c1, uint8_t c2, uint8_t c3, uint8_t c4) {
  _setMotorBits(_motors[0], c1);
  _setMotorBits(_motors[1], c2);
  _setMotorBits(_motors[2], c3);
  _setMotorBits(_motors[3], c4);
}

void BoticShieldV1::_shift() {
  digitalWrite(_latch, LOW);
  shiftOut(_data, _clock, MSBFIRST, _state);
  digitalWrite(_latch, HIGH);
}

void BoticShieldV1::_writeEnable(BoticMotor &m) {
  if (!_begun) return;
  uint8_t pwm = m._targetPwm();
  if (m._appliedPwm == pwm) return;
  analogWrite(m._enPin, pwm);       // 0 / 255 become plain LOW / HIGH
  m._appliedPwm = pwm;
}

// Glitch-free update: enables that go DOWN are applied before the
// direction bits change, enables that go UP after.
void BoticShieldV1::_commit() {
  if (!_begun) return;
  for (uint8_t i = 0; i < BOTIC_NUM_MOTORS; i++) {
    BoticMotor &m = _motors[i];
    if (m._appliedPwm < 0 || m._targetPwm() < m._appliedPwm) _writeEnable(m);
  }
  _shift();
  for (uint8_t i = 0; i < BOTIC_NUM_MOTORS; i++) _writeEnable(_motors[i]);
}

void BoticShieldV1::_setSigned(BoticMotor &m, int v) {
  v = boticClamp(v, -255, 255);
  if (v > 0)      { m._speed = (uint8_t)v;  _setMotorBits(m, FORWARD);  }
  else if (v < 0) { m._speed = (uint8_t)-v; _setMotorBits(m, BACKWARD); }
  else            {                          _setMotorBits(m, RELEASE);  }
}

// ── Group commands ──────────────────────────────────────────────
void BoticShieldV1::runAll(uint8_t m1Cmd, uint8_t m2Cmd, uint8_t m3Cmd, uint8_t m4Cmd) {
  _timerActive = false;
  _setAll(m1Cmd, m2Cmd, m3Cmd, m4Cmd);
  _commit();
}

void BoticShieldV1::drive(uint8_t leftCmd, uint8_t rightCmd) {
  runAll(leftCmd, rightCmd, leftCmd, rightCmd);
}

// ── Speed ───────────────────────────────────────────────────────
void BoticShieldV1::setSpeed(uint8_t speed) {
  _speed = speed;
  for (uint8_t i = 0; i < BOTIC_NUM_MOTORS; i++) _motors[i].setSpeed(speed);
}

void BoticShieldV1::setMotorSpeed(uint8_t num, uint8_t speed) {
  BoticMotor *m = getMotor(num);
  if (m) m->setSpeed(speed);
}

uint8_t BoticShieldV1::getMotorSpeed(uint8_t num) const {
  if (num < 1 || num > BOTIC_NUM_MOTORS) return 0;
  return _motors[num - 1]._speed;
}

void BoticShieldV1::setSideSpeed(uint8_t leftSpeed, uint8_t rightSpeed) {
  _motors[0].setSpeed(leftSpeed);
  _motors[2].setSpeed(leftSpeed);
  _motors[1].setSpeed(rightSpeed);
  _motors[3].setSpeed(rightSpeed);
}

void BoticShieldV1::setMotorTrim(uint8_t num, uint8_t percent) {
  BoticMotor *m = getMotor(num);
  if (m) m->setTrim(percent);
}

void BoticShieldV1::tankDrive(int left, int right) {
  _timerActive = false;
  _setSigned(_motors[0], left);
  _setSigned(_motors[2], left);
  _setSigned(_motors[1], right);
  _setSigned(_motors[3], right);
  _commit();
}

void BoticShieldV1::arcadeDrive(int throttle, int turn) {
  throttle = boticClamp(throttle, -255, 255);
  turn     = boticClamp(turn,     -255, 255);
  tankDrive(boticClamp(throttle + turn, -255, 255),
            boticClamp(throttle - turn, -255, 255));
}

// ── Robot-level motion ──────────────────────────────────────────
void BoticShieldV1::forward()      { drive(FORWARD,  FORWARD);  }
void BoticShieldV1::backward()     { drive(BACKWARD, BACKWARD); }
void BoticShieldV1::left()         { drive(RELEASE,  FORWARD);  }
void BoticShieldV1::right()        { drive(FORWARD,  RELEASE);  }
void BoticShieldV1::sharpLeft()    { drive(BACKWARD, FORWARD);  }
void BoticShieldV1::sharpRight()   { drive(FORWARD,  BACKWARD); }
void BoticShieldV1::stop()         { drive(RELEASE,  RELEASE);  }
void BoticShieldV1::brake()        { drive(BRAKE,    BRAKE);    }
void BoticShieldV1::leftForward()  { drive(FORWARD,  RELEASE);  }
void BoticShieldV1::rightForward() { drive(RELEASE,  FORWARD);  }

void BoticShieldV1::move(char direction) {
  switch (direction) {
    case 'F': case 'f': forward();    break;
    case 'B': case 'b': backward();   break;
    case 'L': case 'l': left();       break;
    case 'R': case 'r': right();      break;
    case 'S': case 's': sharpLeft();  break;
    case 'T': case 't': sharpRight(); break;
    case 'X': case 'x': brake();      break;
    default:            stop();       break;
  }
}

void BoticShieldV1::moveFor(char direction, unsigned long ms) {
  move(direction);
  delay(ms);
  stop();
}

void BoticShieldV1::startMove(char direction, unsigned long ms) {
  move(direction);                // clears any old timer
  _timerStart    = millis();
  _timerDuration = ms;
  _timerActive   = true;
}

bool BoticShieldV1::update() {
  if (_timerActive && (unsigned long)(millis() - _timerStart) >= _timerDuration) {
    stop();                       // also clears _timerActive
  }
  return _timerActive;
}

// ── Raw ─────────────────────────────────────────────────────────
void BoticShieldV1::sendRaw(uint8_t data) {
  _timerActive = false;
  _state = data;
  for (uint8_t i = 0; i < BOTIC_NUM_MOTORS; i++) {
    BoticMotor &m = _motors[i];
    uint8_t fwd = m._inverted ? m._bwdBit : m._fwdBit;
    uint8_t bwd = m._inverted ? m._fwdBit : m._bwdBit;
    bool f = data & (1 << fwd);
    bool b = data & (1 << bwd);
    m._cmd = (f && b) ? BRAKE : f ? FORWARD : b ? BACKWARD : RELEASE;
  }
  _commit();
}

void BoticShieldV1::refresh() {
  for (uint8_t i = 0; i < BOTIC_NUM_MOTORS; i++) _motors[i]._appliedPwm = -1;
  _commit();
}

void BoticShieldV1::matchPwmFrequency() {
#if defined(__AVR_ATmega328P__) || defined(__AVR_ATmega328PB__) || defined(__AVR_ATmega168__)
  // Timer0 (D5, D6) runs Fast PWM, prescaler 64 → ~976 Hz (Arduino default,
  // must not change: millis() uses it). Put Timer2 (D3) and Timer1 (D9)
  // in the same mode so all four motors get identical PWM.
  // A timer whose compare interrupt is on belongs to tone() / Servo
  // right now – leave it alone.
  if (!(TIMSK2 & _BV(OCIE2A))) {
    TCCR2A = (TCCR2A & 0xF0) | _BV(WGM21) | _BV(WGM20);      // Fast PWM
    TCCR2B = (TCCR2B & ~(_BV(WGM22) | 0x07)) | _BV(CS22);    // /64
  }
  if (!(TIMSK1 & _BV(OCIE1A))) {
    TCCR1A = (TCCR1A & 0xF0) | _BV(WGM10);                   // 8-bit
    TCCR1B = (TCCR1B & ~(_BV(WGM13) | 0x07)) | _BV(WGM12)    // Fast PWM
             | _BV(CS11) | _BV(CS10);                        // /64
  }
#endif
  if (_begun) refresh();
}
