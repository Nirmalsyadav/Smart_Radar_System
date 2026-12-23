import { useEffect, useState } from "react";

const WINDOW_MS = 5 * 60 * 1000;
const empty = { distance: null, speed: null, range: null };

export function parseReading(message, time) {
  let data;
  try {
    data = JSON.parse(message);
  } catch {
    return null;
  }

  if (!data || !Object.keys(empty).every(
    key => data[key] === null || Number.isFinite(data[key])
  )) return null;

  const { distance, speed, range } = data;
  if (distance < 0 || (range !== null && range <= 0)) return null;
  return { time, distance, speed, range };
}

export function isDetected({ distance, range }) {
  return distance !== null && range > 0 && distance <= range;
}

export function hasReading({ distance, speed }) {
  return distance !== null || speed !== null;
}

export function useRadar() {
  const [connection, setConnection] = useState("Connecting");
  const [reading, setReading] = useState(empty);
  const [history, setHistory] = useState([]);

  useEffect(() => {
    const protocol = window.location.protocol === "https:" ? "wss" : "ws";
    const url = `${protocol}://${window.location.hostname}:8000/ws/radar`;
    let socket;
    let retry;

    function update(next) {
      setReading(next);
      setHistory(previous => {
        const recent = previous.filter(row => row.time > next.time - WINDOW_MS);
        // Keep gaps in the charts without turning them into exported measurements.
        if (!hasReading(next) && !recent.some(hasReading)) return [];
        return [...recent, next];
      });
    }

    function connect() {
      socket = new WebSocket(url);
      socket.onopen = () => setConnection("Connected");
      socket.onmessage = event => {
        const next = parseReading(event.data, Date.now());
        if (next) update(next);
      };
      socket.onclose = () => {
        setConnection("Reconnecting");
        update({ ...empty, time: Date.now() });
        retry = setTimeout(connect, 2000);
      };
    }

    connect();
    return () => {
      clearTimeout(retry);
      socket.onopen = socket.onmessage = socket.onclose = null;
      socket.close();
    };
  }, []);

  return { connection, reading, history };
}

export function exportReadings(history) {
  const rows = history.map(({ time, distance, speed, range }) =>
    [new Date(time).toISOString(), distance, speed, range].join(",")
  );
  const csv = ["Time (UTC),Distance (cm),Speed (cm/s),Range (cm)", ...rows].join("\r\n");
  const link = document.createElement("a");
  link.href = URL.createObjectURL(new Blob([csv], { type: "text/csv;charset=utf-8" }));
  link.download = `radar-${history.at(-1).time}.csv`;
  link.click();
  setTimeout(() => URL.revokeObjectURL(link.href), 1000);
}
