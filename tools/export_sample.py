"""Export one recorded run as CSV, without photos. Run from the repository root:
python3 tools/export_sample.py [run number] > run.csv
With no number, the run with the most driving is used."""
import csv
import os
import sqlite3
import sys

db = sqlite3.connect(os.path.join(os.environ.get("PICARX_DATA_DIR", "data"), "picarx.db"))
if len(sys.argv) > 1:
    run = int(sys.argv[1])
else:
    run = db.execute("SELECT session FROM samples WHERE drive != 0 "
                     "GROUP BY session ORDER BY COUNT(*) DESC LIMIT 1").fetchone()[0]
start = db.execute("SELECT MIN(t) FROM samples WHERE session = ?", (run,)).fetchone()[0]
rows = db.execute("SELECT * FROM samples WHERE session = ? ORDER BY t", (run,))
out = csv.writer(sys.stdout, lineterminator="\n")
# Clock time is replaced by seconds since the start of the run
out.writerow(["seconds"] + [column[0] for column in rows.description][2:])
for row in rows:
    out.writerow([round(row[1] - start, 2)] + list(row[2:]))
