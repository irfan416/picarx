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
On the car (2026-12-13), `drive 20` spun both rear wheels forward and `drive -20` both backward, stopping after 2 s. `drive 35` and `drive 50` also ran evenly and stopped. Equal speeds cannot show whether left and right are swapped.

