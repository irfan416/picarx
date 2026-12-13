# P-0005: Invalid numbers passed the speed limits

- **Status:** Verified in tests
- **Area:** Safety
- **Found:** 2026-12-12, code review

## Symptom
`nan` was accepted as a speed or angle.

## Cause
Every comparison with NaN is false, so clamping returned it unchanged.

## Fix
C treats non-finite values as 0; the server rejects them.

## Verification
C and server tests pass.
