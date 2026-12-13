# P-0018: Emergency stop does not hold while the web server keeps driving

- **Status:** Open
- **Area:** Safety
- **Found:** 2026-12-13, planning the web joystick test (from reading the code)

## Symptom
Expected, not observed: after `picarx_ctl estop`, a held joystick keeps sending
drive commands and the server keeps applying them.

## Cause
`estop` resets the HAT once. The running server is not told and keeps no
"stopped" state.

## Fix
Pending. Idea: an emergency stop the server latches until the client reconnects.

## Verification
Pending. Until then: release the stick, then stop the server with Ctrl+C.
