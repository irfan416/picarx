# P-0019: Server logs every joystick message

- **Status:** Open
- **Area:** Observability
- **Found:** 2026-12-13, first web joystick test

## Symptom
The server terminal scrolls constantly, mostly with `drive=0.0 steer=0.0`, and
earlier events are pushed out of view.

## Cause
`server/app.py` prints two lines for every message, at 20 messages a second.

## Fix
Pending: log only when the command changes, plus connects, stops and errors.

## Verification
Pending.
