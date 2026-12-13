# P-0021: History tab says "cannot load history"

- **Status:** Open
- **Area:** Web
- **Found:** 2026-12-13, first time the History tab was tried on the iPhone

## Symptom
The History tab shows "cannot load history". The server was running the current
code and its log showed the history connections being accepted.

## Cause
Likely, from reading the code, not yet reproduced. The page runs in React's
`StrictMode` (development), which starts each effect twice. `History.jsx` closes
the first connection before it opens, that close fires `onerror`, and the error
is never cleared, so it hides the second connection's data.

## Fix
Not made yet. In `picarx-ui/src/History.jsx`: ignore events from a connection the
page has already closed, clear the error when a connection opens, and offer Retry.

## Verification
None yet. The History tab had never been checked on a screen before release.
