"""Everything the car records: SQLite for readings, JPEG files for photos.

One thread writes (the sensor monitor). Others only queue events or open their
own read connection.
"""
import collections
import os
import sqlite3
import time

DATA_DIR = os.environ.get("PICARX_DATA_DIR",
                          os.path.join(os.path.dirname(__file__), "..", "data"))
FRAMES_MAX_BYTES = int(os.environ.get("PICARX_FRAMES_MAX_MB", "5000")) * 1_000_000

SAMPLE_FIELDS = ["distance_cm", "battery_v", "cpu_temp_c", "throttled", "drive", "steer",
                 "blocked", "line_left", "line_middle", "line_right", "cpu_load",
                 "mem_free_mb", "disk_free_gb", "wifi_dbm", "supply_v", "fan_rpm",
                 # set by the driver; new columns must go at the end
                 "label", "quality"]
TEXT_FIELDS = {"throttled", "label", "quality"}
QUALITIES = ("", "good", "bad")

SCHEMA = f"""
CREATE TABLE IF NOT EXISTS sessions (id INTEGER PRIMARY KEY, started REAL NOT NULL);
CREATE TABLE IF NOT EXISTS samples (session INTEGER NOT NULL, t REAL NOT NULL,
    {", ".join(f"{name} {'TEXT' if name in TEXT_FIELDS else 'REAL'}" for name in SAMPLE_FIELDS)});
CREATE INDEX IF NOT EXISTS samples_by_session ON samples (session, t);
CREATE TABLE IF NOT EXISTS frames (session INTEGER NOT NULL, t REAL NOT NULL, path TEXT NOT NULL,
    bytes INTEGER NOT NULL, drive REAL, steer REAL, distance_cm REAL);
CREATE TABLE IF NOT EXISTS events (session INTEGER NOT NULL, t REAL NOT NULL,
    kind TEXT NOT NULL, detail TEXT);
"""


class Store:
    def __init__(self, directory=DATA_DIR, frames_max_bytes=FRAMES_MAX_BYTES):
        self.directory = directory
        self.path = os.path.join(directory, "picarx.db")
        self.frames_max_bytes = frames_max_bytes
        self._events = collections.deque(maxlen=1000)
        self._db = None
        self.session = None
        self.frame_count = 0
        self._frame_bytes = 0

    # --- writing: call these from one thread only ---
    def open(self):
        os.makedirs(self.directory, mode=0o700, exist_ok=True)
        os.chmod(self.directory, 0o700)  # photos from the home: owner only
        self._db = sqlite3.connect(self.path)
        self._db.execute("PRAGMA journal_mode=WAL")
        self._db.executescript(SCHEMA)
        self._upgrade()
        self.session = self._db.execute("INSERT INTO sessions (started) VALUES (?)",
                                        (time.time(),)).lastrowid
        self.frame_count, self._frame_bytes = self._db.execute(
            "SELECT COUNT(*), COALESCE(SUM(bytes), 0) FROM frames").fetchone()
        self._db.commit()

    def _upgrade(self):
        """Add columns that a database from an older version does not have."""
        for table, columns in (("samples", SAMPLE_FIELDS), ("frames", ["label", "quality"])):
            existing = {row[1] for row in self._db.execute(f"PRAGMA table_info({table})")}
            for name in columns:
                if name not in existing:
                    kind = "TEXT" if name in TEXT_FIELDS else "REAL"
                    self._db.execute(f"ALTER TABLE {table} ADD COLUMN {name} {kind}")

    def add_sample(self, values: dict):
        row = [self.session, time.time()] + [values.get(name) for name in SAMPLE_FIELDS]
        self._db.execute(f"INSERT INTO samples (session, t, {', '.join(SAMPLE_FIELDS)}) "
                         f"VALUES ({','.join('?' * len(row))})", row)

    def add_frame(self, jpeg: bytes, drive, steer, distance_cm, label="", quality=""):
        now = time.time()
        relative = os.path.join("frames", str(self.session), f"{int(now * 1000)}.jpg")
        full = os.path.join(self.directory, relative)
        os.makedirs(os.path.dirname(full), exist_ok=True)
        with open(full, "wb") as f:
            f.write(jpeg)
        self._db.execute("INSERT INTO frames (session, t, path, bytes, drive, steer, distance_cm, "
                         "label, quality) VALUES (?,?,?,?,?,?,?,?,?)",
                         (self.session, now, relative, len(jpeg), drive, steer, distance_cm,
                          label, quality))
        self.frame_count += 1
        self._frame_bytes += len(jpeg)
        self._prune()

    def _prune(self):
        """Delete the oldest photos once they pass the size limit."""
        while self._frame_bytes > self.frames_max_bytes:
            row = self._db.execute("SELECT rowid, path, bytes FROM frames ORDER BY t LIMIT 1").fetchone()
            if row is None:
                return
            try:
                os.remove(os.path.join(self.directory, row[1]))
            except OSError:
                pass
            self._db.execute("DELETE FROM frames WHERE rowid = ?", (row[0],))
            self.frame_count -= 1
            self._frame_bytes -= row[2]

    def event(self, kind: str, detail: str = ""):
        """Safe from any thread; written at the next commit."""
        self._events.append((time.time(), kind, detail))

    def commit(self):
        while self._events:
            self._db.execute("INSERT INTO events VALUES (?,?,?,?)",
                             (self.session, *self._events.popleft()))
        self._db.commit()

    def close(self):
        if self._db:
            self.commit()
            self._db.close()
            self._db = None

    # --- reading: each call uses its own connection ---
    def _query(self, sql, args=()):
        if not os.path.exists(self.path):
            return []
        db = sqlite3.connect(self.path, timeout=5)
        db.row_factory = sqlite3.Row
        try:
            return [dict(row) for row in db.execute(sql, args)]
        finally:
            db.close()

    def label_run(self, session: int, label: str, quality: str):
        """Relabel a whole past run. Safe from any thread."""
        db = sqlite3.connect(self.path, timeout=5)
        try:
            with db:
                for table in ("samples", "frames"):
                    db.execute(f"UPDATE {table} SET label = ?, quality = ? WHERE session = ?",
                               (label, quality, session))
        finally:
            db.close()

    def sessions(self, limit=50):
        return self._query("""
            SELECT s.id, s.started, MAX(x.t) - s.started AS seconds,
                   SUM(x.drive != 0) / 5.0 AS driving_seconds,
                   (SELECT COUNT(*) FROM frames f WHERE f.session = s.id) AS photos,
                   GROUP_CONCAT(DISTINCT NULLIF(x.label, '')) AS labels,
                   GROUP_CONCAT(DISTINCT NULLIF(x.quality, '')) AS qualities
            FROM sessions s JOIN samples x ON x.session = s.id
            GROUP BY s.id ORDER BY s.started DESC LIMIT ?""", (limit,))

    def series(self, session: int, points=300):
        """One run, averaged into at most `points` time steps."""
        span = self._query("SELECT MIN(t) AS a, MAX(t) AS b FROM samples WHERE session = ?", (session,))
        if not span or span[0]["a"] is None:
            return []
        start, end = span[0]["a"], span[0]["b"]
        width = max(0.2, (end - start) / (points - 1))
        return self._query("""
            SELECT MIN(t) - ? AS at, AVG(distance_cm) AS distance_cm, AVG(battery_v) AS battery_v,
                   AVG(cpu_temp_c) AS cpu_temp_c, AVG(drive) AS drive, AVG(steer) AS steer
            FROM samples WHERE session = ?
            GROUP BY CAST((t - ?) / ? AS INTEGER) ORDER BY at""", (start, session, start, width))
