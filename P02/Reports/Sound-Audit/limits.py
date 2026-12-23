"""One local queue for all Freesound requests, including CDN previews."""
from contextlib import closing
import hashlib
import json
from pathlib import Path
import sqlite3
import time

DB = Path(__file__).with_name("requests.sqlite")
DAY = 86400


def request(fetch, *, cache_key=None, restricted=True):
    # A separate process lock lets us commit the reservation before sending
    # and still serialize slow requests through the response status check.
    with closing(sqlite3.connect(str(DB) + ".lock", timeout=90)) as lock:
        lock.execute("BEGIN IMMEDIATE")
        with closing(sqlite3.connect(DB)) as db:
            return _run(db, fetch, cache_key, restricted)


def _run(db, fetch, cache_key, restricted):
    db.executescript("""
        CREATE TABLE IF NOT EXISTS calls (stamp REAL, restricted INTEGER, blocked INTEGER DEFAULT 0);
        CREATE TABLE IF NOT EXISTS cache (key TEXT PRIMARY KEY, stamp REAL, data TEXT);
    """)
    cutoff = time.time() - DAY
    with db:
        db.execute("DELETE FROM calls WHERE stamp <= ?", (cutoff,))
        db.execute("DELETE FROM cache WHERE stamp <= ?", (cutoff,))
    if cache_key:
        key = hashlib.sha256(cache_key.encode()).hexdigest()
        hit = db.execute("SELECT data FROM cache WHERE key=?", (key,)).fetchone()
        if hit:
            return json.loads(hit[0])
    total, strict, last, blocked = db.execute(
        "SELECT count(*), sum(restricted), max(stamp), max(blocked) FROM calls"
    ).fetchone()
    if blocked:
        raise RuntimeError("Freesound paused for 24 hours after HTTP 403 or 429")
    if total >= 1800 or (restricted and (strict or 0) >= 450):
        raise RuntimeError("Freesound rolling 24-hour budget exhausted")
    if last is not None:
        if last > time.time():
            raise RuntimeError("Check system clock before contacting Freesound")
        time.sleep(max(0, last + 3 - time.time()))
    with db:
        row = db.execute("INSERT INTO calls(stamp,restricted) VALUES (?,?)",
                         (time.time(), restricted)).lastrowid
    status = None
    try:
        status, data = fetch()
    finally:
        with db:
            db.execute("UPDATE calls SET stamp=?, blocked=? WHERE rowid=?",
                       (time.time(), status in (403, 429), row))
    if status != 200:
        raise RuntimeError(f"Freesound HTTP {status}")
    if cache_key:
        with db:
            db.execute("INSERT INTO cache VALUES (?,?,?)", (key, time.time(), json.dumps(data)))
    return data
