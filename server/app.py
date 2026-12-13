from __future__ import annotations

import asyncio
import hmac
import math
import os
import signal
import threading
import time
from contextlib import asynccontextmanager
from typing import Optional

from fastapi import Depends, FastAPI, Header, HTTPException, WebSocket, WebSocketDisconnect
from fastapi.middleware.cors import CORSMiddleware
from pydantic import BaseModel, Field

from server.camera import Camera
from server.picarx_lib import Picarx
from server.store import QUALITIES
from server.telemetry import Monitor

# Clients must present this token to move the robot. Without it, nothing moves.
API_TOKEN = os.environ.get("PICARX_API_TOKEN", "")

DEADMAN_TIMEOUT_S = 0.6     # stop if no drive command renews within this time
MAX_DRIVE_DURATION_S = 5.0  # longest single HTTP drive command
AUTH_TIMEOUT_S = 5.0        # time a WebSocket client has to send its token
STOP_DISTANCE_CM = float(os.environ.get("PICARX_STOP_CM", "25"))  # no forward drive closer than this

# --- Robot singleton ---
robot = Picarx()
monitor = Monitor(robot, STOP_DISTANCE_CM)
camera = Camera()
_command = {"drive": 0.0, "steer": 0.0}   # what the motors and wheels were last told

# --- motor watchdog ---
_motor_lock = threading.Lock()
_stop_at: Optional[float] = None  # monotonic time when the motors must stop

def _stop_locked():
    global _stop_at
    _stop_at = time.monotonic()  # if the stop fails, the watchdog retries it
    robot.stop()
    _command["drive"] = 0.0
    _stop_at = None

def _stop():
    with _motor_lock:
        _stop_locked()

def _drive(speed: float, duration: float) -> bool:
    """Returns True if an obstacle blocked the command."""
    global _stop_at
    with _motor_lock:
        blocked = speed > 0 and monitor.obstacle()
        if speed == 0 or blocked:
            _stop_locked()
            return blocked
        _stop_at = time.monotonic() + duration  # arm before moving
        robot.drive(speed)
        _command["drive"] = speed
        return False

def _stop_forward():
    with _motor_lock:
        if _command["drive"] > 0:
            _stop_locked()

def _steer(angle: float):
    robot.steer(angle)
    _command["steer"] = angle

def _watchdog_tick():
    with _motor_lock:
        if _stop_at is not None and time.monotonic() >= _stop_at:
            _stop_locked()

def _watchdog_loop():
    while True:
        time.sleep(0.1)
        try:
            _watchdog_tick()
        except Exception as e:
            print("WATCHDOG: stop failed:", repr(e), flush=True)

threading.Thread(target=_watchdog_loop, daemon=True).start()

# A dropped SSH session sends SIGHUP; treat it as a normal shutdown
if hasattr(signal, "SIGHUP") and threading.current_thread() is threading.main_thread():
    signal.signal(signal.SIGHUP, lambda *_: signal.raise_signal(signal.SIGTERM))

@asynccontextmanager
async def lifespan(app: FastAPI):
    if not API_TOKEN:
        print("WARNING: PICARX_API_TOKEN is not set; movement commands are refused", flush=True)
    monitor.start(_stop_forward, lambda: dict(_command), camera.latest)
    try:
        yield
    finally:
        monitor.stop()
        try:
            _stop()
        finally:
            robot.close()

app = FastAPI(title="PiCar-X API", lifespan=lifespan)

# --- CORS (React dev server) ---
app.add_middleware(
    CORSMiddleware,
    allow_origins=[
        "http://localhost:5173",
    ],
    allow_credentials=True,
    allow_methods=["*"],
    allow_headers=["*"],
)

# --- authentication ---
_controller_lock = threading.Lock()
_controller_ws: Optional[WebSocket] = None

def _token_ok(token) -> bool:
    if not API_TOKEN or not isinstance(token, str):
        return False
    return hmac.compare_digest(token.encode(), API_TOKEN.encode())

def require_token(authorization: str = Header("")):
    if not API_TOKEN:
        raise HTTPException(503, "PICARX_API_TOKEN is not set on the server")
    scheme, _, token = authorization.partition(" ")
    if scheme.lower() != "bearer" or not _token_ok(token):
        raise HTTPException(401, "missing or invalid token")

# ---------------- HTTP API ----------------

class DriveCmd(BaseModel):
    speed: float = Field(allow_inf_nan=False)  # -100..100
    duration: float = Field(DEADMAN_TIMEOUT_S, gt=0, le=MAX_DRIVE_DURATION_S, allow_inf_nan=False)

class SteerCmd(BaseModel):
    angle: float = Field(allow_inf_nan=False)  # degrees

class CamCmd(BaseModel):
    pan: float = Field(allow_inf_nan=False)
    tilt: float = Field(allow_inf_nan=False)

@app.get("/")
def root():
    return {
        "ok": True,
        "msg": "picarx api running",
        "endpoints": {
            "http": ["/drive", "/steer", "/cam", "/stop"],
            "ws": ["/ws"],
            "docs": ["/docs"],
        },
    }

@app.post("/drive", dependencies=[Depends(require_token)])
def drive(cmd: DriveCmd):
    if _controller_ws is not None:
        raise HTTPException(409, "Robot already controlled by another client")
    blocked = _drive(cmd.speed, cmd.duration)
    return {"ok": True, "blocked": blocked}

@app.post("/steer", dependencies=[Depends(require_token)])
def steer(cmd: SteerCmd):
    _steer(cmd.angle)
    return {"ok": True}

@app.post("/cam", dependencies=[Depends(require_token)])
def cam(cmd: CamCmd):
    # your wrapper uses cam_pan/cam_tilt (NOT robot.cam)
    robot.cam_pan(cmd.pan)
    robot.cam_tilt(cmd.tilt)
    return {"ok": True}

# No token on purpose: anyone may stop the robot
@app.post("/stop")
def stop():
    _stop()
    return {"ok": True}

# ---------------- WebSocket API ----------------
# The first message must be {"token": "..."}. After "control granted":
#   {"drive": 40, "steer": -10}
# Optionally:
#   {"drive": 40, "steer": -10, "pan": 0, "tilt": 0}
#
# drive: -100..100
# steer: degrees
#
# It will ACK each message with {"ok": true}
# and will auto-stop on disconnect or deadman timeout.

def _finite(value) -> float:
    number = float(value)
    if not math.isfinite(number):
        raise ValueError(f"not a finite number: {value!r}")
    return number

async def _reject(ws: WebSocket, error: str):
    await ws.send_json({"ok": False, "error": error})
    await ws.close(code=1008)

@app.websocket("/ws")
async def ws_control(ws: WebSocket):
    global _controller_ws

    await ws.accept()

    # Authenticate before the client can claim control
    try:
        hello = await asyncio.wait_for(ws.receive_json(), AUTH_TIMEOUT_S)
    except WebSocketDisconnect:
        return
    except Exception:
        hello = None
    if not (isinstance(hello, dict) and _token_ok(hello.get("token"))):
        await _reject(ws, "invalid token")
        return

    # Claim exclusive control
    with _controller_lock:
        busy = _controller_ws is not None
        if not busy:
            _controller_ws = ws
    if busy:
        await _reject(ws, "Robot already controlled by another client")
        return

    try:
        camera.open()  # photos are recorded while driving
        monitor.store.event("control", "connected")
        await ws.send_json({"ok": True, "msg": "control granted"})

        last = None
        while True:
            msg = await ws.receive_json()


            # Accept either:
            #   {"drive":..., "steer":...}
            # OR nested:
            #   {"type":"control","data":{"drive":...,"steer":...}}
            if isinstance(msg, dict) and "data" in msg and isinstance(msg["data"], dict):
                payload = msg["data"]
            else:
                payload = msg

            # Validate everything before moving anything
            drive_v = _finite(payload.get("drive", 0.0))
            steer_v = _finite(payload.get("steer", 0.0))
            pan_v = payload.get("pan", None)
            tilt_v = payload.get("tilt", None)
            pan_v = None if pan_v is None else _finite(pan_v)
            tilt_v = None if tilt_v is None else _finite(tilt_v)


            # apply
            # Log changes only: the page sends 20 messages a second
            if (drive_v, steer_v) != last:
                last = (drive_v, steer_v)
                print(f"CMD drive={drive_v:.1f} steer={steer_v:.1f}", flush=True)

            _steer(steer_v)
            blocked = _drive(drive_v, DEADMAN_TIMEOUT_S)

            if pan_v is not None:
                robot.cam_pan(pan_v)
            if tilt_v is not None:
                robot.cam_tilt(tilt_v)

            await ws.send_json({"ok": True, "blocked": blocked})

    except WebSocketDisconnect:
        print("WS: client disconnected", flush=True)
    except Exception as e:
        print("WS ERROR:", repr(e), flush=True)
        monitor.store.event("error", repr(e))
        try:
            await ws.send_json({"ok": False, "error": str(e)})
        except Exception:
            pass
    finally:
        camera.close()
        monitor.store.event("control", "disconnected")
        # Safety stop + release control
        try:
            _stop()
        except Exception as e:
            print("WS: stop failed, watchdog will retry:", repr(e), flush=True)
        with _controller_lock:
            if _controller_ws is ws:
                _controller_ws = None
        try:
            await ws.close()
        except Exception:
            pass

# ---------------- Dashboard stream (read only) ----------------
# First message {"token": "..."}. The server then sends JSON readings as text
# messages and camera frames as binary JPEG messages. Nothing can be moved here.

@app.websocket("/ws/view")
async def ws_view(ws: WebSocket):
    await ws.accept()
    try:
        hello = await asyncio.wait_for(ws.receive_json(), AUTH_TIMEOUT_S)
    except WebSocketDisconnect:
        return
    except Exception:
        hello = None
    if not (isinstance(hello, dict) and _token_ok(hello.get("token"))):
        await _reject(ws, "invalid token")
        return

    camera.open()
    try:
        sent, tick = 0, 0
        while True:
            seq, frame = camera.latest()
            if frame is not None and seq != sent:
                sent = seq
                await ws.send_bytes(frame)
            if tick % 2 == 0:
                await ws.send_json({"ok": True, **monitor.values, **_command,
                                    "stop_cm": STOP_DISTANCE_CM, "obstacle": monitor.obstacle()})
            tick += 1
            await asyncio.sleep(0.1)
    except Exception:
        pass  # the viewer went away
    finally:
        camera.close()

# ---------------- Recorded data (readings and labels; nothing moves) ----------------
# First message {"token": "..."}, then {"get": "sessions"} or
# {"get": "series", "session": 3}. To label what is being recorded now, send
# {"set": "label", "label": "kitchen", "quality": "good"}; add "session" to
# relabel a past run instead.

@app.websocket("/ws/history")
async def ws_history(ws: WebSocket):
    await ws.accept()
    try:
        hello = await asyncio.wait_for(ws.receive_json(), AUTH_TIMEOUT_S)
    except WebSocketDisconnect:
        return
    except Exception:
        hello = None
    if not (isinstance(hello, dict) and _token_ok(hello.get("token"))):
        await _reject(ws, "invalid token")
        return

    try:
        while True:
            request = await ws.receive_json()
            if request.get("set") == "label":
                label = str(request.get("label", "")).strip()[:60]
                quality = request.get("quality", "")
                if quality not in QUALITIES:
                    quality = ""
                if request.get("session") is None:
                    monitor.set_label(label, quality)
                    monitor.store.event("label", f"{label} {quality}".strip())
                else:
                    await asyncio.to_thread(monitor.store.label_run,
                                            int(request["session"]), label, quality)
                await ws.send_json({"ok": True, "saved": True})
            elif request.get("get") == "series":
                session = int(request.get("session", 0))
                rows = await asyncio.to_thread(monitor.store.series, session)
                await ws.send_json({"ok": True, "session": session, "series": rows})
            else:
                rows = await asyncio.to_thread(monitor.store.sessions)
                await ws.send_json({"ok": True, "sessions": rows})
    except WebSocketDisconnect:
        return
    except Exception as e:
        print("HISTORY ERROR:", repr(e), flush=True)
        await ws.close()
