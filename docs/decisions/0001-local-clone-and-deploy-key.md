# 0001: Edit on Windows; Pi only reads from GitHub

**Context:** development must continue when the Pi is off, and the Pi should not
be able to change the repository.

**Decision:** local clone on Windows; the Pi fetches with a read-only deploy key.

**Alternatives:** SSHFS (needs the Pi online); editing on the Pi (copies drift).

**Consequences:** a change reaches the Pi only after commit, push and fetch.
