/**
 * @file    BoticShieldV1.h
 * @brief   Motor control library for the Botic Shield V1 (2x L293D + 74HC595)
 * @author  Raunak Choudhary
 * @version 2.1.0
 *
 * Two ways to use it:
 *
 *   1) Robot-level (whole car):
 *        robot.forward(); robot.sharpLeft(); robot.tankDrive(200, -120); ...
 *
 *   2) Motor-level (Adafruit Motor Shield style):
 *        BoticMotor *m1 = robot.getMotor(1);
 *        m1->setSpeed(150);
 *        m1->run(FORWARD);   // FORWARD, BACKWARD, BRAKE, RELEASE
 *
 * ── Pins (from the shield schematic, Rev 1.2) ────────────────────
 *   74HC595 SER   (data)  → D11
 *   74HC595 SRCLK (clock) → D13
 *   74HC595 RCLK  (latch) → D10
 *   M1 enable  U2 1,2EN   → D3   (PWM)
 *   M2 enable  U2 3,4EN   → D5   (PWM)
 *   M3 enable  U4 1,2EN   → D6   (PWM)
 *   M4 enable  U4 3,4EN   → D9   (PWM)
 *   → every motor has its OWN speed.
 *
 * ── 74HC595 → L293D → motor ──────────────────────────────────────
 *   Q0 → U2 1A   Q1 → U2 2A   → M1
 *   Q2 → U2 4A   Q3 → U2 3A   → M2
 *   Q4 → U4 1A   Q5 → U4 2A   → M3
 *   Q6 → U4 4A   Q7 → U4 3A   → M4
 *   (shiftOut MSBFIRST: byte bit n → Qn)
 *
 *   Forward bits: M1=bit1  M2=bit2  M3=bit5  M4=bit6
 *   Backward bits: M1=bit0 M2=bit3  M3=bit4  M4=bit7
 *
 * ── Layout ───────────────────────────────────────────────────────
 *   M1 = Front Left    M2 = Front Right
 *   M3 = Rear  Left    M4 = Rear  Right
 *   Left side = M1 + M3, right side = M2 + M4
 *
 * ── L293D states used ────────────────────────────────────────────
 *   FORWARD / BACKWARD : one input HIGH, enable = PWM speed
 *   BRAKE              : both inputs HIGH, enable fully ON (fast stop)
 *   RELEASE            : both inputs LOW,  enable OFF (true free coast)
 */

#ifndef BOTICSHIELDV1_H
#define BOTICSHIELDV1_H

#include <Arduino.h>

#define BOTICSHIELDV1_VERSION "2.1.0"

// ── Motor commands (same values as the Adafruit motor libraries) ──
#define BOTIC_CMD_FORWARD   1
#define BOTIC_CMD_BACKWARD  2
#define BOTIC_CMD_BRAKE     3
#define BOTIC_CMD_RELEASE   4

#ifndef FORWARD
#define FORWARD   BOTIC_CMD_FORWARD
#endif
#ifndef BACKWARD
#define BACKWARD  BOTIC_CMD_BACKWARD
#endif
#ifndef BRAKE
#define BRAKE     BOTIC_CMD_BRAKE
#endif
#ifndef RELEASE
#define RELEASE   BOTIC_CMD_RELEASE
#endif

// ── Motor numbers ─────────────────────────────────────────────────
#define BOTIC_NUM_MOTORS    4
#define BOTIC_FRONT_LEFT    1
#define BOTIC_FRONT_RIGHT   2
#define BOTIC_REAR_LEFT     3
#define BOTIC_REAR_RIGHT    4

// ── Raw shift-register patterns (default wiring, nothing inverted)
#define BOTIC_FORWARD        0b01100110   // 0x66  all forward
#define BOTIC_BACKWARD       0b10011001   // 0x99  all backward
#define BOTIC_LEFT           0b01000100   // 0x44  right side forward
#define BOTIC_RIGHT          0b00100010   // 0x22  left side forward
#define BOTIC_STOP           0b00000000   // 0x00  all off
#define BOTIC_SHARP_LEFT     0b01010101   // 0x55  left back, right forward
#define BOTIC_SHARP_RIGHT    0b10101010   // 0xAA  left forward, right back
#define BOTIC_BRAKE          0b11111111   // 0xFF  all braked
#define BOTIC_LEFT_FORWARD   BOTIC_RIGHT  // only left side forward
#define BOTIC_RIGHT_FORWARD  BOTIC_LEFT   // only right side forward

class BoticShieldV1;

// ════════════════════════════════════════════════════════════════
//  BoticMotor – one DC motor (Adafruit_DCMotor style)
// ════════════════════════════════════════════════════════════════
class BoticMotor {
  public:
    BoticMotor();

    /** @brief FORWARD, BACKWARD, BRAKE or RELEASE. */
    void run(uint8_t cmd);

    /** @brief Speed 0–255 for this motor only. */
    void setSpeed(uint8_t speed);
    uint8_t getSpeed() const { return _speed; }

    /**
     * @brief Signed speed: -255…255. Negative = backward, 0 = release.
     *        Sets speed and direction in one call.
     */
    void setVelocity(int velocity);

    /**
     * @brief Calibration so the robot drives straight.
     * @param percent 0–100 (default 100). PWM = speed × percent / 100.
     */
    void setTrim(uint8_t percent);
    uint8_t getTrim() const { return _trim; }

    /** @brief Last command (FORWARD/BACKWARD/BRAKE/RELEASE). */
    uint8_t getCommand() const { return _cmd; }

    /** @brief Flip this motor's direction (if it is wired backwards). */
    void setInverted(bool inverted);
    bool isInverted() const { return _inverted; }

    uint8_t getNumber() const { return _num; }      // 1–4
    uint8_t getEnablePin() const { return _enPin; }

  private:
    friend class BoticShieldV1;
    BoticShieldV1 *_shield;
    uint8_t _num;
    uint8_t _fwdBit;
    uint8_t _bwdBit;
    uint8_t _enPin;
    uint8_t _speed;
    uint8_t _trim;
    bool    _inverted;
    uint8_t _cmd;
    int16_t _appliedPwm;   // -1 = never written

    uint8_t _targetPwm() const;
};

// ════════════════════════════════════════════════════════════════
//  BoticShieldV1 – the shield
// ════════════════════════════════════════════════════════════════
class BoticShieldV1 {
  public:
    /**
     * @param dataPin  74HC595 SER   (default D11)
     * @param clockPin 74HC595 SRCLK (default D13)
     * @param latchPin 74HC595 RCLK  (default D10)
     * @param en1Pin   M1 enable, PWM (default D3)
     * @param en2Pin   M2 enable, PWM (default D5)
     * @param en3Pin   M3 enable, PWM (default D6)
     * @param en4Pin   M4 enable, PWM (default D9)
     */
    BoticShieldV1(uint8_t dataPin  = 11,
                  uint8_t clockPin = 13,
                  uint8_t latchPin = 10,
                  uint8_t en1Pin   = 3,
                  uint8_t en2Pin   = 5,
                  uint8_t en3Pin   = 6,
                  uint8_t en4Pin   = 9);

    /** @brief Call once in setup(). All motors start released. */
    void begin(uint8_t speed = 200);

    // ── Motor-level access (Adafruit style) ─────────────────────
    /** @brief Motor 1–4, or NULL for an invalid number. */
    BoticMotor *getMotor(uint8_t num);

    /** @brief Set all four motor commands in one update. */
    void runAll(uint8_t m1Cmd, uint8_t m2Cmd, uint8_t m3Cmd, uint8_t m4Cmd);

    /** @brief Left side (M1, M3) and right side (M2, M4) commands. */
    void drive(uint8_t leftCmd, uint8_t rightCmd);

    // ── Speed ───────────────────────────────────────────────────
    /** @brief Same speed (0–255) for all four motors. */
    void setSpeed(uint8_t speed);
    /** @brief Last value given to setSpeed(). */
    uint8_t getSpeed() const { return _speed; }

    /** @brief Speed of one motor (1–4). */
    void setMotorSpeed(uint8_t num, uint8_t speed);
    uint8_t getMotorSpeed(uint8_t num) const;

    /** @brief Left side speed (M1, M3) and right side speed (M2, M4). */
    void setSideSpeed(uint8_t leftSpeed, uint8_t rightSpeed);

    /** @brief Trim 0–100 % for one motor (to drive straight). */
    void setMotorTrim(uint8_t num, uint8_t percent);

    // ── Smooth driving with signed speeds ───────────────────────
    /**
     * @brief Tank / differential drive.
     * @param left  -255…255 for left side  (negative = backward)
     * @param right -255…255 for right side
     */
    void tankDrive(int left, int right);

    /**
     * @brief Joystick-style drive.
     * @param throttle -255…255 (forward / backward)
     * @param turn     -255…255 (negative = left, positive = right)
     */
    void arcadeDrive(int throttle, int turn);

    // ── Robot-level motion (uses each motor's current speed) ───
    void forward();
    void backward();
    void left();          // soft left: right side forward, left side free
    void right();         // soft right: left side forward, right side free
    void sharpLeft();     // tank turn: left side back, right side forward
    void sharpRight();    // tank turn: left side forward, right side back
    void stop();          // release all (coast)
    void brake();         // fast brake all
    void leftForward();   // only left side forward
    void rightForward();  // only right side forward

    /**
     * @brief Run a motion by letter (no timer).
     *  F forward, B backward, L left, R right,
     *  S sharp left, T sharp right, X brake, anything else = stop.
     */
    void move(char direction);

    /** @brief Blocking: move, wait ms, then stop. */
    void moveFor(char direction, unsigned long ms);

    /**
     * @brief Non-blocking timed move. Call update() every loop().
     *        Any other motion command cancels the timer.
     */
    void startMove(char direction, unsigned long ms);
    /** @brief Call often in loop(). Returns true while a timed move runs. */
    bool update();
    bool isMoving() const { return _timerActive; }

    // ── Configuration ───────────────────────────────────────────
    /** @brief Flip motor num (1–4) if it spins the wrong way. */
    void setMotorInverted(uint8_t num, bool inverted);

    /**
     * @brief Advanced: custom wiring for one motor.
     * @param num         motor 1–4
     * @param forwardBit  74HC595 bit (0–7) that drives it forward
     * @param backwardBit 74HC595 bit (0–7) that drives it backward
     * @param enablePin   Arduino PWM pin on that motor's L293D enable
     */
    void configureMotor(uint8_t num, uint8_t forwardBit,
                        uint8_t backwardBit, uint8_t enablePin);

    // ── Raw access ──────────────────────────────────────────────
    /** @brief Write a raw byte to the 74HC595 (enables follow it). */
    void sendRaw(uint8_t data);
    /** @brief Byte currently on the 74HC595 outputs. */
    uint8_t getRaw() const { return _state; }

    /**
     * @brief Re-send the shift register byte and re-write all 4 enable pins.
     *        Use it after another library touched the PWM timers
     *        (e.g. after Servo.detach(), see the ObstacleAvoidance example).
     */
    void refresh();

    /**
     * @brief UNO / Nano only: run all 4 enable pins at the same PWM
     *        frequency (~980 Hz). By default D5/D6 run at ~980 Hz and
     *        D3/D9 at ~490 Hz, which makes motors at the same speed value
     *        turn at slightly different speeds. Called by begin().
     *        Call it again after Servo.detach() / noTone().
     */
    void matchPwmFrequency();

  private:
    friend class BoticMotor;

    uint8_t _data, _clock, _latch;
    uint8_t _speed;
    uint8_t _state;
    bool    _begun;

    BoticMotor _motors[BOTIC_NUM_MOTORS];

    bool          _timerActive;
    unsigned long _timerStart;
    unsigned long _timerDuration;

    void _setMotorBits(BoticMotor &m, uint8_t cmd);
    void _setAll(uint8_t c1, uint8_t c2, uint8_t c3, uint8_t c4);
    void _commit();
    void _writeEnable(BoticMotor &m);
    void _shift();
    void _setSigned(BoticMotor &m, int v);
};

#endif // BOTICSHIELDV1_H
