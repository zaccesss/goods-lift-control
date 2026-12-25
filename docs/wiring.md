# Wiring

> [!NOTE]
> This is the wiring for the 2026 firmware. The 2024 draft used other pins, listed at the top of [its sketch](../original/goods_lift.ino).

| Arduino pin | Part | Notes |
| --- | --- | --- |
| 0, 1 | Call lights for levels 0 and 1 | Through a resistor to ground |
| 2, 3 | Call buttons for levels 0 and 1 | To ground. The button on the landing and the one in the cabin share a pin |
| 4, 5 | Level switches 0 and 1 | To ground, closed while the cabin is there |
| 6, 7 | Inner and outer door switches | To ground, closed while the door is shut |
| 8 | Emergency stop | Normally closed contact to ground |
| 9 | Motor driver, speed | PWM at 3.9 kHz |
| 10, 11 | Motor driver, up and down | One high at a time |
| 12 | Buzzer | Active buzzer, on when high |
| 13 | Load switch | Normally closed contact to ground, opens when too heavy |
| A0, A1 | Display RS, E | 16x2 HD44780, R/W to ground |
| A2 to A5 | Display D4 to D7 | |

## A broken wire is the safe answer

The chip's pull-ups are on for every input so a broken wire reads high. For the doors, the emergency stop and the load switch, high means "do not move". A broken level switch means the cabin never seems to arrive so the time limit stops it.

## The motor

Use an H-bridge driver such as an L298N with its speed input on pin 9 and its two direction inputs on pins 10 and 11. Give the motor its own supply and join the grounds. A 10 kΩ resistor from pin 9 to ground keeps the motor off while the board resets.

## Pins 0 and 1

They are also the USB serial port. The call lights flicker during an upload, which does no harm.
