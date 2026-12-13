import { useEffect, useRef, useState } from "react";
import Labels from "./Labels.jsx";
import { saveLabel } from "./label.js";

const BLUE = "#3987e5";

const CHARTS = [
  ["distance_cm", "Distance ahead (cm). Gaps mean no echo."],
  ["battery_v", "Battery (V)"],
  ["cpu_temp_c", "Pi temperature (°C)"],
  ["drive", "Motor command (%)"],
  ["steer", "Steering (°)"],
];

const duration = (s) => (s < 90 ? `${Math.round(s)} s` : `${Math.round(s / 60)} min`);

// One measurement over one run; touch or hover to read a value
function LineChart({ rows, field, title }) {
  const [hover, setHover] = useState(null);
  const values = rows.map((r) => r[field]).filter((v) => v != null);
  if (!values.length) return <div className="tile label">{title}: nothing recorded</div>;

  let low = Math.min(...values);
  let high = Math.max(...values);
  if (high - low < 1) [low, high] = [low - 0.5, high + 0.5];
  const end = rows[rows.length - 1].at || 1;
  const x = (at) => 40 + (at / end) * 310;
  const y = (v) => 110 - ((v - low) / (high - low)) * 100;

  let path = "";
  rows.forEach((r, i) => {
    if (r[field] == null) return;
    path += `${i === 0 || rows[i - 1][field] == null ? "M" : "L"}${x(r.at)} ${y(r[field])} `;
  });
  function onMove(e) {
    const box = e.currentTarget.getBoundingClientRect();
    const at = ((((e.clientX - box.left) / box.width) * 360 - 40) / 310) * end;
    let best = 0;
    rows.forEach((r, i) => { if (Math.abs(r.at - at) < Math.abs(rows[best].at - at)) best = i; });
    setHover(best);
  }
  const point = hover != null ? rows[hover] : null;

  return (
    <div>
      <div className="tile label">{title}</div>
      <svg viewBox="0 0 360 128" style={{ width: "100%", touchAction: "pan-y" }}
        onPointerDown={onMove} onPointerMove={onMove}>
        {[low, high].map((v) => (
          <g key={v}>
            <line x1="40" x2="350" y1={y(v)} y2={y(v)} stroke="gray" opacity="0.3" />
            <text x="34" y={y(v) + 4} textAnchor="end" fontSize="11" fill="currentColor" opacity="0.6">
              {Math.round(v * 10) / 10}
            </text>
          </g>
        ))}
        <path d={path} fill="none" stroke={BLUE} strokeWidth="2" />
        <text x="40" y="125" fontSize="11" fill="currentColor" opacity="0.6">start</text>
        <text x="350" y="125" textAnchor="end" fontSize="11" fill="currentColor" opacity="0.6">{duration(end)}</text>
        {point && (
          <g>
            <line x1={x(point.at)} x2={x(point.at)} y1="6" y2="112" stroke="gray" />
            {point[field] != null && <circle cx={x(point.at)} cy={y(point[field])} r="4" fill={BLUE} />}
            <text x="195" y="125" textAnchor="middle" fontSize="11" fill="currentColor">
              {point[field] == null ? "none" : Math.round(point[field] * 100) / 100} at {duration(point.at)}
            </text>
          </g>
        )}
      </svg>
    </div>
  );
}

export default function History({ url, token }) {
  const socket = useRef(null);
  const [sessions, setSessions] = useState(null);
  const [run, setRun] = useState(null); // {session, series}
  const [error, setError] = useState("");

  useEffect(() => {
    const ws = new WebSocket(`${url}/history`);
    socket.current = ws;
    ws.onopen = () => {
      ws.send(JSON.stringify({ token }));
      ws.send(JSON.stringify({ get: "sessions" }));
    };
    ws.onmessage = (ev) => {
      const msg = JSON.parse(ev.data);
      if (msg.ok === false) return setError(msg.error);
      if (msg.sessions) setSessions(msg.sessions);
      if (msg.series) setRun((r) => ({ ...r, ...msg }));
    };
    ws.onerror = () => setError("cannot load history");
    return () => ws.close();
  }, [url, token]);

  function ask(request) {
    if (socket.current?.readyState === WebSocket.OPEN) socket.current.send(JSON.stringify(request));
  }

  if (error) return <div className="data" role="alert">■ {error}</div>;

  if (run) {
    return (
      <div className="data">
        <button onClick={() => { setRun(null); ask({ get: "sessions" }); }}>Back to all runs</button>
        <div className="tile label">Label this whole run</div>
        <Labels label={run.label} quality={run.quality}
          onSave={async (label, quality) => {
            if (await saveLabel(url, token, label, quality, run.session)) setRun((r) => ({ ...r, label, quality }));
            else setError("label was not saved");
          }} />
        {CHARTS.map(([field, title]) => (
          <LineChart key={field} rows={run.series} field={field} title={title} />
        ))}
      </div>
    );
  }

  return (
    <div className="data">
      <button onClick={() => ask({ get: "sessions" })}>Refresh</button>
      {sessions == null && <div>Loading…</div>}
      {sessions?.length === 0 && <div>No runs recorded yet.</div>}
      {sessions?.map((s) => (
        <button key={s.id} className="run" onClick={() => {
          // a run with mixed labels starts empty, so saving does not copy one by accident
          setRun({ session: s.id, series: [],
            label: s.labels?.includes(",") ? "" : s.labels ?? "",
            quality: s.qualities?.includes(",") ? "" : s.qualities ?? "" });
          ask({ get: "series", session: s.id });
        }}>
          <b>{new Date(s.started * 1000).toLocaleString()}</b>
          {(s.labels || s.qualities) && <span>{[s.labels, s.qualities].filter(Boolean).join(" · ")}</span>}
          <span>
            {duration(s.seconds)} · drove {duration(s.driving_seconds || 0)} · {s.photos} photos
          </span>
        </button>
      ))}
    </div>
  );
}
