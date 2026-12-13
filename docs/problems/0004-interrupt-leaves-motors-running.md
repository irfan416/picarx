# P-0004: Interrupting the command line left motors running

- **Status:** Fixed, not verified on the car
- **Area:** Safety
- **Found:** 2026-12-12, code review

## Symptom
Ctrl+C or a dropped SSH session during a drive would end the program before it sent stop.

## Cause
No signal handlers.

## Fix
`src/safety.c` handles the signals and the program stops the motors before exiting.

## Verification
Fake-hardware tests send SIGINT, SIGHUP and SIGTERM.
