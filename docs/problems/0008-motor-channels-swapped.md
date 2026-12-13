# P-0008: Left and right motor channels swapped

- **Status:** Fixed, not verified on the car
- **Area:** Hardware
- **Found:** 2026-12-12, comparison with SunFounder's code

## Symptom
No visible effect while both wheels get the same speed.

## Cause
`control.c` used channel 12 for left and 13 for right.

## Fix
Left is 13, right is 12.

## Verification
Fake-hardware tests only.
