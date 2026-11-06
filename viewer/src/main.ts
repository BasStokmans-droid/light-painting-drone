// Wires the page together: loads a recording, runs playback, and keeps the panels in sync.

import "@fontsource-variable/archivo/wdth.css";
import "./style.css";

import {
  duration,
  errorStats,
  frameAt,
  isOff,
  parseRecording,
  speedAt,
  timecode,
  toRgb,
  type Recording,
} from "./recording";
import { ERROR_TOLERANCE_M, Stage, type CameraMode } from "./stage";
import { Timeline } from "./timeline";

const LATEST_URL = "/recordings/latest.json";
const RATES = [0.5, 1, 2];

const $ = <T extends HTMLElement>(id: string) => document.getElementById(id) as T;
const app = document.querySelector<HTMLElement>(".app")!;
const ui = {
  showName: $("show-name"),
  source: $("source"),
  timecode: $("timecode"),
  duration: $("duration"),
  empty: $("empty"),
  dropHint: $("drop-hint"),
  credit: $("credit"),
  cues: $<HTMLOListElement>("cues"),
  errorNow: $("error-now"),
  errorMax: $("error-max"),
  errorMean: $("error-mean"),
  speed: $("speed"),
  swatch: $("swatch"),
  play: $<HTMLButtonElement>("play"),
  rate: $<HTMLButtonElement>("rate"),
  develop: $<HTMLButtonElement>("develop"),
  savePhoto: $<HTMLButtonElement>("save-photo"),
  reload: $<HTMLButtonElement>("reload"),
};
const cameraButtons = [...document.querySelectorAll<HTMLButtonElement>("[data-camera]")];

const stage = new Stage($<HTMLCanvasElement>("scene"));
const timeline = new Timeline($("timeline"), $<HTMLCanvasElement>("timeline-canvas"));

let rec: Recording | null = null;
let time_s = 0;
let playing = false;
let rateIndex = 1;
let lastTick = performance.now();

stage.ready.then(() => {
  if (stage.credit) {
    ui.credit.innerHTML = stage.credit;
    ui.credit.hidden = false;
  }
});

// ---- Loading -------------------------------------------------------------------------------

async function loadLatest() {
  try {
    const response = await fetch(LATEST_URL, { cache: "no-store" });
    const text = await response.text();
    // A missing file comes back as the app's own HTML page.
    if (!response.ok || text.trimStart().startsWith("<")) {
      showMessage("No recording loaded", null);
      return;
    }
    open(parseRecording(text));
  } catch (error) {
    showMessage("The recording could not be opened", (error as Error).message);
  }
}

function open(next: Recording) {
  rec = next;
  ui.empty.hidden = true;
  ui.showName.textContent = rec.name;
  ui.source.textContent = rec.source === "sim" ? "Simulation" : "Real flight";
  ui.source.hidden = false;
  ui.duration.textContent = timecode(duration(rec));

  const stats = errorStats(rec);
  setError(ui.errorMax, stats.max);
  setError(ui.errorMean, stats.mean);

  ui.cues.replaceChildren(
    ...rec.cues.map((cue) => {
      const li = document.createElement("li");
      const button = document.createElement("button");
      button.type = "button";
      button.innerHTML = `<span class="name"></span><span class="span"></span>`;
      button.querySelector(".name")!.textContent = cue.name;
      button.querySelector(".span")!.textContent = `${cue.start_s.toFixed(1)}–${cue.end_s.toFixed(1)} s`;
      button.addEventListener("click", () => seek(cue.start_s));
      li.append(button);
      return li;
    }),
  );

  stage.setRecording(rec);
  timeline.setRecording(rec);
  setPlaying(false);
  seek(0);
}

// The empty state doubles as the place to explain what went wrong.
function showMessage(title: string, detail: string | null) {
  ui.empty.hidden = false;
  ui.empty.querySelector("h2")!.textContent = title;
  let note = ui.empty.querySelector<HTMLParagraphElement>(".detail");
  if (detail) {
    note ??= ui.empty.insertBefore(document.createElement("p"), ui.empty.children[1]);
    note.className = "detail";
    note.textContent = detail;
  } else {
    note?.remove();
  }
}

// ---- Playback ------------------------------------------------------------------------------

function seek(next_s: number) {
  if (!rec) return;
  time_s = Math.min(duration(rec), Math.max(0, next_s));
  stage.setTime(time_s);
  timeline.setTime(time_s);
  updateReadout();
}

function setPlaying(next: boolean) {
  if (next && rec && time_s >= duration(rec)) seek(0); // play again from the start
  playing = next && rec !== null;
  stage.setPlaying(playing);
  ui.play.classList.toggle("playing", playing);
  ui.play.setAttribute("aria-label", playing ? "Pause" : "Play");
}

function tick(now: number) {
  const dt = (now - lastTick) / 1000;
  lastTick = now;
  if (playing && rec) {
    seek(time_s + dt * RATES[rateIndex]);
    if (time_s >= duration(rec)) setPlaying(false);
  }
  requestAnimationFrame(tick);
}
requestAnimationFrame(tick);

// ---- Readouts ------------------------------------------------------------------------------

function setError(el: HTMLElement, error_m: number) {
  el.textContent = `${(error_m * 100).toFixed(1)} cm`;
  el.classList.toggle("over", error_m > ERROR_TOLERANCE_M);
}

function updateReadout() {
  if (!rec) return;
  const i = frameAt(rec, time_s);
  ui.timecode.textContent = timecode(time_s);
  setError(ui.errorNow, rec.frames.error_m[i]);
  ui.speed.textContent = `${speedAt(rec, i).toFixed(2)} m/s`;

  const led = rec.frames.led[i];
  (["r", "g", "b", "w"] as const).forEach((channel, k) => {
    const el = document.querySelector<HTMLElement>(`.channel[data-channel="${channel}"]`)!;
    el.querySelector<HTMLElement>(".fader span")!.style.height = `${(led[k] / 255) * 100}%`;
    el.querySelector(".value")!.textContent = String(led[k]);
  });
  const [r, g, b] = toRgb(led);
  ui.swatch.style.background = isOff(led) ? "" : `rgb(${r} ${g} ${b})`;
  ui.swatch.style.boxShadow = isOff(led) ? "" : `0 0 22px rgb(${r} ${g} ${b} / 0.55)`;

  [...ui.cues.children].forEach((li, k) => {
    const cue = rec!.cues[k];
    li.classList.toggle("active", time_s >= cue.start_s && time_s < cue.end_s);
  });
}

// ---- Controls ------------------------------------------------------------------------------

function setCamera(mode: CameraMode, move = true) {
  for (const button of cameraButtons) {
    button.setAttribute("aria-pressed", String(button.dataset.camera === mode));
  }
  if (move) stage.setCamera(mode);
}

function setDevelop(on: boolean) {
  stage.setDevelop(on);
  app.classList.toggle("developing", on);
  ui.develop.setAttribute("aria-pressed", String(on));
  ui.savePhoto.hidden = !on;
  if (on) {
    setCamera("audience", false);
    if (rec) seek(duration(rec)); // the finished exposure
  }
}

timeline.onSeek = seek;
stage.onUserOrbit = () => setCamera("orbit", false);
ui.play.addEventListener("click", () => setPlaying(!playing));
ui.rate.addEventListener("click", () => {
  rateIndex = (rateIndex + 1) % RATES.length;
  ui.rate.textContent = `${RATES[rateIndex]}×`;
});
ui.develop.addEventListener("click", () => setDevelop(ui.develop.getAttribute("aria-pressed") !== "true"));
ui.savePhoto.addEventListener("click", () => stage.savePhoto(`${rec?.name ?? "light-painting"}.png`));
ui.reload.addEventListener("click", loadLatest);
for (const button of cameraButtons) {
  button.addEventListener("click", () => setCamera(button.dataset.camera as CameraMode));
}

// Space plays, D develops, 1-3 pick a camera, arrows step. Buttons keep their own Space/Enter.
window.addEventListener("keydown", (e) => {
  if (e.target instanceof HTMLButtonElement || e.metaKey || e.ctrlKey || e.altKey) return;
  const actions: Record<string, () => void> = {
    " ": () => setPlaying(!playing),
    d: () => setDevelop(ui.develop.getAttribute("aria-pressed") !== "true"),
    "1": () => setCamera("audience"),
    "2": () => setCamera("orbit"),
    "3": () => setCamera("top"),
    ArrowLeft: () => seek(time_s - (e.shiftKey ? 1 : (rec?.time_step_s ?? 0))),
    ArrowRight: () => seek(time_s + (e.shiftKey ? 1 : (rec?.time_step_s ?? 0))),
  };
  const action = actions[e.key];
  if (action) {
    e.preventDefault();
    action();
  }
});

// Drop a recording file anywhere to open it.
window.addEventListener("dragover", (e) => {
  e.preventDefault();
  ui.dropHint.hidden = false;
});
window.addEventListener("dragleave", (e) => {
  if (e.relatedTarget === null) ui.dropHint.hidden = true;
});
window.addEventListener("drop", async (e) => {
  e.preventDefault();
  ui.dropHint.hidden = true;
  const file = e.dataTransfer?.files[0];
  if (!file) return;
  try {
    open(parseRecording(await file.text()));
  } catch (error) {
    showMessage("That file could not be opened", (error as Error).message);
  }
});

loadLatest();
