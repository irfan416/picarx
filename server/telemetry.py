"""Reads every sensor in the background, keeps the latest values and records them."""
import glob
import os
import shutil
import subprocess
import threading
import time

from server.store import SAMPLE_FIELDS, Store

STALE_S = 0.5
LOOP_S = 0.1     # distance is read every loop, for the obstacle stop
SAMPLE_S = 0.2   # one row in the database
PHOTO_S = 0.5    # while driving
SLOW_S = 2.0     # values that change slowly or are slow to read
RECORD_PHOTOS = os.environ.get("PICARX_RECORD_PHOTOS", "1") != "0"


def _read(path):
    try:
        with open(path) as f:
            return f.read()
    except OSError:
        return ""


def _vcgencmd(*args):
    """The text after '=' in vcgencmd's answer, or None."""
    try:
        out = subprocess.run(["vcgencmd", *args], capture_output=True, text=True, timeout=2).stdout
        return out.strip().split("=")[1]
    except (OSError, IndexError, subprocess.TimeoutExpired):
        return None


def system_readings(data_dir):
    values = {}
    temp = _read("/sys/class/thermal/thermal_zone0/temp").strip()
    values["cpu_temp_c"] = round(int(temp) / 1000, 1) if temp.isdigit() else None
    values["throttled"] = _vcgencmd("get_throttled")
    supply = _vcgencmd("pmic_read_adc", "EXT5V_V")   # the Pi's 5 V input
    try:
        values["supply_v"] = round(float(supply.rstrip("V")), 3)
    except (AttributeError, ValueError):
        values["supply_v"] = None
    values["cpu_load"] = os.getloadavg()[0] if hasattr(os, "getloadavg") else None
    memory = [line.split() for line in _read("/proc/meminfo").splitlines()]
    values["mem_free_mb"] = next((int(m[1]) // 1024 for m in memory if m[0] == "MemAvailable:"), None)
    try:
        values["disk_free_gb"] = round(shutil.disk_usage(data_dir).free / 1e9, 1)
    except OSError:
        values["disk_free_gb"] = None
    wifi = [line.split() for line in _read("/proc/net/wireless").splitlines() if "wlan0:" in line]
    values["wifi_dbm"] = float(wifi[0][3].rstrip(".")) if wifi else None
    fan = glob.glob("/sys/devices/platform/cooling_fan/hwmon/*/fan1_input")
    speed = _read(fan[0]).strip() if fan else ""
    values["fan_rpm"] = int(speed) if speed.isdigit() else None
    return values


class Monitor:
    def __init__(self, robot, stop_cm: float, store: Store = None):
        self.robot = robot
        self.stop_cm = stop_cm
        self.store = store or Store()
        self.values = {name: None for name in SAMPLE_FIELDS if name not in ("drive", "steer")}
        self.values["photos"] = 0
        self.values["label"] = self.values["quality"] = ""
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

    def set_label(self, label: str, quality: str):
        """Stamped on every reading and photo from now on."""
        self.values["label"], self.values["quality"] = label, quality

    def start(self, on_obstacle, command, latest_frame):
        """command() gives what the motors were told, latest_frame() the camera picture."""
        self._running = True
        self._thread = threading.Thread(target=self._loop, args=(on_obstacle, command, latest_frame),
                                        daemon=True)
        self._thread.start()

    def stop(self):
        self._running = False
        if self._thread:
            self._thread.join(timeout=3)

    def _slow_readings(self):
        battery = self.robot.battery()
        self.values["battery_v"] = None if battery is None else round(battery, 2)
        self.values.update(system_readings(self.store.directory))

    def _loop(self, on_obstacle, command, latest_frame):
        recording = True
        try:
            self.store.open()
        except Exception as e:
            recording = False  # still run the obstacle stop
            print("RECORDER: cannot open the database:", repr(e), flush=True)

        next_sample = next_photo = next_slow = next_commit = 0.0
        photo_seq, was_blocked = 0, False
        while self._running:
            started = time.monotonic()
            try:
                self.update_distance(self.robot.distance())
                blocked = self.obstacle()
                self.values["blocked"] = int(blocked)
                if blocked:
                    on_obstacle()
                if recording and blocked and not was_blocked:
                    self.store.event("obstacle", f"{self.values['distance_cm']} cm")
                was_blocked = blocked

                if started >= next_slow:
                    next_slow = started + SLOW_S
                    self._slow_readings()
                if started >= next_sample:
                    next_sample = started + SAMPLE_S
                    for name, channel in (("line_left", 0), ("line_middle", 1), ("line_right", 2)):
                        self.values[name] = self.robot.adc(channel)
                    if recording:
                        self.store.add_sample({**self.values, **command()})
                if recording and RECORD_PHOTOS and started >= next_photo and command()["drive"] != 0:
                    seq, frame = latest_frame()
                    if frame is not None and seq != photo_seq:
                        next_photo, photo_seq = started + PHOTO_S, seq
                        self.store.add_frame(frame, command()["drive"], command()["steer"],
                                             self.values["distance_cm"], self.values["label"],
                                             self.values["quality"])
                        self.values["photos"] = self.store.frame_count
                if recording and started >= next_commit:
                    next_commit = started + 1.0
                    self.store.commit()
            except Exception as e:
                print("MONITOR:", repr(e), flush=True)
                time.sleep(1)
            time.sleep(max(0.02, LOOP_S - (time.monotonic() - started)))
        if recording:
            self.store.close()
