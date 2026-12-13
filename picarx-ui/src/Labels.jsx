import { useState } from "react";

// A description ("kitchen, wood floor") and whether the driving was good
export default function Labels({ label, quality, onSave }) {
  const [draft, setDraft] = useState(null); // null until something is typed
  const text = draft ?? label;

  return (
    <form className="labels" onSubmit={(e) => { e.preventDefault(); e.currentTarget.querySelector("input").blur(); }}>
      <input value={text} maxLength={60} placeholder="Label, e.g. kitchen" enterKeyHint="done"
        aria-label="Drive label" onChange={(e) => setDraft(e.target.value)}
        onBlur={() => { if (draft != null && draft !== label) onSave(draft, quality); }} />
      {["good", "bad"].map((q) => (
        <button key={q} type="button" aria-pressed={quality === q}
          onPointerDown={(e) => e.preventDefault()} // keeps the text box from saving separately
          onClick={() => onSave(text, quality === q ? "" : q)}>
          {q === "good" ? "Good" : "Bad"}
        </button>
      ))}
    </form>
  );
}
