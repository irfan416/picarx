# P-0011: Servos do not point straight at zero

- **Status:** Verified on the car (camera can pan left only)
- **Area:** Hardware, calibration
- **Found:** 2026-12-13, first center command

## Symptom
Seen from behind: camera about 90 degrees left and 20 degrees down, front wheels
about 10 degrees right.

## Cause
No saved calibration existed on the Pi and all trims were 0. Probably the horns
were fitted without zeroing the servos first (not proven). The camera pan servo
had also been turned by hand with the power off.

## What was measured
| Command | Result |
|---|---|
| Pan +30 | Moved left into a stop |
| Pan -30, -60, -90 | Moved right freely; straight ahead at -90 |
| Pan pulse 400, below the normal 500 minimum (twice) | No movement |
| Steering +10 | Wheels about 20 degrees right, so positive is right |
| Tilt +20 | Camera moved down, so positive is down |

The over-range pan test was run at the owner's request, who accepted the risk of
damage. It showed -90 is the usable limit.

## Fix
Default trims in `src/control.c`:

| Servo | Trim |
|---|---|
| Steering (P0) | -10 |
| Camera pan (P2) | -90 |
| Camera tilt (P1) | -20 |

Refitting the pan horn would restore right-hand travel. The owner chose the
software correction instead. The HAT's Zero button ignores trims.

## Verification
Fake-hardware tests pass. On the car (2026-12-13) the owner confirmed wheels
straight, camera facing forward and camera level.
