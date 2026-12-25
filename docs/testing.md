# Testing

`make test` runs both parts. The same run happens on every push.

## The rules

[`tests/test_lift.cpp`](../tests/test_lift.cpp) joins the rules to a model shaft: the motor moves the cabin and the cabin closes the switches. It runs with two levels and with five. Four things are checked at every millisecond of every test:

- the motor is off whenever a door is open or the stop is pressed
- the motor's power never jumps to full
- the cabin never leaves the shaft
- both lines fit the display

The named tests cover homing, a journey, doors, the emergency stop, a held button, overload, a jam, bad switches, old calls, a restart on the way, the clock going back to zero and the order of calls. Four random runs then press everything for over half an hour of lift time each.

## The real program

[`tests/test_board.cpp`](../tests/test_board.cpp) loads `firmware.hex` into simavr, presses the pins and reads the display the way its own controller would. Results on 24 December 2026:

| Measured | Result |
| --- | --- |
| Motor power starting, running and near the level | 39%, 100%, 39% |
| Motor off after the level switch closes | Under 0.2 ms |
| Slowest stop out of 12, by the emergency stop and both doors | 4 to 9 µs, depending on the compiler |
| Motor off after the program hangs | 256 ms |
| Restarted again while it was stopped | Stays stopped |

> [!NOTE]
> The simulator runs the chip's instructions with their real timing. It does not model a real motor, contact bounce or electrical noise. Those need the board.

## The 2024 tests

I wrote eight tests of the controller in January 2024. This is where each one stands with the 2026 firmware.

| 2024 test | 2026 firmware |
| --- | --- |
| A call button shows its level | The call light in `answers_a_call` |
| The door can be opened after the lift arrives | The simulated board reads "Open the door" on arrival |
| The chosen level shows on the display | The simulated board reads "Going to level 1". The cabin and landing buttons share a pin |
| The lift moves to the other level and stops | `answers_a_call` and a journey on the simulated board |
| Emergency stop on the way | `emergency_stop_is_latched`, timed on the simulated board |
| Power cut on the way | The lift looks for the bottom level when the power returns: `finds_the_bottom_first`. A restart without a power cut needs a reset by hand |
| A sensor fails | `a_bad_level_switch_is_noticed`, `a_switch_out_of_order_is_noticed` and `a_jam_is_noticed` |
| A whole journey with surprises in it | The four random runs |
