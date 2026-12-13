"""Obstacle stop and camera frame splitting, with no hardware."""
import unittest

from tests.test_server import server   # installs the fake robot
from server.camera import split_jpegs


class ObstacleStop(unittest.TestCase):
    def tearDown(self):
        server.monitor.update_distance(None)
        server._stop()

    def test_forward_is_blocked_close_to_an_obstacle(self):
        server.monitor.update_distance(10)
        self.assertTrue(server._drive(40, 1))
        self.assertEqual(server.robot.speed, 0)

    def test_backing_away_is_allowed(self):
        server.monitor.update_distance(10)
        self.assertFalse(server._drive(-40, 1))
        self.assertEqual(server.robot.speed, -40)

    def test_moving_car_is_stopped(self):
        server.monitor.update_distance(100)
        server._drive(40, 1)
        server.monitor.update_distance(10)
        server._stop_forward()
        self.assertEqual(server.robot.speed, 0)

    def test_no_echo_does_not_block(self):
        server.monitor.update_distance(None)
        self.assertFalse(server._drive(40, 1))


class Frames(unittest.TestCase):
    def test_split(self):
        one, two = b"\xff\xd8aa\xff\xd9", b"\xff\xd8bb\xff\xd9"
        frames, rest = split_jpegs(b"junk" + one + two + b"\xff\xd8cc")
        self.assertEqual(frames, [one, two])
        self.assertEqual(rest, b"\xff\xd8cc")


if __name__ == "__main__":
    unittest.main()
