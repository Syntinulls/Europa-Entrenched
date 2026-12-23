"""Offline checks. No credentials or network needed."""
import multiprocessing
import sqlite3
import tempfile
import time
import unittest
from contextlib import closing
from pathlib import Path
import limits


def worker(path):
    limits.DB = path
    return limits.request(lambda: (200, time.time()))


class Budget(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.addCleanup(setattr, limits, 'DB', limits.DB)
        limits.DB = Path(folder.name) / 'test.sqlite'

    def test_processes(self):
        with multiprocessing.Pool(2) as pool:
            a, b = sorted(pool.map(worker, [limits.DB] * 2))
            self.assertGreaterEqual(b - a, 3)

    def test_cache_and_caps(self):
        limits.request(lambda: (200, ['hit']), cache_key='search')
        self.assertEqual(limits.request(self.fail, cache_key='search'), ['hit'])
        with closing(sqlite3.connect(limits.DB)) as db:
            with db:
                self.assertEqual(db.execute('SELECT count(*) FROM calls').fetchone()[0], 1)
                db.executemany('INSERT INTO calls(stamp,restricted) VALUES (?,1)',
                               [(time.time(),)] * 449)
            with self.assertRaisesRegex(RuntimeError, 'budget'):
                limits.request(self.fail)
            with db:
                db.executemany('INSERT INTO calls(stamp,restricted) VALUES (?,0)',
                               [(time.time(),)] * 1350)
            with self.assertRaisesRegex(RuntimeError, 'budget'):
                limits.request(self.fail, restricted=False)
            with db:
                db.execute('UPDATE calls SET stamp=0')
                db.execute('UPDATE cache SET stamp=0')
        self.assertEqual(limits.request(lambda: (200, 'fresh'), cache_key='search'), 'fresh')

    def test_stop(self):
        for code in (403, 429):
            limits.DB = limits.DB.with_name(str(code))
            with self.assertRaisesRegex(RuntimeError, str(code)):
                limits.request(lambda: (code, None))
            with self.assertRaisesRegex(RuntimeError, 'paused'):
                limits.request(self.fail)


if __name__ == '__main__':
    unittest.main()
