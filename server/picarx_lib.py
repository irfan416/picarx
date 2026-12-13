# server/picarx_lib.py
import os
import ctypes
from ctypes import c_int, c_float

_LIB_PATH = os.path.join(os.path.dirname(__file__), "..", "libpicarx.so")
_LIB_PATH = os.path.abspath(_LIB_PATH)

class Picarx:
    def __init__(self):
        self.lib = ctypes.CDLL(_LIB_PATH)

        # int control_init(void);
        self.lib.control_init.argtypes = []
        self.lib.control_init.restype = c_int

        # void control_close(void);
        self.lib.control_close.argtypes = []
        self.lib.control_close.restype = None

        # int control_stop(void);
        self.lib.control_stop.argtypes = []
        self.lib.control_stop.restype = c_int

        # int control_drive(float);
        self.lib.control_drive.argtypes = [c_float]
        self.lib.control_drive.restype = c_int

        # void control_steer(float);
        self.lib.control_steer.argtypes = [c_float]
        self.lib.control_steer.restype = None

        # void control_cam_pan(float);
        self.lib.control_cam_pan.argtypes = [c_float]
        self.lib.control_cam_pan.restype = None

        # void control_cam_tilt(float);
        self.lib.control_cam_tilt.argtypes = [c_float]
        self.lib.control_cam_tilt.restype = None

        rc = self.lib.control_init()
        if rc != 0:
            raise RuntimeError(f"control_init failed rc={rc}")

    def drive(self, speed: float) -> None:
        if self.lib.control_drive(float(speed)) != 0:
            raise RuntimeError("drive command failed")

    def steer(self, angle: float) -> None:
        self.lib.control_steer(float(angle))

    def cam_pan(self, pan: float) -> None:
        self.lib.control_cam_pan(float(pan))

    def cam_tilt(self, tilt: float) -> None:
        self.lib.control_cam_tilt(float(tilt))

    def cam(self, pan: float, tilt: float) -> None:
        self.cam_pan(pan)
        self.cam_tilt(tilt)

    def stop(self) -> None:
        if self.lib.control_stop() != 0:
            raise RuntimeError("stop command failed")

    def close(self) -> None:
        self.lib.control_close()

    # --- sensors (no movement) ---
    def _sensor(self, name: str):
        read = getattr(self.lib, name)
        read.argtypes = []
        read.restype = ctypes.c_double
        value = read()
        return None if value < 0 else value

    def distance(self):
        """Ultrasonic distance in cm, or None."""
        return self._sensor("sensor_distance_cm")

    def battery(self):
        """Battery voltage, or None."""
        return self._sensor("sensor_battery_v")

    def adc(self, channel: int):
        """Raw Robot HAT ADC value (0..4095), or None. A0..A2 are the line sensors."""
        read = self.lib.sensor_adc
        read.argtypes = [c_int]
        read.restype = ctypes.c_double
        value = read(channel)
        return None if value < 0 else int(value)
