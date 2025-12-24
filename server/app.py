from __future__ import annotations

import time
import threading
from typing import Optional

from fastapi import FastAPI, WebSocket, WebSocketDisconnect, HTTPException
from fastapi.middleware.cors import CORSMiddleware
from pydantic import BaseModel

from server.picarx_lib import Picarx

app = FastAPI(title="PiCar-X API")

# --- CORS (React dev server) ---
app.add_middleware(
    CORSMiddleware,
    allow_origins=[
        "http://localhost:5173",
        "http://192.168.2.132:5173",
    ],
    allow_credentials=True,
    allow_methods=["*"],
    allow_headers=["*"],
)

# --- Robot singleton ---
robot = Picarx()

# --- single-client control + deadman ---
_lock = threading.Lock()
_controller_ws: Optional[WebSocket] = None
_last_cmd_time = 0.0
DEADMAN_TIMEOUT_S = 0.6  # stop if no cmd within this time

def _deadman_loop():
    global _last_cmd_time
    while True:
        time.sleep(0.1)
        if _controller_ws is None:
            continue
        if time.time() - _last_cmd_time > DEADMAN_TIMEOUT_S:
            try:
                robot.stop()
            except Exception:
                pass

threading.Thread(target=_deadman_loop, daemon=True).start()

# ---------------- HTTP API ----------------

class DriveCmd(BaseModel):
    speed: float  # -100..100

class SteerCmd(BaseModel):
    angle: float  # degrees

class CamCmd(BaseModel):
    pan: float
    tilt: float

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

@app.post("/drive")
def drive(cmd: DriveCmd):
    robot.drive(cmd.speed)
    return {"ok": True}

@app.post("/steer")
def steer(cmd: SteerCmd):
    robot.steer(cmd.angle)
    return {"ok": True}

@app.post("/cam")
def cam(cmd: CamCmd):
    # your wrapper uses cam_pan/cam_tilt (NOT robot.cam)
    robot.cam_pan(cmd.pan)
    robot.cam_tilt(cmd.tilt)
    return {"ok": True}

@app.post("/stop")
def stop():
    robot.stop()
    return {"ok": True}

# ---------------- WebSocket API ----------------
# Expects messages like:
#   {"drive": 40, "steer": -10}
# Optionally:
#   {"drive": 40, "steer": -10, "pan": 0, "tilt": 0}
#
# drive: -100..100
# steer: degrees
#
# It will ACK each message with {"ok": true}
# and will auto-stop on disconnect or deadman timeout.

@app.websocket("/ws")
async def ws_control(ws: WebSocket):
    global _controller_ws, _last_cmd_time

    await ws.accept()

    # Claim exclusive control
    with _lock:
        if _controller_ws is not None:
            await ws.send_json({"ok": False, "error": "Robot already controlled by another client"})
            await ws.close(code=1008)
            return
        _controller_ws = ws
        _last_cmd_time = time.time()

    await ws.send_json({"ok": True, "msg": "control granted"})

    try:
        while True:
            msg = await ws.receive_json()
            _last_cmd_time = time.time()

            # LOG WHAT REACT IS SENDING (this is key)
            print("WS RX:", msg, flush=True)

            # Accept either:
            #   {"drive":..., "steer":...}
            # OR nested:
            #   {"type":"control","data":{"drive":...,"steer":...}}
            if isinstance(msg, dict) and "data" in msg and isinstance(msg["data"], dict):
                payload = msg["data"]
            else:
                payload = msg

            drive_v = float(payload.get("drive", 0.0))
            steer_v = float(payload.get("steer", 0.0))
            pan_v = payload.get("pan", None)
            tilt_v = payload.get("tilt", None)

            # LOG parsed command
            print(f"CMD drive={drive_v:.1f} steer={steer_v:.1f} pan={pan_v} tilt={tilt_v}", flush=True)

            # apply
            robot.steer(steer_v)
            robot.drive(drive_v)

            if pan_v is not None:
                robot.cam_pan(float(pan_v))
            if tilt_v is not None:
                robot.cam_tilt(float(tilt_v))

            await ws.send_json({"ok": True})

    except WebSocketDisconnect:
        print("WS: client disconnected", flush=True)
    except Exception as e:
        print("WS ERROR:", repr(e), flush=True)
        try:
            await ws.send_json({"ok": False, "error": str(e)})
        except Exception:
            pass
    finally:
        # Release control + safety stop
        with _lock:
            if _controller_ws is ws:
                _controller_ws = None
        try:
            robot.stop()
        except Exception:
            pass
        try:
            await ws.close()
        except Exception:
            pass
