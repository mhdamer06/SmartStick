/*
  ============================================================
   SMART ASSISTIVE WALKING STICK - main sketch (the full program)
  ============================================================
   Board : Arduino Uno          Serial Monitor : 9600 baud
   Pins  : see the pin table in README.md
   Parts : see the parts list in README.md. Powered by a 9 V alkaline
           battery on VIN (the Uno regulator makes the 5 V for the rails), and the
           voltage sensor on A2 for the low-battery warning (currently disabled).

  What it does
  ------------
  - Obstacles -> vibration (both motors, switched together from D5: see MOTORS in SETTINGS).
      The CLOSER the obstacle, the FASTER the pulses and the STRONGER the
      vibration. Very close (35 cm or less) = continuous vibration.
        ground     (lower ultrasonic, within 80 cm) = single pulses
                                                       buzz . buzz . buzz
        head level (upper ultrasonic, within 120 cm) = double pulses
                                                       buzz-buzz .. buzz-buzz
        When both see something, you feel the more urgent one.
        A warning keeps going for 0.5 s after a sensor loses the obstacle, so
        one or two missed echoes do not stop the vibration (LOST_HOLD_MS).
  - IR sensor at the tip (step or kerb) -> continuous vibration and a
    short chirp every second.
  - Water at the tip -> 3 quick beeps, repeated every 3 s while wet.
  - Touch pad on the handle
      tap       -> torch (LED) on / off: 1 high beep = on, 2 low beeps = off
                   (it switches about 0.5 s after the tap: the stick first waits
                   to see whether more taps follow)
      3 quick taps -> stick OFF (standby): 1 long low beep. Nothing runs and
                   nothing warns until 3 quick taps switch it ON again (2 beeps).
                   Standby is not a power cut: the board still uses current.
      2 taps    -> nothing (so 1 and 3 are never mixed up)
      hold 2 s -> sound on / silent (a short buzz at 2 s: let go then)
                    silent = every beep becomes a vibration pulse
       hold 5 s -> SOS alarm
       during a fall warning or an alarm: a NEW touch held 1 s cancels it
   - Tilt module (fall detection): stick lying down for 2 s ->
       10 s warning (beeps + vibration). Pick the stick up or hold the touch
       pad 1 s to stop it. Otherwise: loud alarm + flashing LED until cancelled.
   - LDR on the lid: the torch also turns on by itself in the dark and off in
     daylight. A tap still switches it until the light next changes.
   - Cancel button (latching): each press cancels a fall warning or an alarm,
     like the 1 s touch, and silences a beep in progress.
   - Low battery (voltage sensor on A2): 1 long low beep every minute once the
     9 V battery gets weak, 3 long beeps every 20 s when it must be changed now
     (vibration pulses instead in silent mode).
  - The stick beeps twice when it is ready.

  Calibrate first: watch the Serial Monitor (9600 baud) and note the raw LDR (A1),
  water (A0) and tilt (D3) values in light/dark, dry/wet and upright/flat.
  Then set the LDR_*, WATER_THRESHOLD and TILT_FALLEN_LEVEL constants in SETTINGS below.

  ============================================================
*/

// ======================= SETTINGS =========================
// ---- from the calibration sketch (command p) ----
const int   LDR_DARK_ON       = 300;      // torch turns ON below this (LDR only)
const int   LDR_DARK_OFF      = 400;      // torch turns OFF above this (LDR only)
const int   WATER_THRESHOLD   = 300;      // A0 reading that counts as wet
const int   TILT_FALLEN_LEVEL = HIGH;     // D3 level when the stick lies flat

// ---- parts fitted: true = wired, false = not wired yet ----
// An input with nothing connected "floats" and reads random values, which
// sets off false alarms. A part set to false is not read at all.
const bool USE_ULTRASONIC_UP = true;    // upper HC-SR04, head level (D7 / D8)
const bool USE_ULTRASONIC_LOW = true;   // lower ultrasonic, ground (D10 / D11)
const bool USE_IR             = true;   // IR obstacle module HW-201 (D12)
const bool USE_WATER          = true;   // water sensor (S -> A0, + -> A3)
const bool USE_TOUCH          = true;   // TTP223 touch pad (D4)
const bool USE_TILT           = true;   // tilt module (D3) -> fall alarm
//   Testing on the desk with the tilt module lying flat? The fall warning
//   starts after 2 s: hold the touch pad 1 s to cancel it, and it then stays
//   quiet until the stick has been upright again.
const bool USE_LDR            = true;   // LDR + 10k (R3) on A1 -> automatic torch
const bool USE_BUTTON         = true;   // latching cancel button on D2 (pin 2 COM1 -> D2, pin 3 NO1 -> GND)
const bool USE_BATTERY        = false; // voltage sensor on A2 -> low-battery warning
//   Commented out for now: the two battery lines in loop() are commented too.
//   To bring it back, set this to true and uncomment updateBattery / warnBattery.

// ---- low-battery warning (voltage sensor: pack + -> VCC screw, S -> A2, - -> GND) ----
// A 9 V alkaline battery on VIN: the Uno regulator needs about 6.5 V to hold
// a steady 5 V, and a fresh battery reads about 9.3-9.6 V.
// (Earlier 4 x AA through two 1N4007 diodes used 5.6 and 5.2: zinc-carbon AA
// cells could not start the motors, so the stick reset.)
const float BATT_LOW_V     = 7.2;   // battery below this for 10 s: 1 long low beep every minute
const float BATT_EMPTY_V   = 6.7;   // battery below this for 10 s: 3 long beeps every 20 s
const float BATT_NONE_V    = 2.0;   // below this no pack is connected (USB power only): no warning
const float BATT_DIVIDER   = 5.0;   // the module's 30k + 7.5k resistors divide by 5

// ---- obstacle warning: faster AND stronger as it gets closer ----
const int   UP_ALERT_CM    = 120;    // head level: start warning at this distance
const int   LOW_ALERT_CM   = 80;     // ground:     start warning at this distance
const int   VERY_CLOSE_CM = 35;      // continuous vibration at or below this
const unsigned int GAP_FAR_MS = 900;     // pause between pulses at the warning distance
const unsigned int GAP_NEAR_MS = 80;     // pause between pulses just before "very close"
const unsigned int PULSE_MS    = 90;     // length of one buzz
const byte VIB_MIN         = 140;    // strength at the warning distance (0-255). Raise it if the
                                     //   motor does not start on the first, weakest pulses.
const byte VIB_MAX         = 255;    // strength when very close
const unsigned long LOST_HOLD_MS = 500; // keep a warning this long after the obstacle disappears:
                                          //   a sensor can lose the echo for a moment (object at an
                                          //   angle, soft, or just off to the side). Also used for the IR.

// ---- vibration motor wiring ----
//   MOTORS_ON_D5      : both motors in parallel on transistor Q1, switched together by D5
//                       (the current wiring; also right for a single motor on D5). Every
//                       warning goes to them: head level = double pulses, ground = single.
//   MOTORS_ON_D6      : the same, with the driver on D6
//   HEAD_D5_GROUND_D6 : motor 1 (head) on D5, motor 2 (ground) on D6, each with its own driver
enum MotorWiring : byte { MOTORS_ON_D5, MOTORS_ON_D6, HEAD_D5_GROUND_D6 };
const MotorWiring MOTORS = MOTORS_ON_D5;

// ---- other settings ----
const bool PASSIVE_BUZZER = false; // true if the buzzer only clicks (needs tone())
const int   LED_BRIGHTNESS = 60;     // torch brightness in %
const unsigned long TILT_SETTLE_MS = 300;     // tilt reading must hold this long (ball switches chatter)
const unsigned long FALL_CONFIRM_MS = 2000;   // lying flat this long = fall
const unsigned long FALL_GRACE_MS   = 10000; // warning time before the full alarm
const unsigned long MODE_HOLD_MS    = 2000;   // touch hold: sound on / silent
const unsigned long SOS_HOLD_MS     = 5000;   // touch hold: SOS alarm
const unsigned long TOUCH_CANCEL_MS = 1000;   // touch hold during a warning / alarm: cancel it
const unsigned long TAP_GAP_MS      = 500;    // taps closer together than this form one group:
                                              //   1 tap = torch, 3 taps = stick off / on (standby)
const int   TOUCH_ACTIVE = HIGH;     // TTP223 default: OUT is HIGH while touched
const bool TOUCH_WIRE_GUARD = true; // a floating D4 (loose OUT wire) counts as "not touched"
const unsigned long TOUCH_LOOSE_WARN_MS = 2000; // wire loose this long -> 5 quick beeps (at most once a minute)
const int   IR_ACTIVE    = LOW;      // HW-201: OUT is LOW when it sees something
const int   MAX_RANGE_CM = 160;      // ultrasonic readings beyond this count as "nothing"
// The running motor disturbs the 5 V supply, and the ultrasonic sensors then
// report fake obstacles at 40-90 cm (measured on this stick: every ping while
// the motor ran; none once the motor had been off for 12 ms). So a sensor is
// only pinged after the motor has been quiet for QUIET_MS: normally in the gap
// between two vibration pulses, and while the motor runs non-stop it is paused
// for a moment at least every MAX_PING_GAP_MS.
const unsigned long PING_EVERY_MS   = 35;    // the sensors take turns, one ping every 35 ms
const unsigned long QUIET_MS        = 15;    // motor off this long before a ping
const unsigned long MAX_PING_GAP_MS = 150;   // longest wait for a ping while the motor runs
const bool DEBUG         = true;     // print readings to the Serial Monitor every 0.5 s

// ========================= PINS ===========================
const byte PIN_BUTTON    = 2;   // cancel button pin 2 (COM1), pin 3 (NO1) to GND
const byte PIN_TILT      = 3;   // tilt module DO
const byte PIN_TOUCH     = 4;   // touch sensor OUT
const byte PIN_VIB_UP    = 5;   // R1 -> Q1 base: both motors (MOTORS_ON_D5), or the head motor              PWM
const byte PIN_VIB_LOW   = 6;   // R2 -> Q2 base: both motors, or the ground motor     PWM
const byte PIN_TRIG_UP   = 7;   // upper ultrasonic Trig
const byte PIN_ECHO_UP   = 8;   // upper ultrasonic Echo
const byte PIN_LED       = 9;   // LED module S                        PWM
const byte PIN_TRIG_LOW = 10; // lower ultrasonic Trig
const byte PIN_ECHO_LOW = 11; // lower ultrasonic Echo
const byte PIN_IR        = 12; // IR module OUT
const byte PIN_BUZZER    = 13; // buzzer + (long leg)
const byte PIN_WATER     = A0; // water sensor S
const byte PIN_LDR       = A1; // LDR / R3 node
const byte PIN_BATT      = A2; // voltage sensor S (pack voltage / 5)
const byte PIN_WATER_PWR = A3; // water sensor + (powered only while reading)

const byte LED_PWM = (byte)((LED_BRIGHTNESS * 255L) / 100);
// these sensors raise Echo about 2.2 ms after the trigger: allow 3 ms for that, then the range
const unsigned long ECHO_TIMEOUT_US = 3000UL + (MAX_RANGE_CM + 10) * 58UL;

// ========================= STATE ==========================
enum Mode : byte { NORMAL, FALL_WARN, ALARM, STANDBY };   // STANDBY = switched off with 3 taps
Mode mode = NORMAL;
unsigned long modeStart = 0;
bool alarmIsSos = false;

// ultrasonic sensors: the last 3 readings, and their median (cm, 999 = nothing)
struct Sonar {
  int r[3];
  byte i;
  int cm;
};
Sonar sonUp = {{999, 999, 999}, 0, 999};
Sonar sonLow = {{999, 999, 999}, 0, 999};
bool pingUpper = true;

// other readings
bool irHit = false;
int   waterRaw = 0;
byte wetCount = 0;
bool wet = false;
int   ldrAvg = -1;
bool ldrDark = false;
bool torchOn = false;
bool soundOn = true;
bool motorIsOn = false;          // what the motor pin(s) are doing right now
unsigned long motorOffAt = 0;    // when the motor last switched off
bool holdMotorOff = false;       // keep the motor off until the next ping is done
byte vibPeak = 0;                // strongest motor drive since the last debug line
unsigned int vibOnLoops = 0, loopsSincePrint = 0;   // how much of that time the motor was on

// battery
float battV = -1;                // smoothed pack voltage in V (-1 = not read yet)
byte battLevel = 0;              // 0 = OK, 1 = low, 2 = empty (only rises, until the pack is removed)
bool battWarnDue = false;        // a warning is waiting for the buzzer to be free
unsigned long lastBattRead = 0, lastBattWarn = 0, battLowSince = 0, battEmptySince = 0;

// timers
unsigned long lastPing = 0, lastWaterRead = 0, lastWaterAlert = 0;
unsigned long lastLdrRead = 0, lastIrChirp = 0, lastDebug = 0;

// cancel button (self-locking: every steady change = one press)
bool btnPrev = false, btnRaw = false;
unsigned long btnLastChange = 0;

// touch pad
bool touchSeenReleased = false;   // a touch only counts after the pad has read "not touched" once
bool touchStuckWarned = false;
bool touchDown = false;
bool touchInAlarm = false;        // this touch began during a fall warning / alarm (it can only cancel)
byte touchStage = 0;              // 0 = tap, 1 = mode hold reached,
                                  // 2 = used up (SOS fired, alarm cancelled, or an alarm went off during it)
unsigned long touchStart = 0;
byte tapCount = 0;                // taps in the current group (decided once TAP_GAP_MS passes with no new tap)
unsigned long lastTapEnd = 0;

// touch pad wire guard (see probeTouchPin)
enum TouchProbe : byte { PROBE_FLOATING, PROBE_LOW, PROBE_HIGH, PROBE_UNSURE };
bool touchLevel = false;         // last reading of the connected pad: true = touched
bool touchWireLoose = false;     // D4 floating: OUT wire loose, or the module has no power
byte touchFloatCount = 0, touchOkCount = 0;
unsigned long lastTouchProbe = 0, touchLooseSince = 0, lastLooseWarn = 0;
bool looseWarnedOnce = false;

// fall detection
bool fallArmed = true, fallTiming = false;
unsigned long fallSince = 0;
bool tiltRaw = false, tiltSteady = false;      // tilt pin: latest reading, and after settling
unsigned long tiltRawSince = 0;

// obstacle vibration rhythm (one per vibration channel)
//   step 0 = pause between pulses, 1 = first buzz, 2 = short break, 3 = second buzz
struct Rhythm {
  byte step;
  unsigned long t;
};
Rhythm rhMain = {0, 0};   // the one vibration channel (MOTORS_ON_D5, MOTORS_ON_D6)
Rhythm rhUp   = {0, 0};   // head channel   (HEAD_D5_GROUND_D6)
Rhythm rhLow = {0, 0};    // ground channel (HEAD_D5_GROUND_D6)

// short hold after an obstacle disappears (see LOST_HOLD_MS)
struct Hold {
  byte urg;              // last urgency seen (0 = none)
  unsigned long seen;    // when it was last seen
  bool active;           // true while the hold is keeping a warning going
};
Hold holdUp = {0, 0, false};
Hold holdLow = {0, 0, false};
unsigned long irSeenAt = 0;
bool irHeld = false;     // irHit, kept on for LOST_HOLD_MS after the IR stops seeing something

// non-blocking pulse trains (beeps / vibration feedback)
struct Pulser {
  byte left;
  unsigned int onMs, offMs;
  bool on;
  unsigned long t;
};
Pulser beeper = {0, 0, 0, false, 0};
Pulser vibe   = {0, 0, 0, false, 0};
unsigned int beepFreq = 2400;

// ======================== HELPERS =========================
void startPulser(Pulser &p, byte n, unsigned int onMs, unsigned int offMs, unsigned long now) {
  p.left = n; p.onMs = onMs; p.offMs = offMs; p.on = true; p.t = now;
}

// returns true while the output should be on
bool runPulser(Pulser &p, unsigned long now) {
  if (p.left == 0) return false;
  if (p.on) {
    if (now - p.t >= p.onMs) {
      p.on = false; p.t = now;
      if (--p.left == 0) return false;
    }
  } else if (now - p.t >= p.offMs) {
    p.on = true; p.t = now;
  }
  return p.on;
}

void buzzerWrite(bool on, unsigned int freq) {
  static bool lastOn = false;
  static unsigned int lastF = 0;
  if (on == lastOn && (!on || !PASSIVE_BUZZER || freq == lastF)) return;
  lastOn = on; lastF = freq;
  if (PASSIVE_BUZZER) {
    if (on) tone(PIN_BUZZER, freq); else noTone(PIN_BUZZER);
  } else {
    digitalWrite(PIN_BUZZER, on ? HIGH : LOW);
  }
}

// head = head-level channel, ground = ground channel (0-255 each).
// With one vibration channel, its pin gets the stronger of the two.
void setMotors(byte head, byte ground) {
  if (holdMotorOff) { head = 0; ground = 0; }     // a ping is waiting for quiet
  byte both = head > ground ? head : ground;
  if (both > vibPeak) vibPeak = both;
  if (both) vibOnLoops++;
  loopsSincePrint++;
  if (motorIsOn && !both) motorOffAt = millis();
  motorIsOn = both > 0;
  if (MOTORS == MOTORS_ON_D5) {
    analogWrite(PIN_VIB_UP, both);
    analogWrite(PIN_VIB_LOW, 0);
  } else if (MOTORS == MOTORS_ON_D6) {
    analogWrite(PIN_VIB_UP, 0);
    analogWrite(PIN_VIB_LOW, both);
  } else {
    analogWrite(PIN_VIB_UP, head);
    analogWrite(PIN_VIB_LOW, ground);
  }
}

// beeps when sound is on, vibration pulses when silent
void notify(byte n, unsigned int onMs, unsigned int offMs, unsigned int freq, unsigned long now) {
  if (soundOn) { beepFreq = freq; startPulser(beeper, n, onMs, offMs, now); }
  else         { startPulser(vibe, n, onMs < 150 ? 150 : onMs, offMs < 150 ? 150 : offMs, now); }
}

// ===================== ULTRASONIC =========================
int readCm(byte trig, byte echo) {
  digitalWrite(trig, LOW); delayMicroseconds(2);
  digitalWrite(trig, HIGH); delayMicroseconds(10);
  digitalWrite(trig, LOW);
  unsigned long us = pulseIn(echo, HIGH, ECHO_TIMEOUT_US);
  if (us == 0) return 999;                    // no echo: nothing in range
  int cm = us / 58;
  return cm > MAX_RANGE_CM ? 999 : cm;
}

int median3(int a, int b, int c) {
    int lo = min(a, b), hi = max(a, b);
    return max(lo, min(hi, c));
}

// the median of the last 3 readings: one odd echo (or one missed echo)
// does not start or stop a warning on its own
void addReading(Sonar &s, int cm) {
  s.r[s.i] = cm;
  s.i = (s.i + 1) % 3;
  s.cm = median3(s.r[0], s.r[1], s.r[2]);
}

// One sensor at a time, so they never hear each other, and only while the
// motor is quiet (see QUIET_MS in SETTINGS).
void readUltrasonics(unsigned long now) {
  if (now - lastPing < PING_EVERY_MS) return;
  if (motorIsOn) {                           // wait for a gap between pulses, or make one
    if (now - lastPing >= MAX_PING_GAP_MS) holdMotorOff = true;
    return;
  }
  if (now - motorOffAt < QUIET_MS) return;   // the supply is still settling
  if (pingUpper) addReading(sonUp, USE_ULTRASONIC_UP ? readCm(PIN_TRIG_UP, PIN_ECHO_UP) : 999);
  else           addReading(sonLow, USE_ULTRASONIC_LOW ? readCm(PIN_TRIG_LOW, PIN_ECHO_LOW) : 999);
  pingUpper = !pingUpper;
  lastPing = millis();
  holdMotorOff = false;
}

// how urgent an obstacle is: 0 = none, 1 = at the warning distance,
// 254 = just outside "very close", 255 = very close. Each sensor is
// measured against its own warning distance, so the two can be compared.
byte urgency(int cm, int alertCm) {
  if (cm >= alertCm) return 0;
  if (cm <= VERY_CLOSE_CM) return 255;
  return (byte)map(cm, VERY_CLOSE_CM, alertCm, 254, 1);
}

// Keeps the last warning going for LOST_HOLD_MS after the obstacle disappears,
// so one or two lost echoes do not stop the vibration. The warning still ends
// half a second after the obstacle is really gone.
byte holdUrgency(Hold &h, byte urg, unsigned long now) {
  h.active = false;
  if (urg) { h.urg = urg; h.seen = now; return urg; }
  if (h.urg && now - h.seen < LOST_HOLD_MS) { h.active = true; return h.urg; }
  h.urg = 0;
  return 0;
}

// Vibration for one channel, right now. The closer the obstacle (higher urg),
// the shorter the pause between pulses and the stronger each pulse:
//   at the warning distance : VIB_MIN strength, GAP_FAR_MS pause
//   just before very close : VIB_MAX strength, GAP_NEAR_MS pause
//   very close              : VIB_MAX, continuous
// The pause is worked out again at every step, so the rhythm speeds up
// smoothly while you walk toward the obstacle.
byte rhythm(Rhythm &r, byte urg, bool doublePulse, unsigned long now) {
  if (urg == 0) {                            // nothing: be ready to buzz at once
    r.step = 0; r.t = now - 60000UL;
    return 0;
  }
  if (urg == 255) {                          // very close: continuous
    r.step = 0; r.t = now;
    return VIB_MAX;
  }
  unsigned long gap = (unsigned long)map(urg, 1, 254, GAP_FAR_MS, GAP_NEAR_MS);
  byte strength = (byte)map(urg, 1, 254, VIB_MIN, VIB_MAX);
  unsigned long dt = now - r.t;
  switch (r.step) {
    case 0: if (dt >= gap)      { r.step = 1; r.t = now; } break;
    case 1: if (dt >= PULSE_MS) { r.step = doublePulse ? 2 : 0; r.t = now; } break;
    case 2: if (dt >= PULSE_MS) { r.step = 3; r.t = now; } break;
    default: if (dt >= PULSE_MS) { r.step = 0; r.t = now; } break;
  }
  return (r.step == 1 || r.step == 3) ? strength : 0;
}

// ======================= MODES ============================
bool inAlarm() { return mode == FALL_WARN || mode == ALARM; }         // fall warning or an alarm

const char *modeName() {
  if (mode == FALL_WARN) return "FALL WARNING";
  if (mode == ALARM) return alarmIsSos ? "SOS ALARM" : "FALL ALARM";
  if (mode == STANDBY) return "STANDBY (off)";
  return "NORMAL";
}

void enterMode(Mode m, unsigned long now) {
  mode = m;
  modeStart = now;
  beeper.left = 0;
  vibe.left = 0;
  fallTiming = false;
  buzzerWrite(false, 0);
  setMotors(0, 0);
  Serial.print(F(">> "));
  Serial.println(modeName());
}

// ====================== BUTTON ============================
// Self-locking button: every full press flips the switch, so a steady change
// of the pin counts as one press. A press that does not lock flips it twice
// (down, then back up) within a moment: the second change is part of the same
// press, so changes closer together than BTN_SAME_PRESS_MS count once.
const unsigned long BTN_SAME_PRESS_MS = 600;
unsigned long btnLastEvent = 0;

bool buttonPressedEvent(unsigned long now) {
  if (!USE_BUTTON) return false;
  bool level = digitalRead(PIN_BUTTON) == LOW;
  if (level != btnRaw) { btnRaw = level; btnLastChange = now; }
  if (level != btnPrev && now - btnLastChange >= 30) {
    btnPrev = level;
    if (btnLastEvent && now - btnLastEvent < BTN_SAME_PRESS_MS) return false;
    btnLastEvent = now;
    return true;
  }
  return false;
}

// ================= WATER AND LIGHT ========================
void updateWater(unsigned long now) {
  if (!USE_WATER) { wet = false; return; }
  if (now - lastWaterRead < 1000) return;
  lastWaterRead = now;
  digitalWrite(PIN_WATER_PWR, HIGH);         // power only while reading: stops the traces corroding
  delay(10);
  waterRaw = analogRead(PIN_WATER);
  digitalWrite(PIN_WATER_PWR, LOW);

    if (waterRaw > WATER_THRESHOLD) { if (wetCount < 2) wetCount++; }
    else wetCount = 0;
    bool nowWet = wetCount >= 2;               // two readings in a row

    if (nowWet && mode == NORMAL && (!wet || now - lastWaterAlert >= 3000)) {
      lastWaterAlert = now;
      notify(3, 100, 100, 3000, now);
    }
    if (nowWet && !wet) Serial.println(F(">> water at the tip"));
    if (!nowWet && wet) Serial.println(F(">> tip dry again"));
    wet = nowWet;
}

// LDR fitted: the torch follows the light, switching only when it changes
// between dark and light, so a tap still overrides it until the next change.
void updateLight(unsigned long now) {
  if (!USE_LDR) return;
  if (now - lastLdrRead < 200) return;
  lastLdrRead = now;
  int v = analogRead(PIN_LDR);
  ldrAvg = (ldrAvg < 0) ? v : (ldrAvg * 3 + v) / 4;
  bool dark = ldrDark ? (ldrAvg <= LDR_DARK_OFF) : (ldrAvg < LDR_DARK_ON);
  if (dark != ldrDark) {
    ldrDark = dark;
    torchOn = dark;
        Serial.println(dark ? F(">> dark: torch on") : F(">> light: torch off"));
    }
}

// ======================= BATTERY ==========================
// analogRead compares A2 with the Uno's own 5 V. On batteries that "5 V" is
// the rail, which falls as the cells run down, so A2 alone would read HIGHER
// as the pack empties. The rail is therefore measured first against the chip's
// internal 1.1 V reference, and the A2 reading is scaled by it.
long readVccMv() {
  ADMUX = _BV(REFS0) | _BV(MUX3) | _BV(MUX2) | _BV(MUX1);   // reference AVcc, input = 1.1 V bandgap
  delay(2);                                                  // let the bandgap input settle
  ADCSRA |= _BV(ADSC); while (ADCSRA & _BV(ADSC));           // the first reading is thrown away
  long sum = 0;
  for (byte i = 0; i < 4; i++) { ADCSRA |= _BV(ADSC); while (ADCSRA & _BV(ADSC)); sum += ADC; }
  return sum ? (1100L * 1023L * 4L) / sum : 5000;
}

void updateBattery(unsigned long now) {
  if (!USE_BATTERY) return;
  // read in a gap between vibration pulses, when the supply is steady (at least every 2 s)
  unsigned long since = now - lastBattRead;
  if (since < 500 || (motorIsOn && since < 2000)) return;
  lastBattRead = now;

    long vcc = readVccMv();
    analogRead(PIN_BATT);                                      // settle the input after the switch
    long raw = 0;
    for (byte i = 0; i < 8; i++) raw += analogRead(PIN_BATT);
    float v = raw / 8.0 * (vcc / 1000.0) / 1023.0 * BATT_DIVIDER;
    // smooth over about 4 s; a jump of more than 1 V means a pack was plugged in or removed
    battV = (battV < 0 || fabs(v - battV) > 1.0) ? v : battV * 0.875 + v * 0.125;

    if (battV < BATT_NONE_V) {                                  // no pack: running on USB
      if (battLevel) Serial.println(F(">> no battery pack (USB power)"));
      battLevel = 0; battLowSince = 0; battEmptySince = 0; battWarnDue = false;
      return;
    }
    if (battV < BATT_LOW_V)    { if (!battLowSince)   battLowSince = now; }   else battLowSince = 0;
    if (battV < BATT_EMPTY_V) { if (!battEmptySince) battEmptySince = now; } else battEmptySince = 0;
    byte lvl = (battEmptySince && now - battEmptySince >= 10000UL) ? 2
             : (battLowSince    && now - battLowSince   >= 10000UL) ? 1 : 0;
    if (lvl > battLevel) {                                      // a sag for under 10 s never counts
      battLevel = lvl;
      battWarnDue = true;
      Serial.println(lvl == 2 ? F(">> battery EMPTY: change the 9 V battery now") : F(">> battery low"));
    }
}

// low: 1 long low beep every minute; empty: 3 long beeps every 20 s
void warnBattery(unsigned long now) {
  if (battLevel == 0) return;
  unsigned long every = battLevel == 2 ? 20000UL : 60000UL;
  if (!battWarnDue && now - lastBattWarn < every) return;
  if (beeper.left || vibe.left) { battWarnDue = true; return; }   // wait for the current beeps
  battWarnDue = false;
  lastBattWarn = now;
  if (battLevel == 2) notify(3, 500, 300, 800, now);
  else                notify(1, 800, 0, 800, now);
}

void toggleTorch(unsigned long now) {
  torchOn = !torchOn;
  Serial.println(torchOn ? F(">> torch on") : F(">> torch off"));
  if (torchOn) notify(1, 120, 0, 3000, now);     // 1 high beep = on
  else         notify(2, 80, 120, 1500, now);    // 2 low beeps = off
}

// ======================= STANDBY ==========================
// 3 quick taps switch the stick off (standby) and on again. In standby no
// sensor is read and nothing warns; the touch pad only listens for the next
// 3 taps. The board itself stays powered, so it still uses some current.
void toggleStandby(unsigned long now) {
  // start from a clean slate either way: no old readings, holds or pings left over
  holdMotorOff = false;
  irHit = false; irHeld = false; irSeenAt = 0;
  for (byte i = 0; i < 3; i++) { sonUp.r[i] = 999; sonLow.r[i] = 999; }
    sonUp.cm = 999; sonLow.cm = 999;
    holdUp.urg = 0; holdLow.urg = 0;
    wetCount = 0; wet = false;
    if (mode == STANDBY) {
      enterMode(NORMAL, now);
      fallArmed = false;                           // a stick lying flat must be stood up first
      ldrAvg = -1; ldrDark = false; torchOn = false;   // the light sensor decides the torch afresh
      notify(2, 120, 120, 2400, now);              // 2 beeps = on
    } else {
      enterMode(STANDBY, now);
      torchOn = false;
      notify(1, 700, 0, 800, now);                 // 1 long low beep = off
    }
}

// A group of taps is decided once TAP_GAP_MS has passed with no new touch:
// 1 tap = torch, 3 taps = standby on / off, anything else = nothing.
void resolveTaps(unsigned long now) {
  if (tapCount == 0 || touchDown || now - lastTapEnd < TAP_GAP_MS) return;
  byte n = tapCount;
  tapCount = 0;
  if (inAlarm()) return;
  if (n == 3) {
    toggleStandby(now);
  } else if (n == 1 && mode == NORMAL) {
    toggleTorch(now);
  } else if (n != 1) {
    Serial.print(F(">> ")); Serial.print(n); Serial.println(F(" taps: ignored (1 = torch, 3 = on/off)"));
  }
}

void driveStandbyOutputs(unsigned long now) {
  bool v = runPulser(vibe, now);                 // only the off/on signal (silent mode) and warnings
  setMotors(v ? VIB_MAX : 0, v ? VIB_MAX : 0);
  buzzerWrite(runPulser(beeper, now), beepFreq);
  analogWrite(PIN_LED, 0);
}

// ====================== TOUCH PAD =========================
// Loose-wire guard. A pin with nothing connected "floats": it can read HIGH for
// seconds at a time, which looks just like a held touch (and could start the
// SOS alarm). So D4 is tested every 10 ms:
//   pulled LOW for 3 us and let go -> a pin the TTP223 drives HIGH springs back
//   internal pull-up on for 0.5 ms -> a pin the TTP223 drives LOW stays LOW
// A pin that just stays where it was put is floating: the OUT wire is loose or
// the module has no power, and the pad counts as "not touched".
const unsigned long TOUCH_PROBE_MS = 10;

TouchProbe probeTouchPin() {
  digitalWrite(PIN_TOUCH, LOW);              // pull-up off, output level LOW
  pinMode(PIN_TOUCH, OUTPUT);
  delayMicroseconds(3);
  pinMode(PIN_TOUCH, INPUT);
  delayMicroseconds(200);
  bool highAfterPulse = digitalRead(PIN_TOUCH);
  pinMode(PIN_TOUCH, INPUT_PULLUP);
  delayMicroseconds(500);
  bool highWithPullup = digitalRead(PIN_TOUCH);
  pinMode(PIN_TOUCH, INPUT);
  if (highAfterPulse && highWithPullup)   return PROBE_HIGH;
  if (!highAfterPulse && !highWithPullup) return PROBE_LOW;
  if (!highAfterPulse && highWithPullup) return PROBE_FLOATING;
  return PROBE_UNSURE;                       // the level changed half-way through
}

// true while the pad is touched and its wire is connected
bool readTouch(unsigned long now) {
  if (!TOUCH_WIRE_GUARD) return digitalRead(PIN_TOUCH) == TOUCH_ACTIVE;
  if (now - lastTouchProbe < TOUCH_PROBE_MS) return !touchWireLoose && touchLevel;
  lastTouchProbe = now;

    TouchProbe p = probeTouchPin();
    if (p == PROBE_FLOATING) {
      // 3 in a row: a single "floating" can also be a touch starting mid-test
      touchOkCount = 0;
      if (touchFloatCount < 255) touchFloatCount++;
      if (!touchWireLoose && touchFloatCount >= 3) {
        touchWireLoose = true;
        touchLooseSince = now;
        Serial.println(F(">> touch pad wire loose (D4 not connected): touch ignored"));
      }
    } else if (p != PROBE_UNSURE) {
      touchFloatCount = 0;
      touchLevel = (p == PROBE_HIGH) == (TOUCH_ACTIVE == HIGH);
      if (touchWireLoose && ++touchOkCount >= 3) {
        touchWireLoose = false;
        Serial.println(F(">> touch pad wire connected again"));
      }
    }
    return !touchWireLoose && touchLevel;
}

// The stick has no screen, so say it out loud: 5 quick beeps (pulses when
// silent) once the wire has been loose for 2 s, then at most once a minute.
void warnTouchLoose(unsigned long now) {
  // also in standby: with the pad wire loose, 3 taps cannot switch the stick on again
  if (inAlarm() || now - touchLooseSince < TOUCH_LOOSE_WARN_MS) return;
  if (looseWarnedOnce && now - lastLooseWarn < 60000UL) return;
  looseWarnedOnce = true;
  lastLooseWarn = now;
  notify(5, 60, 60, 1000, now);
  if (!USE_BUTTON)
    Serial.println(F("!! touch pad wire loose and no cancel button: an alarm cannot be cancelled"));
}

// Returns true once, when holding the pad cancels a fall warning or alarm.
bool handleTouch(unsigned long now) {
  bool t = readTouch(now);

    // Wire loose: drop a touch in progress without doing anything, so a dropout
    // never passes for a tap or a hold.
    if (touchWireLoose) {
      touchDown = false;
      tapCount = 0;
      warnTouchLoose(now);
      return false;
    }

  // Ignore a pad that already reads "touched" at power-on (bad wiring or a
  // finger on it) so it can never start the SOS alarm by itself.
  if (!touchSeenReleased) {
    if (!t) { touchSeenReleased = true; }
    else {
      if (!touchStuckWarned && now > 3000) {
        touchStuckWarned = true;
        Serial.println(F(">> touch pad reads TOUCHED since power-on: ignored until released (check D4 wiring)"));
      }
      return false;
    }
  }

    if (t && !touchDown) {                          // finger down
      touchDown = true; touchStart = now; touchStage = 0;
      touchInAlarm = inAlarm();
    } else if (t && touchDown) {                    // finger held
      if (touchStage == 2) return false;
      unsigned long held = now - touchStart;
      // During a warning / alarm only a NEW touch counts, so a thumb that was
      // already resting on the pad when the stick fell cannot cancel it.
      if (inAlarm() && touchInAlarm) {
        if (held < TOUCH_CANCEL_MS) return false;
        touchStage = 2;
        tapCount = 0;
        return true;                                // cancel
      }
      if (inAlarm() || touchInAlarm) {              // the alarm started or ended during this touch:
        touchStage = 2;                             // ignore the rest of it
        tapCount = 0;
        return false;
      }
      if (held >= MODE_HOLD_MS) tapCount = 0;       // a hold is never part of a group of taps
      if (mode == STANDBY) {                        // switched off: only taps count, holds do nothing
       if (held >= MODE_HOLD_MS) touchStage = 2;
       return false;
      }
      if (touchStage == 0 && held >= MODE_HOLD_MS) {
        touchStage = 1;
        startPulser(vibe, 1, 150, 0, now);          // buzz: let go now for sound on / silent
      }
      if (touchStage == 1 && held >= SOS_HOLD_MS) {
        touchStage = 2;
        alarmIsSos = true;
        enterMode(ALARM, now);
      }
    } else if (!t && touchDown) {                   // finger lifted
      touchDown = false;
      if (inAlarm() || touchStage == 2 || touchInAlarm) return false;
      unsigned long held = now - touchStart;
      if (touchStage == 0 && held >= 50) {          // tap: counted, and decided by resolveTaps()
        if (tapCount < 255) tapCount++;
        lastTapEnd = now;
      } else if (touchStage == 1) {
        soundOn = !soundOn;                         // 2 s hold
        Serial.println(soundOn ? F(">> sound on") : F(">> silent mode"));
        if (soundOn) notify(2, 80, 80, 2400, now);
        else         startPulser(vibe, 1, 600, 0, now);
      }
    }
    return false;
}

// ================= FALL / ALARM LOGIC =====================
// The ball in a tilt switch rattles, so its pin flickers whenever the stick
// moves. A new level only counts once it has held for TILT_SETTLE_MS.
bool stickFallen(unsigned long now) {
  if (!USE_TILT) return false;
  bool raw = digitalRead(PIN_TILT) == TILT_FALLEN_LEVEL;
  if (raw != tiltRaw) { tiltRaw = raw; tiltRawSince = now; }
  else if (raw != tiltSteady && now - tiltRawSince >= TILT_SETTLE_MS) tiltSteady = raw;
  return tiltSteady;
}

// cancel = cancel button pressed, or the touch pad held to cancel
void updateSafety(unsigned long now, bool cancel) {
  bool fallen = stickFallen(now);
  if (!fallen) fallArmed = true;        // re-arm once the stick is upright

    switch (mode) {
      case NORMAL:
        if (fallen && fallArmed) {
          if (!fallTiming) { fallTiming = true; fallSince = now; }
          else if (now - fallSince >= FALL_CONFIRM_MS) {
            alarmIsSos = false;
            enterMode(FALL_WARN, now);
          }
        } else {
          fallTiming = false;
        }
        break;

      case FALL_WARN:
        if (!fallen) {                     // picked up again
          enterMode(NORMAL, now);
        } else if (cancel) {               // "I am fine"
          fallArmed = false;
          enterMode(NORMAL, now);
          notify(1, 300, 0, 2000, now);
        } else if (now - modeStart >= FALL_GRACE_MS) {
          enterMode(ALARM, now);
        }
        break;

      case ALARM:
        if (cancel) {
          fallArmed = false;
          enterMode(NORMAL, now);
          notify(1, 300, 0, 2000, now);
        }
        break;

        case STANDBY:                      // switched off: no fall detection
          break;
    }
}

// ======================= OUTPUTS ==========================
void driveNormalOutputs(unsigned long now, bool btn) {
  if (btn) { beeper.left = 0; vibe.left = 0; }   // the button also silences a notification

    byte uUp = holdUrgency(holdUp, urgency(sonUp.cm, UP_ALERT_CM), now);
    byte uLow = holdUrgency(holdLow, urgency(sonLow.cm, LOW_ALERT_CM), now);
    byte head, ground;
    if (MOTORS != HEAD_D5_GROUND_D6) {
      // one vibration channel: the more urgent obstacle wins,
      // head level as double pulses so it feels different from the ground
      bool headWins = uUp > uLow;
      head = 0;
      ground = headWins ? rhythm(rhMain, uUp, true, now) : rhythm(rhMain, uLow, false, now);
    } else {
      head   = rhythm(rhUp, uUp, false, now);
      ground = rhythm(rhLow, uLow, false, now);
    }
    if (irHeld) ground = VIB_MAX;                      // step / kerb right at the tip: continuous
    if (runPulser(vibe, now)) { head = VIB_MAX; ground = VIB_MAX; }   // feedback pulses win
    setMotors(head, ground);

    if (soundOn && irHeld && beeper.left == 0 && now - lastIrChirp >= 1000) {
      lastIrChirp = now;                               // short chirp for a step / kerb at the tip
      beepFreq = 3200;
      startPulser(beeper, 1, 40, 0, now);
    }
    buzzerWrite(runPulser(beeper, now), beepFreq);

    analogWrite(PIN_LED, torchOn ? LED_PWM : 0);
}

void driveAlarmOutputs(unsigned long now) {
  unsigned long t = now - modeStart;
  if (mode == FALL_WARN) {                // beep + buzz every 0.6 s
    bool on = (t % 600) < 120;
    buzzerWrite(on, 2800);
    setMotors(on ? VIB_MAX : 0, on ? VIB_MAX : 0);
    analogWrite(PIN_LED, torchOn ? LED_PWM : 0);
  } else {                                // ALARM: siren + strobe
    unsigned long ph = t % 1000;
    if (PASSIVE_BUZZER) buzzerWrite(true, 1500 + (ph / 50) * 100);   // 1.5 -> 3.4 kHz sweep
    else                buzzerWrite((ph % 500) < 250, 0);
    setMotors(0, 0);
    analogWrite(PIN_LED, (t % 300) < 150 ? 255 : 0);
  }
}

void printCm(bool used, int cm) {
  if (!used) { Serial.print(F("off")); return; }
  if (cm >= 999) Serial.print(F("---"));
  else { Serial.print(cm); Serial.print(F(" cm")); }
}

void debugPrint(unsigned long now) {
  if (!DEBUG || now - lastDebug < 500) return;
  lastDebug = now;
  if (mode == STANDBY) {                          // no sensors are read: show only the pad
    Serial.print(F("STANDBY (off): tap the pad 3 times to switch on. Touch "));
    if (!USE_TOUCH)          Serial.println(F("off"));
    else if (touchWireLoose) Serial.println(F("LOOSE"));
    else Serial.println((TOUCH_WIRE_GUARD ? touchLevel : digitalRead(PIN_TOUCH) == TOUCH_ACTIVE) ? F("TOUCHED") : F("-"));
    vibPeak = 0; vibOnLoops = 0; loopsSincePrint = 0;
    return;
  }
  Serial.print(F("Up "));     printCm(USE_ULTRASONIC_UP, sonUp.cm);
  if (holdUp.active) Serial.print(F(" held"));       // echo lost, warning kept going
  Serial.print(F(" Low ")); printCm(USE_ULTRASONIC_LOW, sonLow.cm);
  if (holdLow.active) Serial.print(F(" held"));
  Serial.print(F(" IR "));
  if (USE_IR) Serial.print(irHit ? F("HIT") : irHeld ? F("held") : F("-")); else Serial.print(F("off"));
  Serial.print(F(" Water "));
  if (USE_WATER) { Serial.print(waterRaw); if (wet) Serial.print(F(" WET")); } else Serial.print(F("off"));
  if (USE_LDR) { Serial.print(F(" LDR ")); Serial.print(ldrAvg); Serial.print(ldrDark ? F(" dark") : F(" light")); }
  if (USE_BUTTON) { Serial.print(F(" Btn ")); Serial.print(btnPrev ? F("PRESSED") : F("-")); }
  Serial.print(F(" Vib "));
  if (vibPeak) { Serial.print(vibPeak); Serial.print(F(" (")); Serial.print(loopsSincePrint ? 100UL * vibOnLoops / loopsSincePrint : 0); Serial.print(F("% on)")); }
  else Serial.print(F("-"));
  vibPeak = 0; vibOnLoops = 0; loopsSincePrint = 0;
  Serial.print(F(" Torch ")); Serial.print(torchOn ? F("on") : F("off"));
  Serial.print(F(" Touch "));
  if (!USE_TOUCH)          Serial.print(F("off"));
  else if (touchWireLoose) Serial.print(F("LOOSE"));
  else Serial.print((TOUCH_WIRE_GUARD ? touchLevel : digitalRead(PIN_TOUCH) == TOUCH_ACTIVE) ? F("TOUCHED") : F("-"));
  Serial.print(F(" Tilt "));
  if (USE_TILT) Serial.print(tiltSteady ? F("FLAT") : F("up")); else Serial.print(F("off"));
  if (USE_BATTERY) {
    Serial.print(F(" Batt "));
    if (battV < 0)                 Serial.print(F("?"));
    else if (battV < BATT_NONE_V) Serial.print(F("none"));
    else {
      Serial.print(battV, 2); Serial.print(F(" V"));
      if (battLevel == 2)      Serial.print(F(" EMPTY"));
      else if (battLevel == 1) Serial.print(F(" LOW"));
    }
  }
  Serial.print(F(" "));       Serial.print(soundOn ? F("sound") : F("silent"));
  Serial.print(F(" "));       Serial.println(modeName());
}

// ======================== SETUP ===========================
void setup() {
  pinMode(PIN_BUTTON, INPUT_PULLUP);
  pinMode(PIN_TILT, INPUT);
  pinMode(PIN_TOUCH, INPUT);
  pinMode(PIN_IR, INPUT);
  pinMode(PIN_ECHO_UP, INPUT);
  pinMode(PIN_ECHO_LOW, INPUT);

  const byte outs[] = {PIN_TRIG_UP, PIN_TRIG_LOW, PIN_VIB_UP, PIN_VIB_LOW,
                       PIN_LED, PIN_BUZZER, PIN_WATER_PWR};
  for (byte i = 0; i < sizeof(outs); i++) {
    pinMode(outs[i], OUTPUT);
    digitalWrite(outs[i], LOW);
  }

  Serial.begin(9600);
  Serial.println(F("Smart stick starting"));
  Serial.print(F("Parts switched off in SETTINGS:"));
  bool anyOff = false;
  if (!USE_ULTRASONIC_UP) { Serial.print(F(" upper-ultrasonic")); anyOff = true; }
  if (!USE_ULTRASONIC_LOW) { Serial.print(F(" lower-ultrasonic")); anyOff = true; }
  if (!USE_IR)             { Serial.print(F(" IR"));               anyOff = true; }
  if (!USE_WATER)          { Serial.print(F(" water"));            anyOff = true; }
  if (!USE_TOUCH)          { Serial.print(F(" touch"));            anyOff = true; }
  if (!USE_TILT)           { Serial.print(F(" tilt"));             anyOff = true; }
  if (!USE_LDR)            { Serial.print(F(" LDR"));              anyOff = true; }
  if (!USE_BUTTON)         { Serial.print(F(" cancel-button"));    anyOff = true; }
  if (!USE_BATTERY)        { Serial.print(F(" battery-warning")); anyOff = true; }
  Serial.println(anyOff ? F("") : F(" none"));
  if (USE_BATTERY) {
    Serial.print(F("Battery warning: low below ")); Serial.print(BATT_LOW_V, 1);
    Serial.print(F(" V, empty below ")); Serial.print(BATT_EMPTY_V, 1); Serial.println(F(" V (9 V battery on A2)"));
  }
  if (MOTORS == MOTORS_ON_D5)      Serial.println(F("Motors: on D5 (ground = single pulses, head level = double pulses)"));
  else if (MOTORS == MOTORS_ON_D6) Serial.println(F("Motors: on D6 (ground = single pulses, head level = double pulses)"));
  else                               Serial.println(F("Motors: head on D5, ground on D6"));
  Serial.println(USE_LDR ? F("Torch: automatic in the dark, tap the pad to switch")
                         : F("Torch: tap the touch pad to switch it on / off"));
  if (USE_TOUCH) Serial.println(F("On / off (standby): tap the touch pad 3 times quickly"));
  if (USE_TILT && !USE_BUTTON && !USE_TOUCH)
    Serial.println(F("!! No cancel button and no touch pad: a fall alarm can only be stopped by reset"));
  else if (!USE_BUTTON)
    Serial.println(F("Cancel a warning or alarm: hold the touch pad 1 s"));
  else
    Serial.println(F("Cancel a warning or alarm: press the cancel button, or hold the touch pad 1 s"));

    // ready: two beeps
    for (byte i = 0; i < 2; i++) {
      buzzerWrite(true, 2400); delay(120);
      buzzerWrite(false, 0);   delay(120);
    }

    // a button that is already latched at power-on does not count as a press
    btnPrev = btnRaw = digitalRead(PIN_BUTTON) == LOW;
    Serial.println(F("Ready"));
}

// ========================= LOOP ===========================
void loop() {
  unsigned long now = millis();
  bool btn = buttonPressedEvent(now);
  if (btn) Serial.println(F(">> cancel button"));

    if (mode != STANDBY) {                // switched off: no sensor is read
      readUltrasonics(now);
      irHit = USE_IR && digitalRead(PIN_IR) == IR_ACTIVE;
      if (irHit) irSeenAt = now;
      irHeld = irHit || (irSeenAt && now - irSeenAt < LOST_HOLD_MS);
      updateWater(now);
      updateLight(now);
      // updateBattery(now);              // battery check commented out for now
    }
    Mode before = mode;
    bool touchCancel = USE_TOUCH && handleTouch(now);
    if (touchCancel) Serial.println(F(">> cancelled with the touch pad"));
    if (USE_TOUCH) resolveTaps(now);      // 1 tap = torch, 3 taps = standby on / off
    updateSafety(now, btn || touchCancel);

    // a press that just cancelled an alarm must not also cancel its confirm beep
    if (mode == NORMAL) {
      // warnBattery(now);              // battery warning commented out for now
      driveNormalOutputs(now, btn && before == NORMAL);
    } else if (mode == STANDBY) {
      driveStandbyOutputs(now);
    } else {
      driveAlarmOutputs(now);
    }

    debugPrint(now);
}
