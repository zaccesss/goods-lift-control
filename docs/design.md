# Design

## Two parts

[`lift.cpp`](../src/lift.cpp) holds the rules: given the switches and the time, what should the motor, the lights and the buzzer do? It knows nothing about pins so it is tested on a computer against a model of a lift shaft.

[`main.cpp`](../src/main.cpp) holds the hardware: pins, timers, interrupts, the watchdog and the display.

## Knowing where the cabin is

Each level has a switch. The last one to close is the level the cabin is at or has just left. After power-on, after a door opened on the way and after every stop, the cabin may be between levels. The controller then goes down at the slow speed until the bottom switch closes. It never guesses.

Two switches closed at once or a switch out of order means a fault so it stops.

## Choosing the next level

The lift keeps going the way it is going and stops at the nearest call ahead. It turns round only when none is left on that side. A call that comes in for a level still ahead is picked up on the way. A second press for the same level joins the first. A call nobody could serve for two minutes is dropped.

## The motor

Power rises from the slow speed to full over about a second. Seven seconds after the last level it drops to the slow speed and stays there until the next switch closes. Full speed for seven seconds and then slow is what the 2024 draft planned.

## Stopping does not depend on the main loop

The emergency stop and the doors have pin-change interrupts that take the motor's power away themselves. The timer has to let go of the speed pin first, otherwise it would raise it again a moment later. Before the loop turns the motor on it reads the pins once more with interrupts off.

## Getting going again

After an emergency stop, a jam, a bad switch or a restart during a journey:

1. the stop is released
2. five seconds count down with the buzzer on
3. both doors are shut
4. somebody holds call button 0 for three seconds

A button that was already held or stuck does not count. All earlier calls are forgotten.

A reset is no way round this. If the board restarts while it is stopped it comes back stopped. Only a power cut clears that. The lift then looks for the bottom level as it does after any power-on.

## From the specification

The specification from 2024 asked for a light by each call button, a message and a buzzer when the door can be opened, the chosen level on a display, a driven motor with a smooth stop, an emergency button with an alarm and an optional load sensor. All of them are here. It also asked for sensors that notice something in the doorway while the doors close. These doors are closed by hand so there is nothing to stop.
