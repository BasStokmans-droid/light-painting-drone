// The timeline: cues on top, the tracking error drawn like an audio waveform, and the playhead.
// Click or drag to scrub; arrow keys step frames when it has focus.

import { duration, frameAt, type Recording } from "./recording";
import { ERROR_TOLERANCE_M } from "./stage";

const COLORS = {
  cue: "#262421",
  cueActive: "#34312d",
  text: "#e6e3dc",
  scrim: "#8c877d",
  rule: "#34312d",
  tungsten: "#ffb347",
  gelRed: "#ff4f4f",
};

const PAD_X = 8;
const CUE_HEIGHT = 18;
const TICK_HEIGHT = 16;

export class Timeline {
  onSeek: ((time_s: number) => void) | null = null;

  private readonly ctx: CanvasRenderingContext2D;
  private rec: Recording | null = null;
  private time_s = 0;
  private scrubbing = false;

  constructor(
    private readonly host: HTMLElement,
    private readonly canvas: HTMLCanvasElement,
  ) {
    this.ctx = canvas.getContext("2d")!;
    new ResizeObserver(() => this.draw()).observe(host);

    host.addEventListener("pointerdown", (e) => {
      this.scrubbing = true;
      this.seekToPointer(e);
      // Keep receiving moves while dragging outside the bar. Some synthetic pointers can't be
      // captured; scrubbing still works without it.
      try {
        host.setPointerCapture(e.pointerId);
      } catch {
        /* not capturable */
      }
    });
    host.addEventListener("pointermove", (e) => {
      if (this.scrubbing) this.seekToPointer(e);
    });
    host.addEventListener("pointerup", () => (this.scrubbing = false));
    host.addEventListener("keydown", (e) => this.onKey(e));
  }

  setRecording(rec: Recording) {
    this.rec = rec;
    this.host.setAttribute("aria-valuemax", duration(rec).toFixed(2));
    this.setTime(0);
  }

  setTime(time_s: number) {
    this.time_s = time_s;
    this.host.setAttribute("aria-valuenow", time_s.toFixed(2));
    this.host.setAttribute("aria-valuetext", `${time_s.toFixed(1)} seconds`);
    this.draw();
  }

  private onKey(e: KeyboardEvent) {
    const rec = this.rec;
    if (!rec) return;
    const step = e.shiftKey ? 1 : rec.time_step_s;
    const moves: Record<string, number> = {
      ArrowLeft: this.time_s - step,
      ArrowRight: this.time_s + step,
      Home: 0,
      End: duration(rec),
    };
    if (e.key in moves) {
      e.preventDefault();
      e.stopPropagation();
      this.onSeek?.(moves[e.key]);
    }
  }

  private seekToPointer(e: PointerEvent) {
    const rec = this.rec;
    if (!rec) return;
    const box = this.host.getBoundingClientRect();
    const f = (e.clientX - box.left - PAD_X) / (box.width - 2 * PAD_X);
    this.onSeek?.(Math.min(1, Math.max(0, f)) * duration(rec));
  }

  private draw() {
    const { ctx, canvas, host } = this;
    const dpr = window.devicePixelRatio || 1;
    const w = host.clientWidth;
    const h = host.clientHeight;
    if (canvas.width !== Math.round(w * dpr) || canvas.height !== Math.round(h * dpr)) {
      canvas.width = Math.round(w * dpr);
      canvas.height = Math.round(h * dpr);
    }
    ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
    ctx.clearRect(0, 0, w, h);
    const rec = this.rec;
    if (!rec) return;

    const total = duration(rec);
    const x = (t: number) => PAD_X + (t / total) * (w - 2 * PAD_X);
    const waveTop = CUE_HEIGHT + 6;
    const waveBottom = h - TICK_HEIGHT;

    // Cues.
    ctx.font = '600 12px "Archivo Variable", sans-serif';
    ctx.textBaseline = "middle";
    for (const cue of rec.cues) {
      const x0 = x(cue.start_s);
      const x1 = x(cue.end_s);
      const active = this.time_s >= cue.start_s && this.time_s < cue.end_s;
      ctx.fillStyle = active ? COLORS.cueActive : COLORS.cue;
      ctx.fillRect(x0 + 1, 0, Math.max(0, x1 - x0 - 2), CUE_HEIGHT);
      ctx.save();
      ctx.beginPath();
      ctx.rect(x0 + 1, 0, Math.max(0, x1 - x0 - 2), CUE_HEIGHT);
      ctx.clip();
      ctx.fillStyle = active ? COLORS.text : COLORS.scrim;
      ctx.fillText(cue.name, x0 + 8, CUE_HEIGHT / 2 + 1);
      ctx.restore();
    }

    // Error waveform, scaled so the tolerance line sits at a readable height.
    const errors = rec.frames.error_m;
    const peak = Math.max(ERROR_TOLERANCE_M * 2, ...errors) * 1.1;
    const y = (err: number) => waveBottom - (err / peak) * (waveBottom - waveTop);
    const wave = new Path2D();
    wave.moveTo(x(rec.frames.t[0]), waveBottom);
    for (let i = 0; i < errors.length; i++) wave.lineTo(x(rec.frames.t[i]), y(errors[i]));
    wave.lineTo(x(total), waveBottom);
    wave.closePath();

    const toleranceY = y(ERROR_TOLERANCE_M);
    ctx.fillStyle = "rgba(140, 135, 125, 0.35)";
    ctx.fill(wave);
    ctx.save(); // the part above tolerance, in gel red
    ctx.beginPath();
    ctx.rect(0, waveTop - 2, w, toleranceY - waveTop + 2);
    ctx.clip();
    ctx.fillStyle = "rgba(255, 79, 79, 0.55)";
    ctx.fill(wave);
    ctx.restore();

    ctx.strokeStyle = COLORS.rule;
    ctx.setLineDash([3, 4]);
    ctx.beginPath();
    ctx.moveTo(PAD_X, toleranceY + 0.5);
    ctx.lineTo(w - PAD_X, toleranceY + 0.5);
    ctx.stroke();
    ctx.setLineDash([]);
    ctx.fillStyle = COLORS.scrim;
    ctx.font = '500 11px "Archivo Variable", sans-serif';
    ctx.textAlign = "right";
    ctx.fillText(`${Math.round(ERROR_TOLERANCE_M * 100)} cm`, w - PAD_X, toleranceY - 7);
    ctx.textAlign = "left";

    // Time ticks: the smallest step that leaves room for a label, labelled every second tick.
    const pxPerSecond = (w - 2 * PAD_X) / total;
    const step = [1, 2, 5, 10, 15, 30, 60].find((s) => s * pxPerSecond >= 22) ?? 60;
    ctx.fillStyle = COLORS.scrim;
    for (let k = 0; k * step <= total; k++) {
      const s = k * step;
      const tx = x(s);
      const labelled = k % 2 === 0;
      ctx.fillRect(Math.round(tx), waveBottom, 1, labelled ? 6 : 3);
      if (labelled) ctx.fillText(`${Math.floor(s / 60)}:${String(s % 60).padStart(2, "0")}`, tx + 3, h - 5);
    }

    // Playhead.
    const px = Math.round(x(rec.frames.t[frameAt(rec, this.time_s)])) + 0.5;
    ctx.strokeStyle = COLORS.tungsten;
    ctx.lineWidth = 1.5;
    ctx.beginPath();
    ctx.moveTo(px, 0);
    ctx.lineTo(px, waveBottom);
    ctx.stroke();
    ctx.lineWidth = 1;
    ctx.fillStyle = COLORS.tungsten;
    ctx.beginPath();
    ctx.moveTo(px - 5, 0);
    ctx.lineTo(px + 5, 0);
    ctx.lineTo(px, 6);
    ctx.closePath();
    ctx.fill();
  }
}
