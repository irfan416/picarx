"""Reads the sensors in the background, keeps the latest values and logs them."""
import json
import logging
import logging.handlers
import os
import subprocess
import threading
import time

LOG_PATH = os.path.join(os.path.dirname(__file__), "..", "data", "telemetry.jsonl")
STALE_S = 0.5


def _cpu_temp():
    try:
        with open("/sys/class/thermal/thermal_zone0/temp") as f:
            return round(int(f.read()) / 1000, 1)
    except (OSError, ValueError):
        return None


def _throttled():
    try:
        out = subprocess.run(["vcgencmd", "get_throttled"], capture_output=True,
                             text=True, timeout=2).stdout
        return out.strip().split("=")[1]
    except (OSError, IndexError, subprocess.TimeoutExpired):
        return None


class Monitor:
    def __init__(self, robot, stop_cm: float):
        self.robot = robot
        self.stop_cm = stop_cm
        self.values = {"distance_cm": None, "battery_v": None,
                       "cpu_temp_c": None, "throttled": None}
        self._distance_at = 0.0
        self._running = False
        self._thread = None

    def obstacle(self) -> bool:
        """True when something was just measured closer than the limit."""
        distance = self.values["distance_cm"]
        fresh = time.monotonic() - self._distance_at < STALE_S
        return fresh and distance is not None and distance < self.stop_cm

    def update_distance(self, distance):
        self.values["distance_cm"] = None if distance is None else round(distance, 1)
        self._distance_at = time.monotonic()

    def start(self, on_obstacle, extra):
        """extra() gives the current command, so it is logged with the readings."""
        self._running = True
        self._thread = threading.Thread(target=self._loop, args=(on_obstacle, extra), daemon=True)
        self._thread.start()

    def stop(self):
        self._running = False
        if self._thread:
            self._thread.join(timeout=3)

    def _loop(self, on_obstacle, extra):
        os.makedirs(os.path.dirname(LOG_PATH), exist_ok=True)
        log = logging.getLogger("picarx.telemetry")
        log.setLevel(logging.INFO)
        log.propagate = False
        # At most 4 files of 2 MB
        handler = logging.handlers.RotatingFileHandler(LOG_PATH, maxBytes=2_000_000, backupCount=3)
        log.addHandler(handler)
        tick = 0
        try:
            while self._running:
                try:
                    self.update_distance(self.robot.distance())
                    if self.obstacle():
                        on_obstacle()
                    if tick % 20 == 0:          # every 2 s
                        battery = self.robot.battery()
                        self.values["battery_v"] = None if battery is None else round(battery, 2)
                        self.values["cpu_temp_c"] = _cpu_temp()
                        self.values["throttled"] = _throttled()
                    if tick % 10 == 0:          # every 1 s
                        log.info(json.dumps({"time": round(time.time(), 1), **self.values, **extra()}))
                except Exception as e:
                    print("MONITOR:", repr(e), flush=True)
                    time.sleep(1)
                tick += 1
                time.sleep(0.1)
        finally:
            log.removeHandler(handler)
            handler.close()
