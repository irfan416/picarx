# P-0009: Web page lockout and old address

- **Status:** Verified for connecting and driving
- **Area:** Web
- **Found:** 2026-12-12, code review

## Symptom
Clicking Connect twice could lock out control. The page pointed to the old address.

## Cause
Only an open socket was checked; the address was hardcoded.

## Fix
Also ignore connecting sockets; address comes from the page host or `VITE_WS_URL`.

## Verification
On the car (2026-12-13), the owner connected from the Windows PC and drove with the joystick. The lockout case was not retried.

The page builds. Not tried in a browser.
