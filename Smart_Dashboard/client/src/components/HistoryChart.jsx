import { useId } from "react";
import { Activity, ChartSpline, ChevronDown } from "lucide-react";
import {
  Area, AreaChart, CartesianGrid, ReferenceDot, ResponsiveContainer, Tooltip, XAxis, YAxis,
} from "recharts";

const periods = { 10: "10s", 30: "30s", 60: "1 min", 300: "5 min" };

function formatTime(time) {
  return new Date(time).toTimeString().slice(0, 8);
}

// Use a stable scale for stationary targets, leaving room for the endpoint marker.
function scaleTicks(values, speed) {
  const max = Math.max(speed ? 2 : 4, ...values.map(Math.abs));
  const rawStep = max * 1.12 / (speed ? 2 : 4);
  const magnitude = 10 ** Math.floor(Math.log10(rawStep));
  const step = [1, 1.5, 2, 2.5, 3, 4, 5, 6, 8, 10]
    .map(n => n * magnitude).find(n => n >= rawStep);
  return (speed ? [-2, -1, 0, 1, 2] : [0, 1, 2, 3, 4]).map(n => n * step);
}

function Endpoint({ cx, cy }) {
  return (
    <g fill="var(--accent)">
      <circle cx={cx} cy={cy} r="8" opacity=".18" />
      <circle cx={cx} cy={cy} r="4" stroke="var(--panel)" strokeWidth="1.5" />
    </g>
  );
}

export default function HistoryChart({ history, field, paused, seconds, onPeriodChange }) {
  const fillId = useId();
  const speed = field === "speed";
  const name = speed ? "Speed" : "Distance";
  const unit = speed ? "cm/s" : "cm";
  const last = history.at(-1);
  const end = last?.time ?? 0;
  const start = end - seconds * 1000;
  const data = history.filter(row => row.time >= start);
  const values = data.map(row => row[field]).filter(Number.isFinite);
  const yTicks = scaleTicks(values, speed);
  const count = seconds === 30 || seconds === 60 ? 6 : 5;
  const xTicks = Array.from({ length: count + 1 }, (_, i) => start + i * (end - start) / count);

  function tickLabel(time) {
    const ago = (end - time) / 1000;
    if (!ago) return paused || !values.length ? "0s" : "Now";
    return ago % 60 === 0 ? `−${ago / 60}m` : `−${ago}s`;
  }

  return (
    <section className={`panel chart ${field}`} aria-label={`${name} history`}>
      <div className="panel-heading">
        <h2>{speed ? <Activity /> : <ChartSpline />}{name} history</h2>
        <label className="period">
          <select aria-label={`${name} time window`} value={seconds}
            onChange={event => onPeriodChange(Number(event.target.value))}>
            {Object.entries(periods).map(([value, label]) =>
              <option key={value} value={value}>Last {label}</option>
            )}
          </select>
          <ChevronDown size={14} />
        </label>
      </div>
      <div className="plot">
        <ResponsiveContainer width="100%" height="100%" minWidth={0}>
          <AreaChart data={data} margin={{ top: 9, right: 22, left: 0, bottom: 0 }}>
            <defs>
              <linearGradient id={fillId} x1="0" y1="0" x2="0" y2="1">
                <stop stopColor="var(--accent)" stopOpacity=".26" />
                <stop offset="1" stopColor="var(--accent)" stopOpacity=".01" />
              </linearGradient>
            </defs>
            <CartesianGrid stroke="var(--grid)" strokeDasharray="3 4" />
            <XAxis type="number" dataKey="time" domain={[start, end]} ticks={xTicks}
              tickFormatter={tickLabel} axisLine={false} tickLine={false}
              tickMargin={10} minTickGap={6} height={28} />
            <YAxis ticks={yTicks} domain={[yTicks[0], yTicks.at(-1)]}
              tickFormatter={value => `${value} ${unit}`} width={speed ? 72 : 58}
              axisLine={false} tickLine={false} tickMargin={10} />
            <Tooltip isAnimationActive={false} cursor={{ stroke: "var(--muted)" }}
              labelFormatter={formatTime} formatter={value => [`${value} ${unit}`, name]}
              contentStyle={{ background: "var(--panel)", border: "1px solid var(--line)", borderRadius: 9 }} />
            <Area type="linear" dataKey={field} stroke="var(--accent)" strokeWidth={2.4}
              baseValue="dataMin" fill={`url(#${fillId})`} fillOpacity={1}
              dot={false} activeDot={{ r: 4 }} isAnimationActive={false} />
            {Number.isFinite(last?.[field]) && (
              <ReferenceDot x={end} y={last[field]} shape={<Endpoint />} />
            )}
          </AreaChart>
        </ResponsiveContainer>
        {!values.length && <span className="waiting">Waiting for readings…</span>}
      </div>
    </section>
  );
}
