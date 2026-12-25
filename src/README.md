# Firmware

The 2026 program for an Arduino Uno. It uses `avr-libc` directly, without the Arduino libraries.

| File | What it holds |
| --- | --- |
| [`main.cpp`](main.cpp) | Pins, the motor's timer, the stop and door interrupts, the watchdog and the main loop |
| [`lift.cpp`](lift.cpp), [`lift.hpp`](lift.hpp) | The rules: calls, homing, speed, doors, overload and what a stop needs before anything moves again. The times are at the top of the header |
| [`lcd.cpp`](lcd.cpp), [`lcd.hpp`](lcd.hpp) | The 16x2 display, one character at a time so the loop stays quick |
| [`settled.hpp`](settled.hpp) | Ignores a switch until it has held still |

`make` builds `build/firmware.hex` from these files. The reasons behind them are in [docs/design.md](../docs/design.md).

> [!TIP]
> The number of levels is `LEVELS` in `lift.hpp`. The rules work for two to eight. The Uno has pins for two.
