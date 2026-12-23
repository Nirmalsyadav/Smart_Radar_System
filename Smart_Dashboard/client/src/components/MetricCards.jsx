import { Gauge, MoveHorizontal, ScanLine } from "lucide-react";

function DistanceArt() {
  return (
    <>
      {[17, 133].map(x => (
        <g key={x} transform={`translate(${x} 0)`}>
          <path d="M0 13V71" strokeDasharray="2 3" opacity=".68" />
          <circle cy="37" r="8" fill="currentColor" opacity=".1" />
          <circle cy="37" r="3.3" fill="currentColor" className="shine" />
        </g>
      ))}
      <path d="M29 37H121M35 32l-6 5 6 5M115 32l6 5-6 5" strokeWidth="2" className="shine" />
      {Array.from({ length: 21 }, (_, i) => (
        <path key={i} d={`M${25 + 5 * i} 55v${i % 5 ? 4 : 10}`}
          strokeWidth="1.5" opacity={i % 5 ? 0.42 : 0.86} />
      ))}
    </>
  );
}

function SpeedArt() {
  return (
    <>
      {[22, 32, 42, 52, 62].map((y, i) => (
        <path key={y} d={`M${[27, 12, 3, 20, 35][i]} ${y}H${i === 2 ? 67 : 51}`}
          strokeWidth="1.6" opacity={i === 2 ? 0.86 : 0.36} />
      ))}
      {[0.14, 0.39, 0.68, 1].map((opacity, i) => (
        <path key={i} d="M42 18H57L76 42 57 66H42L61 42Z" transform={`translate(${i * 21})`}
          fill="currentColor" opacity={opacity} className={i === 3 ? "shine" : ""} />
      ))}
    </>
  );
}

function RangeArt() {
  return (
    <g transform="translate(78 51)">
      {[66, 51, 36, 21].map((r, i) => (
        <ellipse key={r} rx={r} ry={r * 0.39} opacity={0.24 + i * 0.2} strokeWidth="1.35" />
      ))}
      <path d="M-15 -32H15L3 0H-3Z" fill="currentColor" stroke="none" opacity=".13" />
      <path d="M0 0V-32" strokeWidth="1.4" strokeDasharray="3 3" />
      <ellipse rx="7" ry="3.2" fill="currentColor" className="shine" />
      <circle cy="-32" r="11" opacity=".18" fill="currentColor" />
      <circle cy="-32" r="5" fill="currentColor" className="shine" />
    </g>
  );
}

const metrics = [
  { field: "distance", label: "Distance", unit: "cm", Icon: MoveHorizontal, Art: DistanceArt },
  { field: "speed", label: "Speed", unit: "cm/s", Icon: Gauge, Art: SpeedArt },
  { field: "range", label: <><span className="prefix">Detection </span>range</>, unit: "cm", Icon: ScanLine, Art: RangeArt },
];

export default function MetricCards({ reading }) {
  return (
    <dl className="metrics">
      {metrics.map(({ field, label, unit, Icon, Art }) => (
        <div key={field} className={`panel metric ${field}`}>
          <dt><Icon /><span>{label}</span></dt>
          <dd>{reading[field] ?? "—"} <span>{unit}</span></dd>
          <svg className="metric-art" aria-hidden="true" viewBox="0 0 150 84"
            fill="none" stroke="currentColor" strokeLinecap="round" strokeLinejoin="round">
            <Art />
          </svg>
        </div>
      ))}
    </dl>
  );
}
