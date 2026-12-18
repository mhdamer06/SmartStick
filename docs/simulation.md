# Proteus simulation

The circuit was built and simulated in **Proteus 8.17**. The Arduino Uno, ultrasonic, IR and water sensor models are from The Engineering Projects libraries. The Arduino runs the same sketch, compiled to `SmartStick_Proteus.ino.hex`, with four settings changed for the simulation:

- touch wire check off
- water sensor always powered
- `IR_ACTIVE = HIGH`
- torch brightness 100 %

![The smart stick circuit in Proteus](images/proteus-circuit.png)

Parts without a Proteus model are replaced by switches and potentiometers. Proteus part names (R1, D1, ...) differ from the schematic in the main README.

| Component | Proteus part | Pin | Use |
|---|---|---|---|
| Arduino Uno | ARDUINO UNO (ARD1), program file `SmartStick_Proteus.ino.hex` | – | Runs the sketch |
| Upper ultrasonic | ULTRASONIC SENSOR (SONAR1) + potentiometer RV3 on its TestPin | D7, D8 | RV3 sets the distance: about 11 cm per 1 % (17 % = out of range) |
| Lower ultrasonic | ULTRASONIC SENSOR (SONAR2) + potentiometer RV1 on its TestPin | D10, D11 | RV1 sets the distance in the same way |
| IR sensor | IR OBSTACLE SENSOR (IR1) + logic state on its TestPin | D12 | TestPin 1 = step or kerb (OUT goes HIGH) |
| Water sensor | WATER SENSOR (WATER1) + potentiometer RV2 on its TestPin; L1 1 mH and C3 100 µF | A0, A3 | RV2 sets how wet the tip is; L1 and C3 smooth the model's PWM output into a voltage |
| Light sensor | TORCH_LDR (LDR1) + R3 10 kΩ | A1 | The torch slider sets the light: levels 0–3 dark, 5 and above light |
| Touch pad | Logic state (upper one beside SW1) | D4 | 1 = touched |
| Tilt module | Logic state (lower one beside SW1) | D3 | 1 = stick lying flat |
| Cancel button | SW-SPST switch SW1 to GND | D2 | Each click is one press of the latching button |
| LED torch | LED-WHITE (D1) + R1 220 Ω | D9 | Lights when the torch is on; flashes in an alarm |
| Buzzer | BUZZER (BUZ1), 5 V | D13 | Beeps and siren |
| Vibration motors | 2 × MOTOR-DC (5 V) + Q1 2N2222, R2 1 kΩ, D2 1N4007 | D5 | The motors turn while D5 drives Q1 |
| Supply capacitors | C1 470 µF, C2 100 µF | 5 V | As on the breadboard |
| Serial Monitor | VIRTUAL TERMINAL, 9600 baud | D1 (TX) | Shows the start-up report and the status lines |

In each screenshot the circuit is at the top and the virtual terminal at the bottom. The simulation ran about four times slower than real time; all times are simulated time.

## Start-up and clear path

At start-up the terminal shows the start-up report and `Ready`. With RV1 and RV3 at 17 %, both distances read `---` and all outputs are off.

![Start-up and clear path](images/sim-01-startup-clear.png)

## Ground obstacle

RV1 = 6 % gives an obstacle at 66 cm (`Low 66 cm`). The motors give single pulses at strength 173–175.

![Ground obstacle](images/sim-02-ground.png)

## Head-level obstacle

RV3 = 6 % gives a head-level obstacle at 66 cm. The motors give double pulses at strength 213.

![Head-level obstacle](images/sim-03-head-level.png)

## Very close

RV3 = 3 % gives 34 cm. The motors run continuously at full strength (Vib 255, about 89 % on).

![Very close](images/sim-04-very-close.png)

## Step or kerb at the tip

IR TestPin = 1 makes D12 HIGH. The terminal shows `IR HIT`, the motors vibrate continuously and the buzzer chirps.

![Step or kerb at the tip](images/sim-05-step-kerb.png)

## Water at the tip

RV2 = 60 % raises A0 to about 615. The terminal shows `>> water at the tip` and `WET`, and the buzzer beeps three times every 3 s.

![Water at the tip](images/sim-06-water.png)

## Darkness: automatic torch

With the LDR at level 0 (dark), A1 reads 10. The terminal shows `>> dark: torch on` and the LED turns on.

![Darkness: automatic torch](images/sim-07-dark-torch.png)

## Torch by hand

One tap on the touch input: `>> torch on`, one beep, and the LED turns on.

![Torch by hand](images/sim-08-torch-tap.png)

## Standby (three taps)

Three quick taps: `>> STANDBY (off)`. The sensors are not read until three more taps switch the stick on again.

![Standby (three taps)](images/sim-09-standby.png)

## SOS alarm

Touch held for 5 s: a short buzz at 2 s, then the SOS alarm (siren and flashing LED). The status line shows `SOS ALARM`.

![SOS alarm](images/sim-10-sos.png)

## Cancel button

SW1 clicked during the alarm: `>> cancel button` and `>> NORMAL`. The alarm stops with one beep.

![Cancel button](images/sim-11-cancel-button.png)

## Fall warning

Tilt input = 1: after 2 s the terminal shows `>> FALL WARNING` and the buzzer and motors pulse every 0.6 s.

![Fall warning](images/sim-12-fall-warning.png)

## Fall alarm

After 10 s without a cancel: `>> FALL ALARM`, siren and flashing LED.

![Fall alarm](images/sim-13-fall-alarm.png)

## Cancel with the touch pad

A new 1 s touch: `>> cancelled with the touch pad` and `>> NORMAL`.

![Cancel with the touch pad](images/sim-14-cancel-touch.png)

