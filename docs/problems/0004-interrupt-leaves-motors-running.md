# P-0004: Interrupting the command line left motors running

- **Status:** Verified
- **Area:** Safety
- **Found:** 2026-12-12, code review

## Symptom
Ctrl+C or a dropped SSH session during a drive would end the program before it sent stop.

## Cause
No signal handlers.

## Fix
`src/safety.c` handles the signals and the program stops the motors before exiting.

## Verification
On the car (2026-12-13), Ctrl+C during `drive 25 10` over `ssh -t` stopped the wheels at once. Closing the terminal was not tried.

Fake-hardware tests send SIGINT, SIGHUP and SIGTERM.
