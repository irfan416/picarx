# P-0018: Emergency stop does not hold while the web server keeps driving

- **Status:** Fixed, not verified on the car
- **Area:** Safety
- **Found:** 2026-12-13, planning the web joystick test (from reading the code)

## Symptom
Expected, not observed: after `picarx_ctl estop`, a held joystick keeps sending
drive commands and the server keeps applying them.

## Cause
`estop` resets the HAT once. The running server is not told and keeps no
"stopped" state.

## Fix
`estop` now creates `/tmp/picarx.estop` before resetting the HAT, and `control_drive`
refuses to move while it exists, in every program. `picarx_ctl clear` removes it.
A reboot also clears it.

## Verification
Fake-hardware tests pass. Still to test on the car with the web server running.
