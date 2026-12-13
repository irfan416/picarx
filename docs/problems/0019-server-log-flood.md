# P-0019: Server logs every joystick message

- **Status:** Fixed, not verified on the car
- **Area:** Observability
- **Found:** 2026-12-13, first web joystick test

## Symptom
The server terminal scrolls constantly, mostly with `drive=0.0 steer=0.0`, and
earlier events are pushed out of view.

## Cause
`server/app.py` prints two lines for every message, at 20 messages a second.

## Fix
The server now prints only when the command changes.

## Verification
Pending.
