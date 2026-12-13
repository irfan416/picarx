# P-0012: Steering and camera pan channels may be swapped

- **Status:** Verified, channels are correct
- **Area:** Hardware
- **Found:** 2026-12-13, comparison with SunFounder's code

## Symptom
None observed yet, since every servo was commanded to 0.

## Cause
SunFounder uses P0 for camera pan and P2 for steering; `control.c` uses P0 for steering and P2 for pan. It depends on how this car is wired.

## Fix
Check the servo plugs, or command one small movement and see what moves. Then correct the constants.

## Verification
2026-12-13: a `cam` pan command moved the camera, so pan on P2 matches this car. A `steer` command then turned the front wheels, so steering on P0 matches too.
