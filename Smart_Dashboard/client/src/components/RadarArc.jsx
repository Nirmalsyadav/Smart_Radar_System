import { memo, useId, useRef } from "react";
import { Maximize2, Minimize2, Radar } from "lucide-react";
import { isDetected } from "../useRadar";

const radius = 276;
const angles = [0, 30, 60, 90, 120, 150, 180];
const point = (angle, r) => {
  const radians = angle * Math.PI / 180;
  return { x: 340 - r * Math.cos(radians), y: 325 - r * Math.sin(radians) };
};

const Scale = memo(function Scale({ range }) {
  return (
    <g className="scale">
      {Array.from({ length: 8 }, (_, i) => {
        const r = (i + 1) * radius / 8;
        return (
          <path key={r} d={`M${340 - r} 325a${r} ${r} 0 0 1 ${r * 2} 0`}
            strokeDasharray={i % 2 ? undefined : "3 5"} strokeWidth={i === 7 ? 1.8 : 1.2}
            opacity={i === 7 ? 0.9 : i % 2 ? 0.55 : 0.28} />
        );
      })}
      {Array.from({ length: 89 }, (_, i) => {
        const major = (i + 1) % 5 === 0;
        return (
          <path key={i} transform={`rotate(${2 * i - 88} 340 325)`}
            d={major ? "M340 45v-10" : "M340 45v-4"}
            opacity={major ? 0.96 : 0.46} strokeWidth={major ? 1.8 : 1} />
        );
      })}
      {angles.map(angle => {
        const rim = point(angle, radius);
        const label = point(angle, 308);
        return (
          <g key={angle}>
            <line x1="340" y1="325" x2={rim.x} y2={rim.y} opacity=".48" strokeDasharray="5 4" />
            <text x={label.x} y={label.y + 5}>{angle}°</text>
          </g>
        );
      })}
      <path d="M64 325H616" strokeWidth="1.4" />
      {range && Array.from({ length: 9 }, (_, index) => {
        const x = 64 + index * radius / 4;
        return (
          <g key={x}>
            <path d={`M${x} 326v7`} />
            <text x={x} y="360">{Math.abs(index - 4) * range / 4}{index === 4 && " cm"}</text>
          </g>
        );
      })}
    </g>
  );
});

function Target({ distance, range }) {
  const y = 325 - radius * distance / range;
  const offset = y < 112 ? 35 : -35;
  const label = `${distance} cm`;
  const width = Math.max(78, label.length * 12 + 16);

  return (
    <g className="target" transform={`translate(340 ${y})`}>
      <path d={`M0 0l35 ${offset}h25`} stroke="currentColor" strokeWidth="1.4" fill="none" />
      <g transform={`translate(60 ${offset})`}>
        <rect x="0" y="-16" width={width} height="32" rx="7" stroke="currentColor"
          strokeOpacity=".65" fill="var(--target-bg)" />
        <text x={width / 2} y="6" fill="currentColor" textAnchor="middle">{label}</text>
      </g>
      <circle r={y > 300 ? 12 : 17} className="pulse" stroke="currentColor" fill="none" />
      <circle r="12" fill="currentColor" fillOpacity=".18" stroke="currentColor" strokeOpacity=".65" />
      <circle r="6" fill="currentColor" stroke="var(--spot)" strokeWidth="1.8" className="shine" />
    </g>
  );
}

function Scope({ reading, scanning }) {
  const id = useId();
  const { distance, range } = reading;
  const detected = isDetected(reading);
  return (
    <svg viewBox="0 0 680 375" className={scanning ? "scope scanning" : "scope"}
      role="img" aria-label={detected ? `Target at ${distance} cm, centered because bearing is unavailable` : "No target plotted"}>
      <defs>
        <radialGradient id={id + "field"} cx=".5" cy="1" r="1">
          <stop stopColor="currentColor" stopOpacity=".03" />
          <stop offset=".76" stopColor="currentColor" stopOpacity=".06" />
          <stop offset="1" stopColor="currentColor" stopOpacity=".12" />
        </radialGradient>
        <linearGradient id={id + "trail"}>
          <stop stopColor="currentColor" stopOpacity="0" />
          <stop offset=".55" stopColor="currentColor" stopOpacity=".075" />
          <stop offset=".88" stopColor="currentColor" stopOpacity=".24" />
          <stop offset="1" stopColor="currentColor" stopOpacity=".46" />
        </linearGradient>
        <clipPath id={id + "window"}>
          <path d="M64 325 A276 276 0 0 1 616 325Z" />
        </clipPath>
        <g id={id + "beam"}>
          <path d="M340 325L134.89 140.32A276 276 0 0 1 340 49Z" fill={`url(#${id}trail)`} />
          <path d="M340 325V49" stroke="currentColor" strokeWidth="2.3" className="shine" />
          <circle cx="340" cy="49" r="3.5" fill="currentColor" />
        </g>
      </defs>

      <path d="M64 325 A276 276 0 0 1 616 325Z" fill={`url(#${id}field)`} />
      <Scale range={range} />
      <g clipPath={`url(#${id}window)`}>
        <g className="sweep">
          <use href={`#${id}beam`} />
          <use href={`#${id}beam`} transform="rotate(180 340 325)" />
        </g>
      </g>
      {(!detected || distance / range > 0.1) && <circle cx="340" cy="325" r="5" fill="currentColor" />}
      {detected && <Target distance={distance} range={range} />}
    </svg>
  );
}

export default function RadarArc({ reading, connected, paused }) {
  const dialog = useRef(null);
  const detected = isDetected(reading);
  const status = detected ? "Object detected" : reading.distance === null || !reading.range
    ? "No data" : "Out of range";
  const scope = <Scope reading={reading} scanning={connected && !paused && !!reading.range} />;

  function heading(expanded) {
    const label = expanded ? "Close expanded radar" : "Expand radar";
    return (
      <div className="panel-heading">
        <h2><Radar />{paused ? "Radar paused" : "Live radar"}</h2>
        <span className={detected ? "badge detected" : "badge"}>
          <i className="status-dot" />{status}
        </span>
        <button className="icon-button expand" title={label} aria-label={label}
          onClick={() => expanded ? dialog.current.close() : dialog.current.showModal()}>
          {expanded ? <Minimize2 /> : <Maximize2 />}
        </button>
      </div>
    );
  }

  return (
    <section className="panel radar">
      {heading(false)}
      <div className="scope-holder">{scope}</div>
      <dialog ref={dialog} className="panel radar enlarged" aria-label="Expanded radar">
        {heading(true)}
        <div className="scope-holder">{scope}</div>
      </dialog>
    </section>
  );
}
