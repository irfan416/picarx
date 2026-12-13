import { useEffect, useRef, useState } from "react";
import "./App.css";
import Dashboard from "./Dashboard.jsx";
import History from "./History.jsx";
import Joystick from "./Joystick.jsx";
import Labels from "./Labels.jsx";
import { saveLabel } from "./label.js";
import { HISTORY, status } from "./readings.js";

// Defaults to the machine serving this page; override with VITE_WS_URL
const WS_URL =
  import.meta.env.VITE_WS_URL || `ws://${window.location.hostname}:8000/ws`;

export default function App() {
  const controlRef = useRef(null);
  const viewRef = useRef(null);
  const sendTimer = useRef(null);
  const command = useRef({ drive: 0, steer: 0 });
  const imageRef = useRef(null);

  const [token, setToken] = useState(""); // kept in memory only
  const [view, setView] = useState("closed"); // video and readings
  const [control, setControl] = useState("closed"); // driving
  const [error, setError] = useState("");
  const [data, setData] = useState(null);
  const [samples, setSamples] = useState([]);
  const [hasVideo, setHasVideo] = useState(false);
  const [shown, setShown] = useState({ drive: 0, steer: 0 });
  const [tab, setTab] = useState("drive");

  useEffect(() => () => {
    clearInterval(sendTimer.current);
    controlRef.current?.close();
    viewRef.current?.close();
  }, []);

  function openView() {
    if (viewRef.current) return;
    setView("connecting");
    const ws = new WebSocket(`${WS_URL}/view`);
    viewRef.current = ws;
    ws.onopen = () => ws.send(JSON.stringify({ token }));
    ws.onmessage = (ev) => {
      if (typeof ev.data !== "string") {
        const img = imageRef.current;
        if (!img) return;
        const old = img.src;
        img.src = URL.createObjectURL(new Blob([ev.data], { type: "image/jpeg" }));
        if (old.startsWith("blob:")) URL.revokeObjectURL(old);
        setHasVideo(true);
        return;
      }
      const msg = JSON.parse(ev.data);
      if (msg.ok === false) return setError(msg.error);
      setView("live");
      setData(msg);
      setSamples((s) => [...s.slice(-(HISTORY - 1)), msg.distance_cm]);
    };
    ws.onclose = () => {
      if (viewRef.current !== ws) return;
      viewRef.current = null;
      setView("closed");
      setHasVideo(false);
      setData(null); // never show old readings as current
    };
  }

  function openControl() {
    if (controlRef.current) return;
    setControl("connecting");
    const ws = new WebSocket(WS_URL);
    controlRef.current = ws;
    ws.onopen = () => ws.send(JSON.stringify({ token }));
    ws.onmessage = (ev) => {
      const msg = JSON.parse(ev.data);
      if (msg.ok === false) return setError(msg.error);
      if (msg.msg === "control granted") {
        setControl("live");
        clearInterval(sendTimer.current);
        // 20 messages a second; the server stops the car if they stop arriving
        sendTimer.current = setInterval(() => {
          if (ws.readyState === WebSocket.OPEN) ws.send(JSON.stringify(command.current));
        }, 50);
      }
    };
    ws.onclose = () => {
      if (controlRef.current !== ws) return;
      clearInterval(sendTimer.current);
      controlRef.current = null;
      setControl("closed");
    };
  }

  function connect(e) {
    e?.preventDefault();
    setError("");
    openView();
    openControl();
  }

  function disconnect() {
    clearInterval(sendTimer.current);
    for (const ref of [controlRef, viewRef]) {
      const ws = ref.current;
      ref.current = null;
      ws?.close();
    }
    setControl("closed");
    setView("closed");
    setData(null);
    setHasVideo(false);
  }

  function steerTo(x, y) {
    command.current = { drive: Math.round(-y * 100) || 0, steer: Math.round(x * 30) || 0 };
    setShown(command.current);
  }

  const stopCm = data?.stop_cm ?? 25;
  const s = status(data?.distance_cm ?? null, stopCm);
  const connected = view === "live" || control === "live";

  if (!connected) {
    return (
      <div className="app">
        <form className="login" onSubmit={connect}>
          <h1>PiCar-X</h1>
          {/* lets the iPhone offer to remember the token */}
          <input className="hidden-user" name="username" autoComplete="username" value="picarx" readOnly />
          <input type="password" name="password" autoComplete="current-password"
            placeholder="Access token" value={token} onChange={(e) => setToken(e.target.value)} />
          <button className="primary" type="submit">
            {view === "connecting" ? "Connecting…" : "Connect"}
          </button>
          {error && <div role="alert">■ {error}</div>}
        </form>
      </div>
    );
  }

  return (
    <div className="app">
      <header>
        <span>{view === "live" ? "● Live" : "○ No data"}</span>
        <span>{data?.battery_v ?? "–"} V</span>
        <span>{data?.cpu_temp_c ?? "–"} °C</span>
        <span className="spacer" />
        <button onClick={disconnect}>Disconnect</button>
      </header>

      <main>
        <div className={tab === "drive" ? "drive" : "hidden"}>
          <div className="video">
            <img ref={imageRef} alt="Camera view from the car" className={hasVideo ? "" : "hidden"} />
            {!hasVideo && <div className="empty">Waiting for camera</div>}
            <div className="chip" style={{ color: s.color }}>
              {s.icon} {data?.distance_cm == null ? "no echo" : `${data.distance_cm} cm`}
            </div>
            {data?.obstacle && <div className="blocked">■ Obstacle: forward is blocked</div>}
          </div>
          <Labels label={data?.label ?? ""} quality={data?.quality ?? ""}
            onSave={async (label, quality) => {
              if (!(await saveLabel(WS_URL, token, label, quality))) setError("label was not saved");
              else setError("");
            }} />
          <div className="pad-area">
            <Joystick disabled={control !== "live"} onChange={steerTo} />
            {control === "live" ? (
              <div className="readout">
                <span>Drive {shown.drive}%</span>
                <span>Steer {shown.steer}°</span>
                {error && <span role="alert">■ {error}</span>}
              </div>
            ) : (
              <>
                <div role="alert">{error || "Not able to drive yet"}</div>
                <button onClick={() => { setError(""); openControl(); }}>Try driving again</button>
              </>
            )}
            {view === "closed" && <button onClick={openView}>Reconnect video</button>}
          </div>
        </div>
        <div className={tab === "data" ? "" : "hidden"}>
          <Dashboard data={data} samples={samples} />
        </div>
        {tab === "history" && <History url={WS_URL} token={token} />}
      </main>

      <nav role="tablist">
        {[["drive", "Drive"], ["data", "Data"], ["history", "History"]].map(([name, label]) => (
          <button key={name} role="tab" aria-selected={tab === name}
            onClick={() => { steerTo(0, 0); setTab(name); }}>
            {label}
          </button>
        ))}
      </nav>
    </div>
  );
}
