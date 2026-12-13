export const HISTORY = 300; // 60 s at 5 readings a second

export function status(cm, stopCm) {
  if (cm == null) return { color: "gray", label: "no echo", icon: "○" };
  if (cm < stopCm) return { color: "#d03b3b", label: "too close", icon: "■" };
  if (cm < stopCm * 2) return { color: "#fab219", label: "near", icon: "▲" };
  return { color: "#0ca30c", label: "clear", icon: "●" };
}
