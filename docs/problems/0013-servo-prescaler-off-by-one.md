# P-0013: Timer prescaler off by one

- **Status:** Open
- **Area:** Hardware
- **Found:** 2026-12-12, comparison with SunFounder's code

## Symptom
Servo pulses are about 1.4% longer than intended.

## Cause
The chip expects the value minus 1; `control.c` writes 72.

## Fix
Write 71 for both timers.

## Verification
Pending.
