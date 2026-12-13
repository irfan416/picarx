import { useEffect, useRef, useState } from "react";

const VIEW_URL = `${
  import.meta.env.VITE_WS_URL || `ws://${window.location.hostname}:8000/ws`
}/view`;

const HISTORY = 300; // 60 s at 5 readings a second
const RANGE_CM = 200; // farthest distance drawn
const BLUE = "#3987e5";
const GOOD = "#0ca30c";
const WARN = "#fab219";
const CRITICAL = "#d03b3b";
const EDGE = "1px solid rgba(128,128,128,0.35)";

function status(cm, stopCm) {
  if (cm == null) return { color: "gray", label: "no echo", icon: "○" };
  if (cm < stopCm) return { color: CRITICAL, label: "too close", icon: "■" };
  if (cm < stopCm * 2) return { color: WARN, label: "near", icon: "▲" };
  return { color: GOOD, label: "clear", icon: "●" };
}

function Tile({ label, value, unit, note }) {
  return (
    <div style={{ border: EDGE, borderRadius: 12, padding: "10px 14px", textAlign: "left" }}>
      <div style={{ opacity: 0.7, fontSize: 13 }}>{label}</div>
      <div style={{ fontSize: 26, fontWeight: 600 }}>
        {value ?? "–"}
        {value != null && unit && <span style={{ fontSize: 14, opacity: 0.7 }}> {unit}</span>}
      </div>
      {note && <div style={{ fontSize: 13 }}>{note}</div>}
    </div>
  );
}

// The sensor is fixed and sees one narrow cone, so only "ahead" is drawn
function Sonar({ cm, stopCm }) {
  const origin = { x: 150, y: 190 };
  const radius = (d) => (Math.min(d, RANGE_CM) / RANGE_CM) * 170;
  const arc = (r) => {
    const half = (15 * Math.PI) / 180;
    const dx = r * Math.sin(half);
    const dy = r * Math.cos(half);
    return `M ${origin.x - dx} ${origin.y - dy} A ${r} ${r} 0 0 1 ${origin.x + dx} ${origin.y - dy}`;
  };
  const s = status(cm, stopCm);
  return (
    <svg viewBox="0 0 300 220" style={{ width: "100%", maxWidth: 320 }} role="img"
      aria-label={cm == null ? "No echo ahead" : `Obstacle ${cm} centimetres ahead, ${s.label}`}>
      <path d={`${arc(170)} L ${origin.x} ${origin.y} Z`} fill={BLUE} opacity="0.12" />
      {[50, 100, 150, 200].map((d) => (
        <g key={d}>
          <path d={arc(radius(d))} fill="none" stroke="gray" opacity="0.4" />
          <text x={origin.x + radius(d) * 0.26 + 6} y={origin.y - radius(d) * 0.97 + 4}
            fontSize="10" fill="currentColor" opacity="0.6">{d} cm</text>
        </g>
      ))}
      <path d={arc(radius(stopCm))} fill="none" stroke={CRITICAL} strokeDasharray="4 3" strokeWidth="2" />
      {cm != null && cm <= RANGE_CM && (
        <path d={arc(radius(cm))} fill="none" stroke={s.color} strokeWidth="6" strokeLinecap="round" />
      )}
      <rect x={origin.x - 14} y={origin.y} width="28" height="20" rx="5" fill="gray" />
      <text x="150" y="16" textAnchor="middle" fontSize="14" fill="currentColor">
        {s.icon} {cm == null ? "no echo" : `${cm} cm, ${s.label}`}
      </text>
    </svg>
  );
}

function History({ samples, stopCm }) {
  const [hover, setHover] = useState(null);
  const x = (i) => 34 + (i / (HISTORY - 1)) * 560;
  const y = (cm) => 120 - (Math.min(cm, RANGE_CM) / RANGE_CM) * 110;
  const offset = HISTORY - samples.length;
  let path = "";
  samples.forEach((cm, i) => {
    if (cm == null) return;
    path += `${i === 0 || samples[i - 1] == null ? "M" : "L"}${x(i + offset)} ${y(cm)} `;
  });
  function onMove(e) {
    const rect = e.currentTarget.getBoundingClientRect();
    const px = ((e.clientX - rect.left) / rect.width) * 600;
    const i = Math.round(((px - 34) / 560) * (HISTORY - 1)) - offset;
    setHover(i >= 0 && i < samples.length ? i : null);
  }
  const shown = hover != null ? samples[hover] : null;
  return (
    <div style={{ textAlign: "left" }}>
      <div style={{ fontSize: 13, opacity: 0.7 }}>Distance ahead, last 60 seconds (cm)</div>
      <svg viewBox="0 0 600 140" style={{ width: "100%" }} onPointerMove={onMove}
        onPointerLeave={() => setHover(null)}>
        {[0, 100, 200].map((d) => (
          <g key={d}>
            <line x1="34" x2="594" y1={y(d)} y2={y(d)} stroke="gray" opacity="0.3" />
            <text x="28" y={y(d) + 4} textAnchor="end" fontSize="11" fill="currentColor" opacity="0.6">{d}</text>
          </g>
        ))}
        <line x1="34" x2="594" y1={y(stopCm)} y2={y(stopCm)} stroke={CRITICAL} strokeDasharray="4 3" />
        <text x="594" y={y(stopCm) - 4} textAnchor="end" fontSize="11" fill="currentColor">stop line {stopCm}</text>
        <path d={path} fill="none" stroke={BLUE} strokeWidth="2" />
        <text x="34" y="136" fontSize="11" fill="currentColor" opacity="0.6">60 s ago</text>
        <text x="594" y="136" textAnchor="end" fontSize="11" fill="currentColor" opacity="0.6">now</text>
        {hover != null && (
          <g>
            <line x1={x(hover + offset)} x2={x(hover + offset)} y1="10" y2="120" stroke="gray" />
            {shown != null && <circle cx={x(hover + offset)} cy={y(shown)} r="4" fill={BLUE} />}
            <text x={Math.min(x(hover + offset) + 6, 500)} y="18" fontSize="12" fill="currentColor">
              {shown == null ? "no echo" : `${shown} cm`}, {((samples.length - 1 - hover) / 5).toFixed(0)} s ago
            </text>
          </g>
        )}
      </svg>
      <details>
        <summary style={{ fontSize: 13 }}>Last 10 readings as a table</summary>
        <table style={{ fontVariantNumeric: "tabular-nums" }}>
          <tbody>
            {samples.slice(-10).reverse().map((cm, i) => (
              <tr key={i}><td>{(i / 5).toFixed(1)} s ago</td><td>{cm == null ? "no echo" : `${cm} cm`}</td></tr>
            ))}
          </tbody>
        </table>
      </details>
    </div>
  );
}

export default function Dashboard({ token }) {
  const socketRef = useRef(null);
  const imageRef = useRef(null);
  const [state, setState] = useState("closed");
  const [data, setData] = useState(null);
  const [samples, setSamples] = useState([]);
  const [hasVideo, setHasVideo] = useState(false);

  useEffect(() => () => socketRef.current?.close(), []);

  function open() {
    if (socketRef.current) return;
    setState("connecting...");
    const ws = new WebSocket(VIEW_URL);
    socketRef.current = ws;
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
      if (msg.ok === false) {
        setState(`error: ${msg.error}`);
        return;
      }
      setState("live");
      setData(msg);
      setSamples((s) => [...s.slice(-(HISTORY - 1)), msg.distance_cm]);
    };
    ws.onclose = () => {
      socketRef.current = null;
      setState((s) => (s.startsWith("error:") ? s : "closed"));
      setHasVideo(false);
    };
  }

  const stopCm = data?.stop_cm ?? 25;
  const lowBattery = data?.battery_v != null && data.battery_v < 7.15;
  const badPower = data?.throttled != null && data.throttled !== "0x0";

  return (
    <section style={{ marginTop: 32, borderTop: EDGE, paddingTop: 16 }}>
      <h2>Dashboard</h2>
      <div style={{ display: "flex", gap: 12, justifyContent: "center", alignItems: "center" }}>
        <button onClick={open}>Open dashboard</button>
        <button onClick={() => socketRef.current?.close()}>Close</button>
        <div>Status: <b>{state}</b></div>
      </div>

      <div style={{ display: "flex", flexWrap: "wrap", gap: 16, justifyContent: "center", marginTop: 16 }}>
        <div style={{ flex: "1 1 420px", maxWidth: 640 }}>
          <img ref={imageRef} alt="Camera view from the car"
            style={{ width: "100%", borderRadius: 12, display: hasVideo ? "block" : "none" }} />
          {!hasVideo && (
            <div style={{ aspectRatio: "4 / 3", border: EDGE, borderRadius: 12, display: "grid", placeItems: "center" }}>
              No camera picture
            </div>
          )}
        </div>
        <div style={{ flex: "0 1 320px" }}>
          <Sonar cm={data?.distance_cm ?? null} stopCm={stopCm} />
        </div>
      </div>

      <div style={{ display: "grid", gridTemplateColumns: "repeat(auto-fit, minmax(150px, 1fr))", gap: 12, margin: "16px 0" }}>
        <Tile label="Battery" value={data?.battery_v} unit="V" note={lowBattery && "▲ low, charge it"} />
        <Tile label="Pi temperature" value={data?.cpu_temp_c} unit="°C" />
        <Tile label="Power flags" value={data?.throttled} note={badPower && "■ under-voltage seen"} />
        <Tile label="Motor command" value={data?.drive} unit="%" note={data?.obstacle && "■ forward blocked"} />
        <Tile label="Steering" value={data?.steer} unit="°" />
      </div>

      <History samples={samples} stopCm={stopCm} />
    </section>
  );
}
