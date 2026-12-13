# P-0001: SSH connection timeouts

- **Status:** Verified
- **Area:** Network
- **Found:** 2026-12-12

## Symptom
SSH from Windows timed out.

## Cause
Likely: the SSH config and VS Code history pointed to the old address 192.168.2.132, which no longer answers.

## Fix
Added an `irfanpi` alias for 192.168.2.149 with key login. A DHCP reservation is still open.

## Verification
Key login through the alias works. A later timeout on 2026-12-12 happened while the Pi did not answer ping at all.
