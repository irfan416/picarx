# P-0010: Under-voltage and battery reading 0 V

- **Status:** Verified
- **Area:** Power
- **Found:** 2026-12-12

## Symptom
Pi logged under-voltage (`0x50000`), rated the supply at 900 mA, and the HAT read 0.0 V from the battery.

## Cause
Pi was powered by a USB-C adapter. Why the battery read 0.0 V was not established.

## Fix
Charged the battery through the HAT and powered the Pi from it.

## Verification
2026-12-13: battery 7.97 V, input 5.24 V, `0x0`; still `0x0` after centering the servos. Not yet checked under motor load.
