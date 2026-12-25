# Security Policy

## Scope

This is firmware for a breadboard prototype. It has no network, no radio and no stored data. What matters here is a fault that could leave the motor running:

- A way for the motor to turn with a door open or the emergency stop pressed
- A way for the lift to move again after a stop without a person resetting it
- A secret or a personal detail committed by accident

## Out of scope

Fitting this firmware to a real lift. It is not safety-rated, as the [README](README.md) says.

## Reporting

Please do not open a public issue. Use [private reporting on GitHub](https://github.com/zaccesss/goods-lift-control/security/advisories/new), email security@isaacadjei.me or use the [contact form](https://isaacadjei.me/contact). Say what happens, how to repeat it and what it could lead to.

The full policy is in [zaccesss/security-policy](https://github.com/zaccesss/security-policy) and on [my site](https://isaacadjei.me/security-policy). This file takes precedence where the two differ.
