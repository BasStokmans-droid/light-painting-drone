// The 3D stage: a black room, the drone, and the light trail rendered like a long exposure.

import * as THREE from "three";
import { OrbitControls } from "three/addons/controls/OrbitControls.js";
import { EffectComposer } from "three/addons/postprocessing/EffectComposer.js";
import { OutputPass } from "three/addons/postprocessing/OutputPass.js";
import { RenderPass } from "three/addons/postprocessing/RenderPass.js";
import { UnrealBloomPass } from "three/addons/postprocessing/UnrealBloomPass.js";

import { createDrone, type DroneVisual } from "./drone";
import { frameAt, isOff, toRgb, type Recording, type Vec3 } from "./recording";

export type CameraMode = "audience" | "orbit" | "top";

export const ERROR_TOLERANCE_M = 0.05;

const SCRIM = 0x8c877d;
const GEL_RED = 0xff4f4f;
const BLOOM_STAGE = 0.9;
const BLOOM_DEVELOP = 1.25;

// Engine axes (x right, y away from the camera, z up) -> three.js axes (x right, y up, z toward us).
function toThree(p: Vec3, out = new THREE.Vector3()): THREE.Vector3 {
  return out.set(p[0], p[2], -p[1]);
}

export class Stage {
  readonly ready: Promise<void>;
  // Called when the person drags the view, so the camera buttons can switch to "Orbit".
  onUserOrbit: (() => void) | null = null;

  private readonly renderer: THREE.WebGLRenderer;
  private readonly scene = new THREE.Scene();
  private readonly camera = new THREE.PerspectiveCamera(36, 1, 0.05, 100);
  private readonly controls: OrbitControls;
  private readonly composer: EffectComposer;
  private readonly bloom: UnrealBloomPass;

  private readonly set = new THREE.Group(); // floor and grid
  private readonly showLayer = new THREE.Group(); // planned path, target, error line
  private readonly ledLight = new THREE.PointLight(0x000000, 0, 0, 2);
  private readonly followSpot = new THREE.SpotLight(0xffd9a8, 320, 0, 0.16, 0.7, 2);
  private readonly target: THREE.Mesh;
  private readonly errorLine: THREE.Line;
  private readonly glowTexture = makeGlowTexture();

  private drone: DroneVisual | null = null;
  private planLine: THREE.Line | null = null;
  private trail: Trail | null = null;
  private rec: Recording | null = null;
  private center = new THREE.Vector3(0, 1.5, 0);
  private viewDistance = 5;
  private playing = false;
  private developing = false;
  private tween: CameraTween | null = null;
  private readonly reducedMotion = matchMedia("(prefers-reduced-motion: reduce)").matches;
  private lastFrameMs = performance.now();

  constructor(private readonly canvas: HTMLCanvasElement) {
    // preserveDrawingBuffer lets "Save photo" read the finished image back.
    this.renderer = new THREE.WebGLRenderer({ canvas, antialias: true, preserveDrawingBuffer: true });
    this.renderer.setPixelRatio(Math.min(window.devicePixelRatio, 2));
    this.renderer.toneMapping = THREE.ACESFilmicToneMapping;
    this.renderer.setClearColor(0x000000);

    this.scene.fog = new THREE.Fog(0x000000, 8, 22);
    this.controls = new OrbitControls(this.camera, canvas);
    this.controls.enableDamping = true;
    this.controls.addEventListener("start", () => {
      if (!this.tween) this.onUserOrbit?.();
    });

    this.composer = new EffectComposer(this.renderer);
    this.composer.addPass(new RenderPass(this.scene, this.camera));
    this.bloom = new UnrealBloomPass(new THREE.Vector2(1, 1), BLOOM_STAGE, 0.5, 0.1);
    this.composer.addPass(this.bloom);
    this.composer.addPass(new OutputPass());

    this.buildSet();
    this.scene.add(this.set, this.showLayer);

    this.target = new THREE.Mesh(
      new THREE.RingGeometry(0.028, 0.034, 40),
      new THREE.MeshBasicMaterial({ color: SCRIM, transparent: true, opacity: 0.7 }),
    );
    this.errorLine = new THREE.Line(
      new THREE.BufferGeometry().setFromPoints([new THREE.Vector3(), new THREE.Vector3()]),
      new THREE.LineBasicMaterial({ color: SCRIM, transparent: true, opacity: 0.8 }),
    );
    this.showLayer.add(this.target, this.errorLine);

    new ResizeObserver(() => this.resize()).observe(canvas.parentElement ?? canvas);
    this.resize();
    this.ready = createDrone().then((drone) => {
      this.drone = drone;
      drone.led.add(this.ledLight);
      this.followSpot.target = drone.root;
      this.scene.add(drone.root);
      if (this.rec) this.setTime(0);
    });
    this.renderer.setAnimationLoop(() => this.frame());
  }

  get credit(): string | null {
    return this.drone?.credit ?? null;
  }

  setRecording(rec: Recording) {
    this.rec = rec;
    this.planLine?.removeFromParent();
    this.trail?.dispose();

    const planPoints = rec.plan.map((wp) => toThree(wp.p));
    this.planLine = new THREE.Line(
      new THREE.BufferGeometry().setFromPoints(planPoints),
      new THREE.LineDashedMaterial({ color: SCRIM, dashSize: 0.035, gapSize: 0.03, transparent: true, opacity: 0.45 }),
    );
    this.planLine.computeLineDistances();
    this.showLayer.add(this.planLine);

    this.trail = new Trail(rec, this.glowTexture);
    this.scene.add(this.trail.object);

    // Frame the show: centre of the planned path, distance so it fills about 60% of the view.
    const box = new THREE.Box3().setFromPoints(planPoints);
    box.getCenter(this.center);
    const size = box.getSize(new THREE.Vector3());
    const fov = THREE.MathUtils.degToRad(this.camera.fov);
    this.viewDistance = Math.max(2.5, (Math.max(size.x, size.y) / (2 * Math.tan(fov / 2))) * 1.65);
    this.setCamera("audience", true);
    this.setTime(0);
  }

  setTime(time_s: number) {
    const rec = this.rec;
    if (!rec) return;
    const i = frameAt(rec, time_s);
    const led = rec.frames.led[i];
    const dronePos = toThree(rec.frames.drone[i]);
    const targetPos = toThree(rec.frames.target[i]);

    if (this.drone) {
      this.drone.root.position.copy(dronePos);
      const [r, g, b] = toRgb(led);
      const ledMaterial = this.drone.led.material as THREE.MeshBasicMaterial;
      ledMaterial.color.setRGB(r / 255, g / 255, b / 255, THREE.SRGBColorSpace);
      this.ledLight.color.copy(ledMaterial.color);
      this.ledLight.intensity = isOff(led) ? 0 : 2.2;
    }
    this.trail?.showUntil(time_s);

    this.target.position.copy(targetPos);
    const ends = this.errorLine.geometry.attributes.position as THREE.BufferAttribute;
    ends.setXYZ(0, targetPos.x, targetPos.y, targetPos.z);
    ends.setXYZ(1, dronePos.x, dronePos.y, dronePos.z);
    ends.needsUpdate = true;
    const over = rec.frames.error_m[i] > ERROR_TOLERANCE_M;
    (this.errorLine.material as THREE.LineBasicMaterial).color.setHex(over ? GEL_RED : SCRIM);
  }

  setPlaying(playing: boolean) {
    this.playing = playing;
  }

  setCamera(mode: CameraMode, instant = false) {
    const c = this.center;
    const d = this.viewDistance;
    const to =
      mode === "audience"
        ? new THREE.Vector3(c.x, c.y, c.z + d)
        : mode === "top"
          ? new THREE.Vector3(c.x, c.y + d * 1.2, c.z + 0.001)
          : new THREE.Vector3(c.x + d * 0.75, c.y + d * 0.35, c.z + d * 0.75);
    if (instant || this.reducedMotion) {
      this.camera.position.copy(to);
      this.controls.target.copy(c);
      this.tween = null;
    } else {
      this.tween = {
        fromPos: this.camera.position.clone(),
        fromTarget: this.controls.target.clone(),
        toPos: to,
        toTarget: c.clone(),
        startMs: performance.now(),
        durationMs: 700,
      };
    }
  }

  // Develop: only the light painting stays, like the finished long-exposure photo.
  setDevelop(on: boolean) {
    this.developing = on;
    this.set.visible = !on;
    this.showLayer.visible = !on;
    this.followSpot.visible = !on;
    if (this.drone) this.drone.root.visible = !on;
    this.bloom.strength = on ? BLOOM_DEVELOP : BLOOM_STAGE;
    if (on) this.setCamera("audience");
  }

  savePhoto(fileName: string) {
    this.composer.render();
    this.canvas.toBlob((blob) => {
      if (!blob) return;
      const link = document.createElement("a");
      link.href = URL.createObjectURL(blob);
      link.download = fileName;
      link.click();
      URL.revokeObjectURL(link.href);
    }, "image/png");
  }

  private buildSet() {
    const floor = new THREE.Mesh(
      new THREE.PlaneGeometry(60, 60),
      new THREE.MeshStandardMaterial({ color: 0x0b0b0a, roughness: 0.82, metalness: 0 }),
    );
    floor.rotation.x = -Math.PI / 2;
    this.set.add(floor);

    const grid = new THREE.GridHelper(10, 20, 0x3d3a35, 0x24221f);
    grid.position.y = 0.001;
    this.set.add(grid);

    // Spike marks: the taped crosses that mark positions on a theatre floor.
    const mark = new THREE.LineSegments(
      new THREE.BufferGeometry().setFromPoints([
        new THREE.Vector3(-0.12, 0.002, 0), new THREE.Vector3(0.12, 0.002, 0),
        new THREE.Vector3(0, 0.002, -0.12), new THREE.Vector3(0, 0.002, 0.12),
      ]),
      new THREE.LineBasicMaterial({ color: 0xe6e3dc, transparent: true, opacity: 0.35 }),
    );
    this.set.add(mark);

    this.scene.add(new THREE.HemisphereLight(0xb8b2a6, 0x000000, 0.22));
    // A soft tungsten follow spot from the front of house keeps the drone readable in the dark.
    this.followSpot.position.set(0, 6.5, 7);
    this.scene.add(this.followSpot);
  }

  private resize() {
    const parent = this.canvas.parentElement;
    const w = parent?.clientWidth ?? 1;
    const h = parent?.clientHeight ?? 1;
    this.renderer.setSize(w, h, false);
    this.composer.setSize(w, h);
    this.bloom.resolution.set(w, h);
    this.camera.aspect = w / h;
    this.camera.updateProjectionMatrix();
  }

  private frame() {
    const now = performance.now();
    const dt = (now - this.lastFrameMs) / 1000;
    this.lastFrameMs = now;

    if (this.tween) {
      const k = Math.min(1, (now - this.tween.startMs) / this.tween.durationMs);
      const e = k < 0.5 ? 4 * k * k * k : 1 - (-2 * k + 2) ** 3 / 2; // ease in-out
      this.camera.position.lerpVectors(this.tween.fromPos, this.tween.toPos, e);
      this.controls.target.lerpVectors(this.tween.fromTarget, this.tween.toTarget, e);
      if (k >= 1) this.tween = null;
    }
    this.controls.update();

    if (this.playing && this.drone && !this.developing) {
      for (const rotor of this.drone.rotors) rotor.rotation.z += dt * 40;
    }
    this.target.quaternion.copy(this.camera.quaternion);
    this.composer.render();
  }
}

interface CameraTween {
  fromPos: THREE.Vector3;
  fromTarget: THREE.Vector3;
  toPos: THREE.Vector3;
  toTarget: THREE.Vector3;
  startMs: number;
  durationMs: number;
}

// The light trail: soft additive points along the flown path. Drawn twice: a wide dim glow and a
// narrow bright core, which together read like light burned into a long exposure.
class Trail {
  readonly object = new THREE.Group();
  private readonly times: Float32Array;
  private readonly layers: THREE.Points[] = [];

  constructor(rec: Recording, texture: THREE.Texture) {
    const { t, drone, led } = rec.frames;
    // Points are spaced by distance, not by time: additive light piles up where points overlap, and
    // equal spacing keeps a slow stroke from burning out to white.
    const spacing_m = 0.01;
    const positions: number[] = [];
    const colors: number[] = [];
    const cores: number[] = [];
    const times: number[] = [];
    const a = new THREE.Vector3();
    const b = new THREE.Vector3();
    const color = new THREE.Color();
    let carry_m = spacing_m; // distance flown since the last point; starts full so the first point is placed

    const push = (p: THREE.Vector3, rgb: [number, number, number], time: number) => {
      positions.push(p.x, p.y, p.z);
      color.setRGB(rgb[0] / 255, rgb[1] / 255, rgb[2] / 255, THREE.SRGBColorSpace);
      colors.push(color.r, color.g, color.b);
      // The core is the same colour lifted slightly toward white, like a hot centre.
      cores.push(0.12 + color.r * 0.88, 0.12 + color.g * 0.88, 0.12 + color.b * 0.88);
      times.push(time);
    };

    for (let i = 0; i < t.length; i++) {
      if (isOff(led[i])) {
        carry_m = spacing_m; // a new stroke starts with a point right where the light comes on
        continue;
      }
      const rgb = toRgb(led[i]);
      toThree(drone[i], a);
      if (carry_m >= spacing_m) {
        push(a, rgb, t[i]);
        carry_m = 0;
      }
      const next = i + 1 < t.length && !isOff(led[i + 1]);
      if (!next) continue;
      toThree(drone[i + 1], b);
      carry_m += a.distanceTo(b);
      while (carry_m >= spacing_m) {
        carry_m -= spacing_m;
        const f = 1 - carry_m / Math.max(a.distanceTo(b), 1e-9);
        push(a.clone().lerp(b, f), rgb, t[i] + (t[i + 1] - t[i]) * f);
      }
    }
    this.times = Float32Array.from(times);

    const position = new THREE.Float32BufferAttribute(positions, 3);
    const layer = (rgb: number[], size: number, opacity: number) => {
      const geometry = new THREE.BufferGeometry();
      geometry.setAttribute("position", position);
      geometry.setAttribute("color", new THREE.Float32BufferAttribute(rgb, 3));
      const material = new THREE.PointsMaterial({
        size,
        map: texture,
        vertexColors: true,
        transparent: true,
        opacity,
        depthWrite: false,
        blending: THREE.AdditiveBlending,
        toneMapped: false,
      });
      const points = new THREE.Points(geometry, material);
      points.frustumCulled = false;
      this.layers.push(points);
      this.object.add(points);
    };
    layer(colors, 0.14, 0.3);
    layer(cores, 0.03, 0.85);
  }

  // Show only the light burned in up to this moment.
  showUntil(time_s: number) {
    let lo = 0;
    let hi = this.times.length;
    while (lo < hi) {
      const mid = (lo + hi) >> 1;
      if (this.times[mid] <= time_s) lo = mid + 1;
      else hi = mid;
    }
    for (const points of this.layers) points.geometry.setDrawRange(0, lo);
  }

  dispose() {
    this.object.removeFromParent();
    for (const points of this.layers) {
      points.geometry.dispose();
      (points.material as THREE.Material).dispose();
    }
  }
}

// A soft round dot that fades to transparent: the shape of each light point.
export function makeGlowTexture(): THREE.Texture {
  const size = 64;
  const canvas = document.createElement("canvas");
  canvas.width = canvas.height = size;
  const ctx = canvas.getContext("2d")!;
  const g = ctx.createRadialGradient(size / 2, size / 2, 0, size / 2, size / 2, size / 2);
  g.addColorStop(0, "rgba(255,255,255,1)");
  g.addColorStop(0.25, "rgba(255,255,255,0.6)");
  g.addColorStop(1, "rgba(255,255,255,0)");
  ctx.fillStyle = g;
  ctx.fillRect(0, 0, size, size);
  const texture = new THREE.CanvasTexture(canvas);
  texture.colorSpace = THREE.SRGBColorSpace;
  return texture;
}
