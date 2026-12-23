import { lazy, Suspense, useEffect, useState } from "react";
import {
  Clock3, Download, LayoutGrid, Moon, Pause, Play, Sun, Table2,
} from "lucide-react";
import { exportReadings, hasReading, isDetected, useRadar } from "./useRadar";
import MetricCards from "./components/MetricCards";
import RadarArc from "./components/RadarArc";
import "./App.css";

const HistoryChart = lazy(() => import("./components/HistoryChart"));

function Clock() {
  const [now, setNow] = useState(() => new Date());
  useEffect(() => {
    const timer = setInterval(() => setNow(new Date()), 1000);
    return () => clearInterval(timer);
  }, []);
  return (
    <span className="clock" title={now.toLocaleDateString()}>
      <Clock3 size={16} /> <time>{now.toTimeString().slice(0, 8)}</time>
    </span>
  );
}

function DataLog({ rows }) {
  return (
    <section className="panel log">
      <div className="panel-heading">
        <h2><Table2 /> Recent readings</h2>
        <span>Latest 50 · Local time</span>
      </div>
      <div className="log-scroll">
        <table>
          <thead>
            <tr>{["Time", "Distance", "Speed", "Range", "Status"].map(column =>
              <th scope="col" key={column}>{column}</th>
            )}</tr>
          </thead>
          <tbody>
            {rows.slice(-50).reverse().map(row => (
              <tr key={row.time}>
                <td>{new Date(row.time).toTimeString().slice(0, 8)}.{String(row.time % 1000).padStart(3, "0")}</td>
                <td>{row.distance ?? "—"} cm</td>
                <td>{row.speed ?? "—"} cm/s</td>
                <td>{row.range ?? "—"} cm</td>
                <td className={isDetected(row) ? "detected" : ""}>
                  {isDetected(row) ? "Detected" : row.distance === null || !row.range ? "—" : "Out of range"}
                </td>
              </tr>
            ))}
          </tbody>
        </table>
        {!rows.length && <p className="waiting">Waiting for readings…</p>}
      </div>
    </section>
  );
}

function App() {
  const [page, setPage] = useState("Overview");
  const [light, setLight] = useState(false);
  const [snapshot, setSnapshot] = useState(null);
  const [periods, setPeriods] = useState({ distance: 10, speed: 10 });
  const live = useRadar();
  const { reading, history } = snapshot ?? live;
  const paused = Boolean(snapshot);
  const connected = live.connection === "Connected";
  const rows = history.filter(hasReading);
  const themeLabel = light ? "Switch to dark mode" : "Switch to light mode";

  return (
    <div className={light ? "dashboard light" : "dashboard"}>
      <header className="topbar">
        <div className="container-width topbar-content">
          <div className="brand"><img src="/radar.svg" alt="" />Smart Radar</div>
          <nav aria-label="Dashboard">
            {["Overview", "Data log"].map(name => (
              <button key={name} aria-current={name === page ? "page" : undefined}
                onClick={() => setPage(name)}>
                {name === "Overview" ? <LayoutGrid /> : <Table2 />}{name}
              </button>
            ))}
          </nav>
          <div className="utilities">
            <span className={connected ? "connection online" : "connection"} role="status"
              title="Connection to the radar server">
              <i className="status-dot" />{live.connection}
            </span>
            <Clock />
            <button className="icon-button theme" title={themeLabel} aria-label={themeLabel}
              onClick={() => setLight(!light)}>
              {light ? <Moon /> : <Sun />}
            </button>
          </div>
        </div>
      </header>

      <main className="container-width">
        <div className="toolbar">
          <h1>{page === "Overview" ? "Radar overview" : "Data log"}</h1>
          <div className="actions">
            <button className="action secondary" onClick={() => setSnapshot(paused ? null : live)}
              disabled={!paused && !rows.length} title={paused ? "Return to live readings" : "Freeze the display"}>
              {paused ? <Play /> : <Pause />}<span>{paused ? "Resume" : "Pause"}</span>
            </button>
            <button className="action primary" onClick={() => exportReadings(rows)}
              disabled={!rows.length} title="Download up to 5 minutes of readings">
              <Download /><span>Export CSV</span>
            </button>
          </div>
        </div>

        {page === "Overview" ? (
          <>
            <MetricCards reading={reading} />
            <div className="visuals">
              <RadarArc reading={reading} connected={connected} paused={paused} />
              {["distance", "speed"].map(field => (
                <Suspense key={field} fallback={<div className="panel waiting">Loading chart…</div>}>
                  <HistoryChart field={field} history={history} paused={paused || !connected}
                    seconds={periods[field]}
                    onPeriodChange={seconds => setPeriods(prev => ({ ...prev, [field]: seconds }))} />
                </Suspense>
              ))}
            </div>
          </>
        ) : <DataLog rows={rows} />}
      </main>
    </div>
  );
}

export default App;
