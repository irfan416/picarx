# P-0022: Personal details in the repository before making it public

- **Status:** Fixed
- **Area:** Repository, privacy
- **Found:** 2026-12-13, check before making the repository public

## Symptom
Screenshots showed the phone status bar and the Pi's local address, commits
carried personal email addresses, and old commits held compiled programs.

## Cause
Screenshots were published as taken, and Git was set up with a personal email.

## Fix
Covered the screenshot areas, then rewrote all branches: old screenshot versions
replaced, compiled programs removed, commit emails changed to GitHub's private
address. Originals are kept in `private/`, which is ignored.

## Verification
Checked in the rewritten branches before pushing. GitHub may still serve an old
commit to someone who knows its ID. Old notes mention local network addresses
in history.
