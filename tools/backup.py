"""Make a consistent copy of the database while the server is running.
Run on the Pi from the repository root: python3 tools/backup.py"""
import os
import sqlite3

data = os.environ.get("PICARX_DATA_DIR", "data")
source = sqlite3.connect(os.path.join(data, "picarx.db"))
copy = sqlite3.connect(os.path.join(data, "backup.db"))
source.backup(copy)
print("samples:", copy.execute("SELECT COUNT(*) FROM samples").fetchone()[0],
      " photos:", copy.execute("SELECT COUNT(*) FROM frames").fetchone()[0])
copy.close()
source.close()
