# Support

## Common questions

- **Wiring it up:** [docs/wiring.md](docs/wiring.md) lists every pin and what a broken wire does.
- **Why it does something:** [docs/design.md](docs/design.md) explains the calls, the motor, the stop and the reset.
- **It will not move after an emergency stop:** that is on purpose. Release the stop, wait out the countdown, shut both doors and hold call button 0 for three seconds.
- **The call lights flicker during an upload:** pins 0 and 1 are also the USB serial port. It does no harm.

## Try it without any parts

The same firmware runs [in your browser](https://isaacadjei.me/projects/goods-lift#try-the-lift). It is a quick way to check whether something is the firmware or the wiring.

## Asking

- **A fault in the firmware or the notes:** [open an issue](https://github.com/zaccesss/goods-lift-control/issues/new/choose) and pick the form that fits.
- **A question about building it:** email [eng@isaacadjei.me](mailto:eng@isaacadjei.me).
- **Anything else:** use [my contact page](https://isaacadjei.me/contact).

> [!IMPORTANT]
> For a fault that could leave the motor running, follow [SECURITY.md](SECURITY.md) and do not post it publicly.
