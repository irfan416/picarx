# P-0015: Compiled programs and ignore typos in the repository

- **Status:** Verified
- **Area:** Repository
- **Found:** 2026-12-12

## Symptom
Two compiled programs were tracked and two ignore rules never matched.

## Cause
Typos in `.gitignore`.

## Fix
Fixed the rules, untracked the programs, added line-ending rules and Python requirements.

## Verification
Checked with `git check-ignore`.
