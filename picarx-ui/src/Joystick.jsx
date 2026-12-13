import { useEffect, useRef, useState } from "react";

const DEAD_ZONE = 0.08; // ignore tiny thumb wobble

function axis(value) {
  const v = Math.max(-1, Math.min(1, value));
  return Math.abs(v) < DEAD_ZONE ? 0 : v;
}

// onChange(x, y): x is -1 (left) to 1 (right), y is -1 (up) to 1 (down)
export default function Joystick({ disabled, onChange }) {
  const pointer = useRef(null);
  const [knob, setKnob] = useState({ x: 0, y: 0 });

  function move(e) {
    const rect = e.currentTarget.getBoundingClientRect();
    const reach = rect.width * 0.38;
    const x = axis((e.clientX - rect.left - rect.width / 2) / reach);
    const y = axis((e.clientY - rect.top - rect.height / 2) / reach);
    const length = Math.max(1, Math.hypot(x, y)); // keep the knob inside the circle
    setKnob({ x: x / length, y: y / length });
    onChange(x, y);
  }

  function release() {
    pointer.current = null;
    setKnob({ x: 0, y: 0 });
    onChange(0, 0);
  }

  // Locking the phone or switching apps lets go of the stick
  useEffect(() => {
    const hidden = () => document.hidden && release();
    document.addEventListener("visibilitychange", hidden);
    return () => document.removeEventListener("visibilitychange", hidden);
  });

  return (
    <div
      className={disabled ? "pad off" : "pad"}
      role="application"
      aria-label="Drive joystick"
      onPointerDown={(e) => {
        if (disabled || pointer.current !== null) return;
        pointer.current = e.pointerId;
        e.currentTarget.setPointerCapture(e.pointerId);
        move(e);
      }}
      onPointerMove={(e) => e.pointerId === pointer.current && move(e)}
      onPointerUp={(e) => e.pointerId === pointer.current && release()}
      onPointerCancel={(e) => e.pointerId === pointer.current && release()}
    >
      <div className="knob" style={{ left: `${50 + knob.x * 32}%`, top: `${50 + knob.y * 32}%` }} />
    </div>
  );
}
