# Architecture

## Runtime
```
Browser: picarx-ui/src/App.jsx (joystick, 20 messages/s)
   | WebSocket, token in the first message
server/app.py (FastAPI: login, one controller at a time, motor watchdog)
   | ctypes
server/picarx_lib.py -> libpicarx.so
   |
src/control.c (limits, motor and servo commands, stop, reset)
   |-- src/pwm_hat.c, src/servo_hat.c, src/i2c.c -> I2C 0x14 -> Robot HAT PWM
   |-- libgpiod: direction pins 23 and 24, HAT reset pin 5
```
`src/picarx_ctl.c` (command line) and `src/main.c` (motor test) use `control.c`
directly. `src/safety.c` makes them stop the motors when interrupted.

## Servos
| Servo | Channel | Trim | Positive means |
|---|---|---|---|
| Steering | P0 | -10 | right |
| Camera tilt | P1 | -20 | down |
| Camera pan | P2 | -90 | left (no travel to the right) |

Measured on this car: [P-0011](problems/0011-servos-off-centre.md).

## Development and delivery
```
Windows (edit) <-> GitHub (source of truth) -> Pi (fetch, build, run)
Windows -> SSH -> Pi (commands)
```

## Stopping the motors
| Situation | What stops them |
|---|---|
| Controller goes quiet for 0.6 s | Server watchdog |
| Web client disconnects | Server |
| Ctrl+C or closed terminal (command line) | `safety.c` |
| A stop write fails | HAT reset |
| Server crashes or is force-killed | **Nothing yet** ([P-0014](problems/0014-server-crash-motors-keep-running.md)) |

## Testing
`make test` (C) and `python -m unittest discover -s tests` (server) use fake
hardware. They do not prove wiring, direction or the reset pin; only the car can.

## Recorded data
`data/picarx.db` (SQLite): `sessions`, `samples` (5 a second), `frames` and
`events`. Photos are in `data/frames/`, two a second while driving, oldest
deleted past 5 GB. Samples are not deleted (roughly 2 MB an hour, an estimate).
Settings: `PICARX_FRAMES_MAX_MB`, `PICARX_RECORD_PHOTOS=0`.

The driver can stamp a `label` and a `quality` (good or bad) on new readings and
photos, or relabel a whole past run. The live setting resets when the server
restarts.
