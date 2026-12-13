import os
import tempfile
import time
import unittest

from server.store import Store


class Recording(unittest.TestCase):
    def setUp(self):
        self.dir = tempfile.TemporaryDirectory()
        self.store = Store(self.dir.name, frames_max_bytes=25)
        self.store.open()

    def tearDown(self):
        self.store.close()
        self.dir.cleanup()

    def test_samples_show_up_in_history(self):
        for distance in (30, None, 50):
            self.store.add_sample({"distance_cm": distance, "drive": 20})
        self.store.event("viewer", "connected")
        self.store.commit()
        run = self.store.sessions()[0]
        self.assertAlmostEqual(run["driving_seconds"], 0.6)
        self.assertEqual(run["photos"], 0)
        self.assertTrue(self.store.series(run["id"]))

    def test_oldest_photos_are_removed_at_the_limit(self):
        for _ in range(4):
            time.sleep(0.002)   # file names are milliseconds
            self.store.add_frame(b"x" * 10, 20, 0, 40)
        self.assertEqual(self.store.frame_count, 2)

    def test_unknown_run_is_empty(self):
        self.assertEqual(self.store.series(999), [])


if __name__ == "__main__":
    unittest.main()
