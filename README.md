# Goods Lift Control

A controller for a small goods lift on an Arduino Uno: calls, doors, a soft-starting motor, an overload input and an emergency stop.

[![Tests](https://github.com/zaccesss/goods-lift-control/actions/workflows/tests.yml/badge.svg)](https://github.com/zaccesss/goods-lift-control/actions/workflows/tests.yml)
[![Release](https://img.shields.io/github/v/release/zaccesss/goods-lift-control?label=release)](https://github.com/zaccesss/goods-lift-control/releases/latest)
[![Licence: MIT](https://img.shields.io/badge/licence-MIT-green.svg)](LICENSE)
[![DOI](https://img.shields.io/badge/DOI-10.5281%2Fzenodo.25856758-blue.svg)](https://doi.org/10.5281/zenodo.25856758)

![The breadboard prototype in 2024, lit by its own LEDs, with a display that reads Door ready to op](images/prototype.webp)

I built the prototype at college in early 2024. The final sketch did not survive. A January draft did and it prints the message in the photo, cut off at the same letter. In December 2026 I wrote the controller again from the original specification.

| | |
| --- | --- |
| [`original/goods_lift.ino`](original/goods_lift.ino) | The January 2024 draft, unchanged |
| [`src/`](src) | The 2026 firmware |

> [!IMPORTANT]
> The new firmware is tested on a simulated Arduino Uno and a model of a lift shaft. It has not run on real hardware. It is a learning project: a real lift needs certified safety gear that works without any software. Never use this to carry people or loads.

## What it does

- Finds the bottom level after power-on, slowly and with a warning first.
- Answers the nearest call in the direction it is going and only turns round when nothing is left ahead.
- Moves only with both doors shut. A door that opens on the way cuts the motor.
- Starts gently, slows before the level and stops on its switch.
- Refuses to move when it is overloaded.
- Latches after an emergency stop. A person waits out a countdown, then holds a button for three seconds.

```mermaid
stateDiagram-v2
    [*] --> Homing
    Homing --> Idle: bottom level found
    Idle --> Warning: call waiting,<br/>doors shut
    Warning --> Moving: 2 s
    Moving --> Arrived: level switch
    Arrived --> Idle: 5 s
    Moving --> DoorOpen: a door opens
    DoorOpen --> Homing: doors shut
    Idle --> Overload: too heavy
    Warning --> Overload: too heavy
    Overload --> Idle: load removed
    Moving --> Stopped: emergency stop,<br/>jam or bad switch
    Stopped --> Homing: 5 s wait, then<br/>a held button
```

An emergency stop leads to `Stopped` from every state.

## What changed from 2024

| | January 2024 draft | 2026 firmware |
| --- | --- | --- |
| Emergency stop on the way | Not read until the journey's `delay()` calls were over | Hardware interrupt, under 10 µs in the simulator |
| Position | An ultrasonic reading taken once | A switch at each level, with the bottom found again whenever it is in doubt |
| Doors | Fixed as shut in the code | Both read all the time, on an interrupt while it moves |
| Motor | One on and off pin | A driver with direction and speed, ramped up and down |
| Calls | Handled one at a time, the rest lost | Kept, merged and dropped after two minutes |
| Something jams | It never finds out | It stops after 20 s without a level switch |

The new firmware needs different wiring because of the motor driver and the level switches. See [docs/wiring.md](docs/wiring.md).

## Build and test

You need `make`, a C++ compiler, `avr-gcc` with `avr-libc` and [simavr](https://github.com/buserror/simavr).

```bash
make          # builds build/firmware.hex
make test     # tests the rules, then the real program on a simulated Uno
make flash PORT=/dev/ttyACM0   # needs avrdude and a board
```

The Uno has enough pins for two levels, like the prototype. The rules work for two to eight and are tested with five as well. How it works is in [docs/design.md](docs/design.md) and what the tests cover is in [docs/testing.md](docs/testing.md).

The full write-up is on [my site](https://isaacadjei.me/projects/goods-lift) and you can [try the firmware in your browser](https://isaacadjei.me/projects/goods-lift#try-the-lift) there.

## Documentation

| File | What it covers |
| --- | --- |
| [docs/design.md](docs/design.md) | How it decides, stops and gets going again |
| [docs/wiring.md](docs/wiring.md) | Every pin and what a broken wire does |
| [docs/testing.md](docs/testing.md) | What is tested, the measured results and the 2024 tests |
| [CHANGELOG.md](CHANGELOG.md) | What changed in each version |

## Contributing and support

Fixes, tests and wiring notes are welcome: see [CONTRIBUTING.md](CONTRIBUTING.md). [SUPPORT.md](SUPPORT.md) answers the common questions and says how to reach me. Everyone taking part follows the [code of conduct](CODE_OF_CONDUCT.md).

> [!IMPORTANT]
> Report a fault that could leave the motor running privately. [SECURITY.md](SECURITY.md) says how.

To cite this project, use "Cite this repository" on GitHub or [CITATION.cff](CITATION.cff).

## Licence

[MIT](LICENSE)
