# D-0004: Record data in SQLite on the Pi

- **Status:** Accepted, 2026-12-13

## Context
The owner wants every reading kept, with history in the app, for later training,
in a free and secure database.

## Decision
SQLite in `data/` on the Pi, photos as JPEG files beside it, copied to the PC as
backup. The folder is readable by its owner only and is never committed.

## Alternatives
A hosted database (free tiers exist) would need an account and keys, and would
send pictures from inside the home to a third party. It can be added later by
exporting from SQLite.
