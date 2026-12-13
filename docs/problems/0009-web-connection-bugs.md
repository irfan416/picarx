# P-0009: Web page lockout and old address

- **Status:** Fixed, not verified on the car
- **Area:** Web
- **Found:** 2026-12-12, code review

## Symptom
Clicking Connect twice could lock out control. The page pointed to 192.168.2.132.

## Cause
Only an open socket was checked; the address was hardcoded.

## Fix
Also ignore connecting sockets; address comes from the page host or `VITE_WS_URL`.

## Verification
The page builds. Not tried in a browser.
