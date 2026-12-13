# P-0016: Pi unreachable while its light is green

- **Status:** Verified for a clean reboot; original cause unproven
- **Area:** Network
- **Found:** 2026-12-13, during servo measurement

## Symptom
No ping or SSH, while the Pi's light was green and the HAT battery lights were on.
A scan of the subnet found no Raspberry Pi hardware address.

## Cause
From the Pi's journal: it booted normally but did not try to join Wi-Fi for about
29 minutes. It connected only when a new home Wi-Fi connection was added by an
`nmcli` command run as root.

Likely: the saved Wi-Fi profile was missing or unreadable on that boot. Unproven
possibility: damaged by switching the HAT off without shutting the Pi down.

## Fix
A new profile now exists in `/etc/NetworkManager/system-connections/`.
Shut the Pi down (`sudo shutdown -h now`) before switching the HAT off.

## Verification
After a clean reboot on 2026-12-13 it joined the home Wi-Fi by itself 26 s after boot,
with the same address and power flags `0x0`. A hard power-off was not tested.
