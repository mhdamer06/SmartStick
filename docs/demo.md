# Bench test scenarios

The stick was tested with the Serial Monitor at 9600 baud. A status line is printed every 0.5 s and each event starts with `>>`.

Each figure shows the active parts in orange (left), the pin signals over time (right) and the Serial Monitor output (bottom).

Standby (3 taps) is also covered in the [simulation](simulation.md#standby-three-taps).

## Scenario 1: Start-up

After power-on, the sketch prints a start-up report on the Serial Monitor and gives two short beeps.

![Scenario 1: Start-up](images/demo-01-startup.png)

## Scenario 2: Clear path

With nothing in range, both distances show `---` and all outputs stay off.

![Scenario 2: Clear path](images/demo-02-clear-path.png)

## Scenario 3: Ground obstacle, far

An object 75 cm from the lower sensor gives slow, weak single pulses (about one per second, strength 153).

![Scenario 3: Ground obstacle, far](images/demo-03-ground-far.png)

## Scenario 4: Ground obstacle, near

At 45 cm the pulses are faster (one every 0.35 s) and stronger (229).

![Scenario 4: Ground obstacle, near](images/demo-04-ground-near.png)

## Scenario 5: Very close

At 35 cm or less the motors vibrate continuously at full strength, with short pauses for the sensor readings (shown: obstacle at 28 cm).

![Scenario 5: Very close](images/demo-05-very-close.png)

## Scenario 6: Head-level obstacle

An object 57 cm from the upper sensor gives double pulses at strength 225. At 36 cm they become faster and reach 254.

![Scenario 6: Head-level obstacle](images/demo-06-head-level.png)

## Scenario 7: Step or kerb at the tip

When the IR sensor detects a step, D12 goes LOW. The motors vibrate continuously and the buzzer chirps every second.

![Scenario 7: Step or kerb at the tip](images/demo-07-step-kerb.png)

## Scenario 8: Water

When the water sensor is wet, A0 goes above 300. After two wet readings the buzzer gives three beeps every 3 s.

![Scenario 8: Water](images/demo-08-water.png)

## Scenario 9: Torch by hand

One tap turns the torch on with one beep (about 0.5 s after the tap). Another tap turns it off with two beeps.

![Scenario 9: Torch by hand](images/demo-09-torch.png)

## Scenario 10: Silent mode

Holding the pad for 2 s switches to silent mode. Beeps are then replaced by vibration pulses.

![Scenario 10: Silent mode](images/demo-10-silent-mode.png)

## Scenario 11: SOS alarm

Holding the pad for 5 s starts the SOS alarm (siren and flashing LED). A new 1 s touch or the cancel button stops it.

![Scenario 11: SOS alarm](images/demo-11-sos.png)

## Scenario 12: Fall

If the stick lies flat for 2 s, a warning starts (beep and vibration every 0.6 s). If it is not picked up or cancelled within 10 s, the alarm starts.

![Scenario 12: Fall](images/demo-12-fall.png)

## Scenario 13: Automatic torch

When the LDR is covered, A1 drops below 300 and the torch turns on. In light (above 400) it turns off.

![Scenario 13: Automatic torch](images/demo-13-auto-torch.png)

## Scenario 14: Cancel button

Pressing the cancel button during a fall warning stops it with one beep.

![Scenario 14: Cancel button](images/demo-14-cancel-button.png)

