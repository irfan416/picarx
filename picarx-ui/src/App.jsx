import { useEffect, useRef, useState } from "react";
import "./App.css";
import Dashboard from "./Dashboard.jsx";

// Defaults to the machine serving this page; override with VITE_WS_URL
const WS_URL =
  import.meta.env.VITE_WS_URL || `ws://${window.location.hostname}:8000/ws`;

function clamp(x, lo, hi) {
  return Math.max(lo, Math.min(hi, x));
}

export default function App() {
  const wsRef = useRef(null);
  const sendTimer = useRef(null);

  const [status, setStatus] = useState("disconnected");
  const [drive, setDrive] = useState(0); // -100..100
  const [steer, setSteer] = useState(0); // -30..30
  const [connected, setConnected] = useState(false);
  const [token, setToken] = useState(""); // kept in memory only

  // ✅ refs that ALWAYS contain latest values (fixes stale closure)
  const driveRef = useRef(0);
  const steerRef = useRef(0);

  useEffect(() => {
    driveRef.current = drive;
  }, [drive]);

  useEffect(() => {
    steerRef.current = steer;
  }, [steer]);

  // joystick state
  const joyRef = useRef(null);
  const [joy, setJoy] = useState({ x: 0, y: 0, active: false });

  function startSending() {
    if (sendTimer.current) clearInterval(sendTimer.current);

    // 20Hz send rate (deadman-friendly)
    sendTimer.current = setInterval(() => {
      const ws = wsRef.current;
      if (!ws || ws.readyState !== WebSocket.OPEN) return;

      const payload = {
        drive: driveRef.current,
        steer: steerRef.current,
      };

      ws.send(JSON.stringify(payload));
    }, 50);
  }

  function stopSending() {
    if (sendTimer.current) clearInterval(sendTimer.current);
    sendTimer.current = null;
  }

  function connect() {
    // also ignore clicks while a connection is still opening
    const state = wsRef.current?.readyState;
    if (state === WebSocket.CONNECTING || state === WebSocket.OPEN) return;

    setStatus("connecting...");
    const ws = new WebSocket(WS_URL);
    wsRef.current = ws;

    ws.onopen = () => {
      console.log("WS open");
      ws.send(JSON.stringify({ token }));
      setStatus("connected (waiting for control...)");
    };

    ws.onclose = (e) => {
      console.log("WS close:", e.code, e.reason);
      if (wsRef.current !== ws) return; // an older socket, already replaced
      setStatus((s) => (s.startsWith("error:") ? s : "disconnected"));
      setConnected(false);
      stopSending();
      wsRef.current = null;
    };

    ws.onerror = (e) => {
      console.log("WS error:", e);
      setStatus("error");
    };

    ws.onmessage = (ev) => {
      try {
        const msg = JSON.parse(ev.data);

        // ✅ server sends: {"ok": true, "msg": "control granted"}
        if (msg.ok === true && msg.msg === "control granted") {
          setConnected(true);
          setStatus("control granted ✅");
          startSending();
        }

        if (msg.ok === false && msg.error) {
          setStatus(`error: ${msg.error}`);
        }
      } catch {}
    };
  }

  function disconnect() {
    stopSending();
    if (wsRef.current) wsRef.current.close();
    wsRef.current = null;
    setConnected(false);
    setStatus("disconnected");
  }

  // map joystick (x,y) -> steer/drive
  useEffect(() => {
    const newSteer = clamp(joy.x * 30, -30, 30);
    const newDrive = clamp(-joy.y * 100, -100, 100); // up = forward
    setSteer(Math.round(newSteer));
    setDrive(Math.round(newDrive));
  }, [joy]);

  // joystick pointer handlers
  function onPointerDown(e) {
    e.preventDefault();
    joyRef.current.setPointerCapture(e.pointerId);
    setJoy((j) => ({ ...j, active: true }));
    updateJoy(e);
  }

  function onPointerMove(e) {
    if (!joy.active) return;
    updateJoy(e);
  }

  function onPointerUp() {
    // snap to center
    setJoy({ x: 0, y: 0, active: false });
  }

  function updateJoy(e) {
    const rect = joyRef.current.getBoundingClientRect();
    const cx = rect.left + rect.width / 2;
    const cy = rect.top + rect.height / 2;

    const dx = e.clientX - cx;
    const dy = e.clientY - cy;

    const maxR = Math.min(rect.width, rect.height) * 0.4;
    const x = clamp(dx / maxR, -1, 1);
    const y = clamp(dy / maxR, -1, 1);

    setJoy({ x, y, active: true });
  }

  return (
    <div style={{ padding: 16, fontFamily: "system-ui" }}>
      <h2>PicarX Controller</h2>

      <div style={{ display: "flex", gap: 12, alignItems: "center", flexWrap: "wrap" }}>
        <input
          type="password"
          placeholder="API token"
          value={token}
          onChange={(e) => setToken(e.target.value)}
        />
        <button onClick={connect}>Connect</button>
        <button onClick={disconnect}>Disconnect</button>
        <button onClick={() => { setDrive(0); setSteer(0); setJoy({ x: 0, y: 0, active: false }); }}>
          Center
        </button>
        <div>Status: <b>{status}</b></div>
      </div>

      <div style={{ marginTop: 12 }}>
        <div>Drive: <b>{drive}</b> | Steer: <b>{steer}</b></div>
      </div>

      <div
        ref={joyRef}
        onPointerDown={onPointerDown}
        onPointerMove={onPointerMove}
        onPointerUp={onPointerUp}
        onPointerCancel={onPointerUp}
        style={{
          marginTop: 20,
          width: 280,
          height: 280,
          borderRadius: 24,
          border: "2px solid #999",
          touchAction: "none",
          position: "relative",
          userSelect: "none",
        }}
      >
        <div
          style={{
            position: "absolute",
            left: "50%",
            top: "50%",
            width: 18,
            height: 18,
            borderRadius: 9,
            transform: "translate(-50%, -50%)",
            background: "#999",
          }}
        />
        <div
          style={{
            position: "absolute",
            left: `calc(50% + ${joy.x * 110}px)`,
            top: `calc(50% + ${joy.y * 110}px)`,
            width: 70,
            height: 70,
            borderRadius: 18,
            transform: "translate(-50%, -50%)",
            background: connected ? "#4ade80" : "#f87171",
            opacity: 0.9,
          }}
        />
      </div>

      <p style={{ marginTop: 16, opacity: 0.8 }}>
        Tip: if you disconnect or your phone sleeps, the robot auto-stops (deadman).
      </p>

      <Dashboard token={token} />
    </div>
  );
}
