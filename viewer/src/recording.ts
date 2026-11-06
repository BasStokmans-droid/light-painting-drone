// The recording format written by the C++ engine (engine/src/recording.cpp).
// Positions use the engine's axes: x = right, y = away from the camera, z = up, in metres.

export type Vec3 = [number, number, number];
export type Rgbw = [number, number, number, number];

export interface Cue {
  name: string;
  start_s: number;
  end_s: number;
}

export interface Waypoint {
  t: number;
  p: Vec3;
  c: Rgbw;
}

export interface Recording {
  format: "lpd-recording";
  version: 1;
  name: string;
  source: "sim" | "flight";
  time_step_s: number;
  plan: Waypoint[];
  cues: Cue[];
  frames: {
    t: number[];
    drone: Vec3[];
    target: Vec3[];
    led: Rgbw[];
    error_m: number[];
  };
}

export function parseRecording(text: string): Recording {
  const data = JSON.parse(text) as Partial<Recording>;
  if (data.format !== "lpd-recording") {
    throw new Error("This file is not a light-painting recording.");
  }
  if (data.version !== 1) {
    throw new Error(`Recording version ${String(data.version)} is not supported; expected version 1.`);
  }
  const frames = data.frames;
  if (!frames || frames.t.length === 0) {
    throw new Error("The recording has no frames.");
  }
  return data as Recording;
}

export function duration(rec: Recording): number {
  return rec.frames.t[rec.frames.t.length - 1];
}

// Index of the last frame at or before `time_s` (binary search: frames are in time order).
export function frameAt(rec: Recording, time_s: number): number {
  const t = rec.frames.t;
  let lo = 0;
  let hi = t.length - 1;
  while (lo < hi) {
    const mid = (lo + hi + 1) >> 1;
    if (t[mid] <= time_s) lo = mid;
    else hi = mid - 1;
  }
  return lo;
}

export function speedAt(rec: Recording, index: number): number {
  if (index === 0) return 0;
  const a = rec.frames.drone[index - 1];
  const b = rec.frames.drone[index];
  return Math.hypot(b[0] - a[0], b[1] - a[1], b[2] - a[2]) / rec.time_step_s;
}

export function errorStats(rec: Recording): { max: number; mean: number } {
  const e = rec.frames.error_m;
  let max = 0;
  let sum = 0;
  for (const value of e) {
    max = Math.max(max, value);
    sum += value;
  }
  return { max, mean: sum / e.length };
}

export function isOff(c: Rgbw): boolean {
  return c[0] === 0 && c[1] === 0 && c[2] === 0 && c[3] === 0;
}

// Screen colour of an RGBW LED: the white LED adds equally to red, green and blue.
export function toRgb(c: Rgbw): [number, number, number] {
  return [Math.min(255, c[0] + c[3]), Math.min(255, c[1] + c[3]), Math.min(255, c[2] + c[3])];
}

// SMPTE-style timecode HH:MM:SS:FF at 25 frames per second (the European video standard).
export function timecode(time_s: number, fps = 25): string {
  const total = Math.max(0, time_s);
  const frames = Math.floor((total % 1) * fps);
  const seconds = Math.floor(total) % 60;
  const minutes = Math.floor(total / 60) % 60;
  const hours = Math.floor(total / 3600);
  return [hours, minutes, seconds, frames].map((n) => String(n).padStart(2, "0")).join(":");
}
