# SmartStick

**An Arduino-based smart white cane that warns visually impaired users about obstacles, steps, water, darkness and falls.**

![License: MIT](https://img.shields.io/badge/license-MIT-green)
![Board: Arduino Uno R3](https://img.shields.io/badge/board-Arduino%20Uno%20R3-00979D)
![Libraries: none](https://img.shields.io/badge/libraries-none-blue)

<p align="center">
  <img src="docs/images/hardware-3d-model.png" alt="3D model of the SmartStick showing where each part is mounted" width="320">
</p>

A normal white cane only detects what it touches, mostly below the waist. It misses obstacles at head level, gives no warning about water and cannot call for help. SmartStick adds these functions with low-cost parts and a single, dependency-free Arduino sketch.

> **Note:** SmartStick is a prototype. It is **not** a certified mobility aid and must not be used as the only means of navigation or safety.

---

## Features

- **Two-level obstacle detection** – a head-level ultrasonic sensor (up to 120 cm) and a ground-level one (up to 80 cm).
- **Distance you can feel** – two vibration motors in the handle pulse faster and stronger as an obstacle gets closer, and run continuously at 35 cm or less. Ground obstacles give single pulses, head-level obstacles give double pulses.
- **Step and kerb detection** – an IR sensor at the tip gives continuous vibration and a chirp every second.
- **Water detection** – a water sensor at the tip gives three beeps every 3 s while wet.
- **Torch** – a 1 W LED, switched by touch or automatically by an LDR in the dark.
- **Fall detection** – a tilt module starts a warning, then a loud alarm with a flashing LED, unless cancelled.
- **SOS** – hold the touch pad for 5 s to start the alarm.
- **Simple controls** – one touch pad and one cancel button, with a beep or vibration confirming every action.
- **Silent mode** – every beep becomes a vibration pulse.
- **Standby** – three quick taps switch the stick off and on.
- **No blocking code** – everything runs on `millis()` timing, so sensors, buzzer and motors work at the same time.

## How it feels

| Situation | What the user feels / hears |
|---|---|
| Clear path | Nothing |
| Ground obstacle, 80 cm → 35 cm | Single pulses: slow and weak at 80 cm (one pause of ~900 ms, PWM 140), fast and strong close up (~80 ms pause, PWM 255) |
| Head-level obstacle, 120 cm → 35 cm | Double pulses, same speed/strength scale |
| Obstacle at 35 cm or closer | Continuous vibration |
| Step or kerb at the tip | Continuous vibration + short chirp every second |
| Water at the tip | 3 quick beeps every 3 s |
| Stick lying flat for 2 s | 10 s warning (beep + buzz every 0.6 s), then siren + flashing LED |
| Touch pad held 5 s | SOS siren + flashing LED |

When both ultrasonic sensors see something, the more urgent warning wins.

---

## Hardware

### Parts list

| # | Part | Model / value | Qty | Function |
|---|---|---|---|---|
| 1 | Microcontroller | Arduino Uno R3 (ATmega328P) | 1 | Runs the sketch |
| 2 | Breadboard | Solderless | 1 | Motor driver, capacitors, LDR resistor; 5 V and GND rails |
| 3 | Ultrasonic sensor (upper) | HC-SR04 | 1 | Head-level obstacles, up to 120 cm |
| 4 | Ultrasonic sensor (lower) | HC-SR04-type (Trig/Echo) | 1 | Ground obstacles, up to 80 cm |
| 5 | IR obstacle sensor | HW-201 | 1 | Step or kerb at the tip |
| 6 | Water sensor | Water level sensor module | 1 | Puddle at the tip |
| 7 | Light sensor | LDR, 5 mm GL5528 | 1 | Automatic torch |
| 8 | LED module | 1 W LED module | 1 | Torch and alarm strobe |
| 9 | Touch sensor | TTP223 capacitive pad | 1 | Torch, sound/silent, standby, SOS, cancel |
| 10 | Cancel button | 6-pin self-locking DPDT, 7 × 7 mm | 1 | Cancels a fall warning or alarm |
| 11 | Tilt module | Ball tilt switch module | 1 | Fall detection |
| 12 | Buzzer | 5 V active buzzer | 1 | Beeps, alarms, confirmations |
| 13 | Vibration motor | Small cylinder motor, off-centre weight | 2 | Obstacle warnings in the handle |
| 14 | Transistor Q1 | 2N2222 NPN | 1 | Switches the motors' current |
| 15 | Resistor R1 | 1 kΩ | 1 | Limits transistor base current |
| 16 | Resistor R3 | 10 kΩ | 1 | LDR pull-down |
| 17 | Diode D1 | 1N4007 | 1 | Absorbs the motors' switch-off spike |
| 18 | Capacitor C1 | 470 µF, 25 V electrolytic | 1 | Keeps 5 V steady while motors run |
| 19 | Capacitor C2 | 100 µF, 16 V electrolytic | 1 | Second supply capacitor |
| 20 | Jumper wires | Male–male and male–female | ≈ 42 | All connections |
| 21 | USB cable | A to B | 1 | Programming, 5 V from a PC while testing |
| 22 | Battery | 9 V alkaline with snap connector | 1 | Portable power on `VIN` |
| 23 | Voltage sensor | 0–25 V module (divides by 5) | 1 | Battery voltage on A2 (feature currently disabled) |

<p align="center">
  <img src="docs/images/hardware-modules.png" alt="The main modules used in the stick" width="720">
</p>

### Circuit

<p align="center">
  <img src="docs/images/circuit-schematic.png" alt="Full hardware circuit of the smart stick" width="900">
</p>

A 9 V battery powers the Arduino through `VIN`; the Arduino's `5V` and `GND` pins feed the breadboard rails. Each module takes 5 V and GND from the rails and sends its signal to one Arduino pin. USB is for programming (and can power the board while testing).

### Pin assignment

| Pin | Mode | Connected to | Name in code |
|---|---|---|---|
| D2 | Input, internal pull-up | Cancel button, pin 2 (COM1) | `PIN_BUTTON` |
| D3 | Digital input | Tilt module DO | `PIN_TILT` |
| D4 | Digital input | Touch sensor OUT | `PIN_TOUCH` |
| D5 | PWM output | R1 → Q1 base (both vibration motors) | `PIN_VIB_UP` |
| D7 | Digital output | Upper ultrasonic Trig | `PIN_TRIG_UP` |
| D8 | Digital input | Upper ultrasonic Echo | `PIN_ECHO_UP` |
| D9 | PWM output | LED module S | `PIN_LED` |
| D10 | Digital output | Lower ultrasonic Trig | `PIN_TRIG_LOW` |
| D11 | Digital input | Lower ultrasonic Echo | `PIN_ECHO_LOW` |
| D12 | Digital input | IR sensor OUT (LOW when it sees something) | `PIN_IR` |
| D13 | Digital output | Buzzer + (long leg) | `PIN_BUZZER` |
| A0 | Analog input | Water sensor S | `PIN_WATER` |
| A1 | Analog input | LDR / R3 junction | `PIN_LDR` |
| A2 | Analog input | Voltage sensor S (battery ÷ 5) | `PIN_BATT` |
| A3 | Digital output | Water sensor + (powered only while reading) | `PIN_WATER_PWR` |
| VIN | Power in | 9 V battery + | – |
| 5V / GND | Power | Breadboard + / − rails | – |

D6 (`PIN_VIB_LOW`) is unused in the default wiring; it exists for the optional two-driver motor layout (see [Settings](#settings)).

### Wiring notes

- **Power:** battery red wire to `VIN`, black wire to the GND rail. `5V` to the + rail, `GND` to the − rail. Top and bottom rails are joined at the right end. C1 (470 µF) and C2 (100 µF) sit between the rails, long leg to +.
- **Ultrasonic sensors:** use the *top* rails. Noise from the LED module on the bottom rails caused false readings.
- **Water sensor:** `S` → A0, `−` → GND, `+` → **A3**. The sensor is powered only while it is read, which reduces corrosion of its traces.
- **LDR:** one leg to +5 V, the other to A1 and to R3 (10 kΩ) whose other leg goes to GND. More light = higher voltage on A1.
- **Cancel button:** pin 2 (COM1) → D2, pin 3 (NO1) → GND. No resistor needed (internal pull-up).
- **Tilt module:** `DO` is HIGH when the stick lies flat.
- **Touch pad:** `OUT` is HIGH while touched.

### Motor driver

<p align="center">
  <img src="docs/images/motor-driver.png" alt="Motor driver: D5 switches both motors through R1 and Q1" width="720">
</p>

An Arduino pin cannot supply the motors' current, so D5 drives a 2N2222 through R1 (1 kΩ):

- D5 HIGH → about 4 mA into the base → Q1 switches on and sinks about 160 mA from both motors (wired in parallel).
- PWM on D5 sets the vibration strength.
- D1 (1N4007, anode to collector, stripe to +5 V) absorbs the spike when the motors stop.
- With C1 and C2 the supply stays at about 5.2 V while the motors run (4.2 V without them).

---

## Firmware

A single sketch, [`firmware/SmartStick/SmartStick.ino`](firmware/SmartStick/SmartStick.ino) – 993 lines, **no external libraries**. It compiles to about 9,940 bytes of flash (30 %) and 417 bytes of RAM (20 %) on an Uno.

### Build and upload

1. Install the [Arduino IDE](https://www.arduino.cc/en/software) (or `arduino-cli`).
2. Open `firmware/SmartStick/SmartStick.ino`.
3. Select **Board: Arduino Uno** and your serial port.
4. Upload, then open the Serial Monitor at **9600 baud**.

With `arduino-cli`:

```bash
arduino-cli compile --fqbn arduino:avr:uno firmware/SmartStick
arduino-cli upload  --fqbn arduino:avr:uno -p <PORT> firmware/SmartStick
```

### Controls

| Action | Result |
|---|---|
| 1 tap | Torch on (one high beep) / off (two low beeps). Acts about 0.5 s after the tap, because the stick waits to see whether more taps follow |
| 2 taps | Nothing (so 1 and 3 are never mixed up) |
| 3 quick taps | Standby on/off – one long low beep when switching off, two beeps when switching on |
| Hold 2 s, then let go | Sound ⇄ silent mode (a short buzz at 2 s tells you when to let go) |
| Hold 5 s | SOS alarm |
| New touch held 1 s during a warning/alarm | Cancels it |
| Cancel button | Cancels a fall warning or alarm and silences a beep in progress |

On start-up the stick beeps twice when it is ready.

### Operating modes

<p align="center">
  <img src="docs/images/state-machine.png" alt="Operating modes of the sketch and the events that change them" width="720">
</p>

| Mode | Behaviour |
|---|---|
| `NORMAL` | Obstacle vibration, water, IR, torch and touch gestures |
| `FALL_WARN` | Beep + buzz every 0.6 s for up to 10 s. Picking the stick up or cancelling returns to `NORMAL` |
| `ALARM` | Siren and flashing LED (fall alarm or SOS) until cancelled |
| `STANDBY` | No sensor is read and nothing warns; only the touch pad listens for 3 taps. The board is still powered, so this is not a power cut |

After a cancel, the fall alarm stays off until the stick has been upright again.

### How it works

| Area | Details |
|---|---|
| Timing | Everything uses `millis()`; `delay()` appears only in start-up and the 10 ms water-sensor power-up |
| Distance | The two ultrasonic sensors are pinged alternately every 35 ms, and only when the motor has been quiet for 15 ms (the running motor disturbs the 5 V supply and causes fake echoes). The median of the last three readings filters wrong values |
| Vibration | Each distance becomes an urgency of 0–255. Closer = shorter pause (900 ms → 80 ms) and higher PWM (140 → 255); at 35 cm or less the motors run continuously. A warning is held for 0.5 s after an echo is lost |
| Fall detection | The tilt signal must be stable for 300 ms; lying flat for 2 s starts the 10 s warning |
| Automatic torch | On below 300 on A1, off above 400. The gap prevents flicker; a manual tap overrides until the light next changes |
| Touch pad | Tap, 2 s hold, 5 s hold and cancel-hold handling, plus a guard against a loose or floating touch wire (a loose D4 is detected and ignored, with 5 quick beeps as a warning) |
| Cancel button | Latching button: every steady change counts as one press |
| Battery | Voltage on A2 corrected against the chip's internal 1.1 V reference, with low and empty warnings. **Currently disabled** (`USE_BATTERY = false`) |

Sketch sections (see the section banners in the file): `SETTINGS`, `PINS`, `STATE`, `HELPERS`, `ULTRASONIC`, `MODES`, `BUTTON`, `WATER AND LIGHT`, `BATTERY`, `STANDBY`, `TOUCH PAD`, `FALL / ALARM LOGIC`, `OUTPUTS`, `SETUP`, `LOOP`.

### Settings

All tunables are constants at the top of the sketch.

| Constant | Default | Meaning |
|---|---|---|
| `LDR_DARK_ON` / `LDR_DARK_OFF` | 300 / 400 | A1 level to switch the torch on / off |
| `WATER_THRESHOLD` | 300 | A0 reading that counts as wet |
| `TILT_FALLEN_LEVEL` | `HIGH` | D3 level when the stick lies flat |
| `UP_ALERT_CM` / `LOW_ALERT_CM` | 120 / 80 | Warning distance, head level / ground |
| `VERY_CLOSE_CM` | 35 | Continuous vibration at or below this |
| `GAP_FAR_MS` / `GAP_NEAR_MS` | 900 / 80 | Pause between pulses at the far / near end |
| `PULSE_MS` | 90 | Length of one buzz |
| `VIB_MIN` / `VIB_MAX` | 140 / 255 | PWM strength at the far / near end |
| `LOST_HOLD_MS` | 500 | Keep a warning this long after the obstacle disappears |
| `LED_BRIGHTNESS` | 60 | Torch brightness in % |
| `FALL_CONFIRM_MS` / `FALL_GRACE_MS` | 2000 / 10000 | Lying-flat time before the warning / warning time before the alarm |
| `MODE_HOLD_MS` / `SOS_HOLD_MS` | 2000 / 5000 | Touch holds for silent mode / SOS |
| `TOUCH_CANCEL_MS` | 1000 | Touch hold that cancels a warning or alarm |
| `TAP_GAP_MS` | 500 | Taps closer together than this form one group |
| `MOTORS` | `MOTORS_ON_D5` | Motor wiring: both on D5, both on D6, or head on D5 + ground on D6 (two drivers) |
| `PASSIVE_BUZZER` | `false` | Set `true` for a passive buzzer (uses `tone()`) |
| `USE_*` | all `true` except `USE_BATTERY` | Set a part to `false` if it is not wired – a floating input would otherwise cause false alarms |
| `DEBUG` | `true` | Print readings to the Serial Monitor every 0.5 s |

### Calibration

Watch the Serial Monitor and note the raw values, then update the constants in `SETTINGS`:

1. **LDR (A1):** note the value in daylight and when covered; set `LDR_DARK_ON` / `LDR_DARK_OFF` between them.
2. **Water (A0):** note the value dry and wet; set `WATER_THRESHOLD`.
3. **Tilt (D3):** check whether the pin reads HIGH or LOW when the stick lies flat; set `TILT_FALLEN_LEVEL`.

### Serial Monitor output

A status line is printed every 0.5 s, and each event starts with `>>`:

```
Smart stick starting
Parts switched off in SETTINGS: none
Motors: on D5 (ground = single pulses, head level = double pulses)
Torch: automatic in the dark, tap the pad to switch
Cancel a warning or alarm: press the cancel button, or hold the touch pad 1 s
Ready
Up --- Low 45 cm IR - Water 12 LDR 742 light Btn - Vib 229 (26% on) Torch off Touch - Tilt up sound NORMAL
```

---

## Tested behaviour

The stick was tested with the Serial Monitor at 9600 baud. Screenshots and signal traces for every scenario are in [`docs/demo.md`](docs/demo.md).

| # | Scenario | Setup | Result |
|---|---|---|---|
| 1 | Start-up | Plug in power | Two short beeps and a start-up report |
| 2 | Clear path | Nothing within 1.2 m | Motors and buzzer stay off |
| 3 | Ground obstacle, far | Object 75 cm from lower sensor | Slow, weak single pulses (about one per second, strength 153) |
| 4 | Ground obstacle, near | Object 45 cm away | Fast, strong single pulses (one every 0.35 s, strength 229) |
| 5 | Very close | Object ≤ 35 cm | Continuous vibration |
| 6 | Head-level obstacle | Object 57 cm from upper sensor | Double pulses (strength 225; faster and up to 254 at 36 cm) |
| 7 | Step or kerb | Step in front of IR sensor | Continuous vibration and a chirp every second |
| 8 | Water | Wet water-sensor traces | Three beeps, repeated every 3 s |
| 9 | Torch by hand | Tap, then tap again | LED on with one beep; off with two beeps |
| 10 | Silent mode | Hold pad 2 s, then let go | Beeps become vibration pulses |
| 11 | SOS alarm | Hold pad 5 s | Siren and flashing LED until cancelled |
| 12 | Fall | Lay the stick flat | 10 s warning, then siren and flashing LED |
| 13 | Automatic torch | Cover the LDR, then uncover | LED on in the dark, off in the light |
| 14 | Cancel button | Press during a fall warning | Warning stops with one beep |
| 15 | Standby | Tap the pad 3 times quickly | One long low beep and every warning stops; 3 taps again switch it on with two beeps |

<p align="center">
  <img src="docs/images/demo-04-ground-near.png" alt="Ground obstacle at 45 cm: faster and stronger pulses" width="720">
</p>

## Simulation

The whole circuit and the unmodified logic can be simulated in **Proteus 8.17**. The Arduino runs the same sketch compiled to a `.hex`, with four settings changed for the simulation:

- touch wire check off (`TOUCH_WIRE_GUARD = false`)
- water sensor always powered
- `IR_ACTIVE = HIGH`
- torch brightness 100 %

Parts without a Proteus model are replaced by switches and potentiometers; the full mapping and every simulated scenario are in [`docs/simulation.md`](docs/simulation.md).

<p align="center">
  <img src="docs/images/proteus-circuit.png" alt="The smart stick circuit in Proteus" width="720">
</p>

---

## Known limitations

- The **low-battery warning** is implemented but disabled (`USE_BATTERY = false`, and the two calls in `loop()` are commented out). To enable it, set the flag to `true` and uncomment `updateBattery(now)` and `warnBattery(now)`.
- **Standby is not a power cut** – the board still draws current.
- The SOS and fall alarms are **local only** (siren, strobe, vibration). The stick does not send messages or location.
- The tested build runs from USB 5 V or a 9 V battery on `VIN`. A battery-pack and power-board option was planned but is not used in the current sketch.
- Ultrasonic sensors can lose echoes from soft, angled or off-axis objects; the median filter and 0.5 s hold reduce, but do not remove, this.
- Zinc-carbon AA cells could not start the motors during testing (the board reset). A 9 V alkaline on `VIN` is the tested supply.

## Ideas for the future

- Enable and field-test the battery warning
- Send an SOS message over GSM or Bluetooth with location
- Add a separate motor driver per handle motor (`HEAD_D5_GROUND_D6` is already supported in the sketch)
- Move from the breadboard to a soldered or custom PCB build in a sealed, weatherproof enclosure

## Repository layout

```
.
├── firmware/
│   └── SmartStick/
│       └── SmartStick.ino     # the complete sketch
├── docs/
│   ├── demo.md                # bench test scenarios with signal traces
│   ├── simulation.md          # Proteus simulation
│   └── images/                # figures and screenshots
├── LICENSE
└── README.md
```

## License

Released under the [MIT License](LICENSE).
