# P-0017: Emergency stop failed while another program was driving

- **Status:** Verified
- **Area:** Safety
- **Found:** 2026-12-13, reviewing the code before the HAT reset test

## Symptom
`picarx_ctl estop` from a second terminal could not stop a running drive. It
would have printed "HAT still not responding: cut the power".

## Cause
The driving program holds the motor direction pins, so the second one failed in
`control_init()`. `control_estop()` then returned early because I2C was not open,
without pulsing the reset pin.

## Fix
`control_estop()` now needs only the reset pin.

## Verification
A fake-hardware test with busy motor pins failed before the fix and passes after.
On the car (2026-12-13), `estop` from a second terminal during `drive 25 10` printed
`resetting the HAT anyway` and the wheels stopped.
