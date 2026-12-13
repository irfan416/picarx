// Sends one label request over its own short connection
export function saveLabel(url, token, label, quality, session) {
  const ws = new WebSocket(`${url}/history`);
  return new Promise((resolve) => {
    ws.onopen = () => {
      ws.send(JSON.stringify({ token }));
      ws.send(JSON.stringify({ set: "label", label, quality, session }));
    };
    ws.onmessage = (ev) => {
      resolve(JSON.parse(ev.data).ok === true);
      ws.close();
    };
    ws.onclose = () => resolve(false);
  });
}
