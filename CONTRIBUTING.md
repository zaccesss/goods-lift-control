# Contributing

Thanks for looking at this project. Corrections, clearer wiring notes, tests for a case I missed and fixes to the firmware are all welcome. For anything larger, open an issue first so we can agree on it before you spend time on it.

## Set up

You need `make`, a C++ compiler, `avr-gcc` with `avr-libc` and [simavr](https://github.com/buserror/simavr). No board is needed.

```bash
git clone https://github.com/zaccesss/goods-lift-control.git
cd goods-lift-control
make
make test
```

`make test-rules` runs only the rules, which takes seconds. `make test-board` runs the real program on a simulated Uno.

## Where things go

| Path | What belongs there |
| --- | --- |
| `src/lift.cpp` | The rules. No pins and no Arduino calls. They can be tested on a computer |
| `src/main.cpp` | Pins, timers, interrupts and the watchdog |
| `src/lcd.cpp` | The display |
| `tests/` | One file for the rules and one for the simulated board |
| `original/` | The 2024 sketch. It is a record and does not change |

## What must stay true

- The motor is off whenever a door is open or the emergency stop is pressed.
- After a stop nothing moves until a person resets it.
- A broken wire on a door, the emergency stop or the load switch reads as "do not move".

> [!IMPORTANT]
> A change to the rules needs a test in the same pull request. A change that weakens one of the points above will not be merged, whatever it adds.

## Branches and commits

Branch from `main` with a short prefix, such as `feat/third-level`, `fix/door-debounce` or `docs/motor-driver-wiring`.

Commit subjects take the form `type: what it does`, in 72 characters or fewer:

```text
feat: add a light for the overload state
fix: keep the buzzer on for the whole countdown
docs: show the L298N wiring
```

## Before you open a pull request

- `make` finishes without a warning. Warnings are errors here.
- `make test` passes.
- The files in `docs/` still match what the firmware does.
- The change has a line in [CHANGELOG.md](CHANGELOG.md) under `Unreleased`.

If you tried it on a real board, say which one and what you saw. That is worth a lot, since the 2026 firmware has only run on a simulated one.

## Using AI

AI tools are welcome within my [AI policy](https://github.com/zaccesss/ai-policy), also [on my site](https://isaacadjei.me/ai-policy). **Every pull request must say how AI was used, even when the answer is None.** Write your own issue and pull request titles and descriptions, understand everything you submit and test it before you open it.

## The full guide

> [!NOTE]
> My general guide is in [zaccesss/contribute](https://github.com/zaccesss/contribute) and on [my site](https://isaacadjei.me/contribute). This file takes precedence where the two differ. Everyone taking part follows the [code of conduct](CODE_OF_CONDUCT.md).
