# P-0014: Motors can keep running if the server dies

- **Status:** Open
- **Area:** Safety
- **Found:** 2026-12-12, code review

## Symptom
Likely: after a crash or force-kill, the HAT keeps the last speed.

## Cause
The watchdog lives inside the server process.

## Fix
A supervisor service that sends stop when the server exits.

## Verification
Pending.
