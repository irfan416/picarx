# P-0006: No working emergency stop

- **Status:** Fixed, not verified on the car
- **Area:** Safety
- **Found:** 2026-12-12, code review

## Symptom
The e-stop function only printed a message. A first fix also gave up during startup when the HAT did not respond.

## Cause
Placeholder code; then startup failing before the reset was reached.

## Fix
Reset the HAT microcontroller through GPIO 5, including when startup fails. A failed stop does this automatically.

## Verification
Fake hardware only. The reset line has not been tried.
