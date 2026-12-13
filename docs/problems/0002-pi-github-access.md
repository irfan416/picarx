# P-0002: Pi had no GitHub access of its own

- **Status:** Verified
- **Area:** Delivery
- **Found:** 2026-12-12

## Symptom
The repository is private and the Pi had no stored credentials.

## Cause
No key or token had been set up on the Pi.

## Fix
Read-only deploy key, GitHub host key pinned, remote switched to SSH.

## Verification
`git fetch` on the Pi succeeded.
