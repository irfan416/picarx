# P-0007: Anyone on the network could drive the car

- **Status:** Verified in tests
- **Area:** Security
- **Found:** 2026-12-12, code review

## Symptom
The API accepted commands from any client.

## Cause
No authentication.

## Fix
Token required to move; `/stop` stays open. Traffic is still unencrypted.

## Verification
Server tests cover missing, wrong and unset tokens.
