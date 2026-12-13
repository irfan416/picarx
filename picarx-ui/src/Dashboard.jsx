import { useState } from "react";
import { HISTORY, status } from "./readings.js";

const BLUE = "#3987e5";
const CRITICAL = "#d03b3b";
const RANGE_CM = 200; // farthest distance drawn

function Tile({ label, value, unit, note, small }) {
  return (
    <div className="tile">
      <div className="label">{label}</div>
      <div className={small ? "value small" : "value"}>
        {value ?? "–"}
        {value != null && unit && <span className="unit"> {unit}</span>}
      </div>
      {note && <div className="note">{note}</div>}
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
    <svg viewBox="60 0 180 215" style={{ width: "100%", maxHeight: "45dvh" }} role="img"
      aria-label={cm == null ? "No echo ahead" : `Obstacle ${cm} centimetres ahead, ${s.label}`}>
      <path d={`${arc(170)} L ${origin.x} ${origin.y} Z`} fill={BLUE} opacity="0.15" />
      {[50, 100, 150, 200].map((d) => (
        <g key={d}>
          <path d={arc(radius(d))} fill="none" stroke="gray" opacity="0.5" />
          <text x={origin.x + radius(d) * 0.26 + 6} y={origin.y - radius(d) * 0.97 + 4}
            fontSize="9" fill="currentColor" opacity="0.6">{d} cm</text>
        </g>
      ))}
      <path d={arc(radius(stopCm))} fill="none" stroke={CRITICAL} strokeDasharray="4 3" strokeWidth="2" />
      {cm != null && cm <= RANGE_CM && (
        <path d={arc(radius(cm))} fill="none" stroke={s.color} strokeWidth="6" strokeLinecap="round" />
      )}
      <rect x={origin.x - 14} y={origin.y} width="28" height="20" rx="5" fill="gray" />
    </svg>
  );
}

function History({ samples, stopCm }) {
  const [hover, setHover] = useState(null);
  const x = (i) => 30 + (i / (HISTORY - 1)) * 320;
  const y = (cm) => 140 - (Math.min(cm, RANGE_CM) / RANGE_CM) * 130;
  const offset = HISTORY - samples.length;
  let path = "";
  samples.forEach((cm, i) => {
    if (cm == null) return;
    path += `${i === 0 || samples[i - 1] == null ? "M" : "L"}${x(i + offset)} ${y(cm)} `;
  });
  function onMove(e) {
    const rect = e.currentTarget.getBoundingClientRect();
    const px = ((e.clientX - rect.left) / rect.width) * 360;
    const i = Math.round(((px - 30) / 320) * (HISTORY - 1)) - offset;
    setHover(i >= 0 && i < samples.length ? i : null);
  }
  const shown = hover != null ? samples[hover] : null;
  return (
    <div>
      <div className="tile label">Distance ahead, last 60 seconds (cm). Gaps mean no echo.</div>
      <svg viewBox="0 0 360 160" style={{ width: "100%", touchAction: "pan-y" }}
        onPointerDown={onMove} onPointerMove={onMove} onPointerLeave={() => setHover(null)}>
        {[0, 100, 200].map((d) => (
          <g key={d}>
            <line x1="30" x2="350" y1={y(d)} y2={y(d)} stroke="gray" opacity="0.3" />
            <text x="24" y={y(d) + 4} textAnchor="end" fontSize="11" fill="currentColor" opacity="0.6">{d}</text>
          </g>
        ))}
        <line x1="30" x2="350" y1={y(stopCm)} y2={y(stopCm)} stroke={CRITICAL} strokeDasharray="4 3" />
        <text x="350" y={y(stopCm) - 4} textAnchor="end" fontSize="11" fill="currentColor">stop line {stopCm}</text>
        <path d={path} fill="none" stroke={BLUE} strokeWidth="2" />
        <text x="30" y="156" fontSize="11" fill="currentColor" opacity="0.6">60 s ago</text>
        <text x="350" y="156" textAnchor="end" fontSize="11" fill="currentColor" opacity="0.6">now</text>
        {hover != null && (
          <g>
            <line x1={x(hover + offset)} x2={x(hover + offset)} y1="10" y2="140" stroke="gray" />
            {shown != null && <circle cx={x(hover + offset)} cy={y(shown)} r="4" fill={BLUE} />}
            <text x="180" y="14" textAnchor="middle" fontSize="12" fill="currentColor">
              {shown == null ? "no echo" : `${shown} cm`}, {((samples.length - 1 - hover) / 5).toFixed(0)} s ago
            </text>
          </g>
        )}
      </svg>
      <details>
        <summary>Last 10 readings as a table</summary>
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

export default function Dashboard({ data, samples }) {
  const stopCm = data?.stop_cm ?? 25;
  const lowBattery = data?.battery_v != null && data.battery_v < 7.15;
  const badPower = data?.throttled != null && data.throttled !== "0x0";
  const s = status(data?.distance_cm ?? null, stopCm);
  return (
    <div className="data">
      <div className="tiles">
        <Tile label="Distance ahead" value={data?.distance_cm} unit="cm" note={`${s.icon} ${s.label}`} />
        <Tile label="Battery" value={data?.battery_v} unit="V" note={lowBattery && "▲ low, charge it"} />
        <Tile label="Pi temperature" value={data?.cpu_temp_c} unit="°C" />
        <Tile label="Power flags" value={data?.throttled} note={badPower && "■ under-voltage seen"} />
        <Tile label="Motor command" value={data?.drive} unit="%" />
        <Tile label="Steering" value={data?.steer} unit="°" />
        <Tile small label="Line sensors (L M R)"
          value={data?.line_left == null ? null : `${data.line_left} · ${data.line_middle} · ${data.line_right}`} />
        <Tile label="Pi supply" value={data?.supply_v} unit="V" />
        <Tile label="Wi-Fi signal" value={data?.wifi_dbm} unit="dBm" />
        <Tile label="Photos saved" value={data?.photos} />
      </div>
      <Sonar cm={data?.distance_cm ?? null} stopCm={stopCm} />
      <History samples={samples} stopCm={stopCm} />
    </div>
  );
}
