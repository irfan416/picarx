"""Server safety tests with a fake robot. Run from the repository root:

    python -m unittest discover -s tests
"""
import asyncio
import sys
import time
import types
import unittest


class FakeRobot:
    def __init__(self):
        self.speed = 0.0
        self.fail_stop = False

    def drive(self, speed):
        self.speed = speed

    def stop(self):
        if self.fail_stop:
            raise RuntimeError("stop command failed")
        self.speed = 0.0

    def steer(self, angle): pass
    def cam_pan(self, pan): pass
    def cam_tilt(self, tilt): pass
    def distance(self): return None
    def battery(self): return None
    def adc(self, channel): return None
    def close(self): pass


fake_module = types.ModuleType("server.picarx_lib")
fake_module.Picarx = FakeRobot
sys.modules["server.picarx_lib"] = fake_module

from fastapi import HTTPException, WebSocketDisconnect  # noqa: E402
from pydantic import ValidationError  # noqa: E402

from server import app as server  # noqa: E402

# Tests must not start the real camera
server.camera = types.SimpleNamespace(open=lambda: None, close=lambda: None,
                                      latest=lambda: (0, None))

TOKEN = "test-only-token"


class FakeSocket:
    def __init__(self, *incoming):
        self.incoming = list(incoming)
        self.sent = []
        self.speeds = []

    async def accept(self): pass
    async def close(self, code=1000): pass

    async def send_json(self, message):
        self.sent.append(message)
        self.speeds.append(server.robot.speed)

    async def receive_json(self):
        if not self.incoming:
            raise WebSocketDisconnect()
        return self.incoming.pop(0)


class SafetyTests(unittest.TestCase):
    def setUp(self):
        server.API_TOKEN = TOKEN
        server.robot.fail_stop = False
        server._stop()

    def test_http_drive_stops_by_itself(self):
        server.drive(server.DriveCmd(speed=40, duration=0.2))
        self.assertEqual(server.robot.speed, 40)
        time.sleep(0.6)
        self.assertEqual(server.robot.speed, 0)

    def test_watchdog_retries_a_failed_stop(self):
        server.drive(server.DriveCmd(speed=40, duration=0.1))
        server.robot.fail_stop = True
        time.sleep(0.4)
        self.assertEqual(server.robot.speed, 40)
        server.robot.fail_stop = False
        time.sleep(0.4)
        self.assertEqual(server.robot.speed, 0)

    def test_bad_numbers_are_rejected(self):
        for bad in (float("nan"), float("inf")):
            with self.assertRaises(ValidationError):
                server.DriveCmd(speed=bad)
        with self.assertRaises(ValidationError):
            server.DriveCmd(speed=10, duration=60)

    def test_http_needs_token(self):
        server.require_token(f"Bearer {TOKEN}")
        for header in ("", "Bearer wrong", TOKEN):
            with self.assertRaises(HTTPException) as caught:
                server.require_token(header)
            self.assertEqual(caught.exception.status_code, 401)

    def test_nothing_moves_without_a_configured_token(self):
        server.API_TOKEN = ""
        with self.assertRaises(HTTPException) as caught:
            server.require_token("Bearer ")
        self.assertEqual(caught.exception.status_code, 503)
        ws = FakeSocket({"token": ""}, {"drive": 50})
        asyncio.run(server.ws_control(ws))
        self.assertEqual(ws.sent[0]["ok"], False)
        self.assertEqual(max(ws.speeds), 0)

    def test_websocket_rejects_wrong_token(self):
        ws = FakeSocket({"token": "wrong"}, {"drive": 50})
        asyncio.run(server.ws_control(ws))
        self.assertEqual(ws.sent, [{"ok": False, "error": "invalid token"}])
        self.assertIsNone(server._controller_ws)

    def test_websocket_drives_then_stops_on_disconnect(self):
        ws = FakeSocket({"token": TOKEN}, {"drive": 50, "steer": 0})
        asyncio.run(server.ws_control(ws))
        self.assertIn(50, ws.speeds)
        self.assertEqual(server.robot.speed, 0)
        self.assertIsNone(server._controller_ws)

    def test_websocket_nan_does_not_move(self):
        ws = FakeSocket({"token": TOKEN}, {"drive": "nan"})
        asyncio.run(server.ws_control(ws))
        self.assertEqual(ws.sent[-1]["ok"], False)
        self.assertEqual(max(ws.speeds), 0)


if __name__ == "__main__":
    unittest.main()
