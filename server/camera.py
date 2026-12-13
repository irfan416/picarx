"""Camera frames from rpicam-vid as separate JPEGs."""
import subprocess
import threading

COMMAND = ["rpicam-vid", "-t", "0", "--nopreview", "--codec", "mjpeg",
           "--width", "640", "--height", "480", "--framerate", "10", "-o", "-"]


def split_jpegs(buffer: bytes):
    """Return (complete frames, unfinished remainder)."""
    frames = []
    while True:
        start = buffer.find(b"\xff\xd8")
        if start < 0:
            return frames, buffer[-1:]  # it may be half of the next marker
        end = buffer.find(b"\xff\xd9", start + 2)
        if end < 0:
            return frames, buffer[start:]
        frames.append(buffer[start:end + 2])
        buffer = buffer[end + 2:]


class Camera:
    """Runs only while somebody is watching."""

    def __init__(self):
        self._lock = threading.Lock()
        self._viewers = 0
        self._process = None
        self._latest = (0, None)

    def open(self):
        with self._lock:
            self._viewers += 1
            if self._process is not None and self._process.poll() is None:
                return
            try:
                self._process = subprocess.Popen(COMMAND, stdout=subprocess.PIPE,
                                                 stderr=subprocess.DEVNULL)
            except OSError as e:
                print("CAMERA: cannot start:", e, flush=True)
                self._process = None
                return
            threading.Thread(target=self._read, args=(self._process,), daemon=True).start()

    def close(self):
        with self._lock:
            self._viewers = max(0, self._viewers - 1)
            if self._viewers:
                return
            process, self._process = self._process, None
            self._latest = (self._latest[0], None)
        if process is not None:
            process.terminate()
            try:
                process.wait(timeout=3)
            except subprocess.TimeoutExpired:
                process.kill()

    def latest(self):
        """(sequence number, JPEG bytes or None)"""
        return self._latest

    def _read(self, process):
        buffer = b""
        while True:
            chunk = process.stdout.read1(65536)
            if not chunk:
                return
            frames, buffer = split_jpegs(buffer + chunk)
            if frames:
                self._latest = (self._latest[0] + 1, frames[-1])
