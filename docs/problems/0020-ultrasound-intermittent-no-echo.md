# P-0020: Ultrasound sometimes returns no echo

- **Status:** Open
- **Area:** Hardware
- **Found:** 2026-12-13, first reading with the new driver

## Symptom
Ten readings in a row were "no echo" with an object about 37 cm ahead. Minutes
later the same driver read it correctly at every ping interval from 0.06 to 0.3 s.

## Cause
Unknown. During the failure the echo pin stayed high about 70 ms, which is the
sensor reporting that it heard nothing.

## Fix
The driver now waits out a missed echo before returning. The cause is not fixed.

## Verification
Pending. Until then, "no echo" does not mean the way is clear, and the automatic
stop does not act on it.
