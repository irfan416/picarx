# P-0003: HTTP drive command never stopped

- **Status:** Fixed, not verified on the car
- **Area:** Safety
- **Found:** 2026-12-12, code review

## Symptom
One `POST /drive` would leave the motors running.

## Cause
The auto-stop only covered the WebSocket client.

## Fix
One watchdog for every drive command; HTTP duration defaults to 0.6 s, maximum 5 s.

## Verification
Server tests with a fake robot pass.
