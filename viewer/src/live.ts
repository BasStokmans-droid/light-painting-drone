// The live view of the simulated room (lpd_room_sim): the marked flight space, the drone where it
// really is, the thin line it flew and the light it left behind, like a long exposure.

import "@fontsource-variable/archivo/wdth.css";
import "./style.css";
import * as THREE from "three";
import { OrbitControls } from "three/addons/controls/OrbitControls.js";

import { createDrone } from "./drone";
import { isOff, toRgb, type Rgbw, type Vec3 } from "./recording";
import { makeGlowTexture } from "./stage";

interface RoomNow {
  time_s: number;
  drone: Vec3;
  light: Rgbw;
  code_steers: boolean;
  corners: Vec3[];
}

// Walls of the space, by corner: the same as engine/include/lpd/box_walls.hpp.
const WALLS = [[0, 1, 2, 3], [4, 5, 6, 7], [0, 1, 5, 4], [1, 2, 6, 5], [2, 3, 7, 6], [3, 0, 4, 7]];
const WALL_COLOR = 0x28a0e6; // as the tracker draws it
const FLOWN_COLOR = 0x8c877d;
const MAX_POINTS = 60000;
const LIGHT_SPACING_M = 0.004;

// Seen from the front sensor, which the drone faces: its right is on our left.
const toScene = (p: Vec3) => new THREE.Vector3(-p[0], p[2], p[1]);

const element = <T extends HTMLElement>(selector: string) => document.querySelector<T>(selector)!;
const canvas = element<HTMLCanvasElement>("#scene");
const status = element<HTMLOutputElement>("#status");

const renderer = new THREE.WebGLRenderer({ canvas, antialias: true });
renderer.setPixelRatio(Math.min(window.devicePixelRatio, 2));
const scene = new THREE.Scene();
scene.add(new THREE.HemisphereLight(0xffffff, 0x444444, 2.5));
const camera = new THREE.PerspectiveCamera(36, 1, 0.05, 50);
const controls = new OrbitControls(camera, canvas);
const middle = new THREE.Vector3(0, 0.15, 0);

// A list of points that grows while the drone flies.
class GrowingPoints {
  readonly geometry = new THREE.BufferGeometry();
  private count = 0;
  private last: THREE.Vector3 | null = null;

  constructor(private readonly spacing_m: number) {
    for (const name of ["position", "color"])
      this.geometry.setAttribute(name, new THREE.BufferAttribute(new Float32Array(MAX_POINTS * 3), 3));
    this.clear();
  }
  // Adds points from the last one up to here, evenly spaced, so a slow drone isn't brighter.
  extend(to: THREE.Vector3, color: THREE.Color) {
    if (!this.last) return this.push(to, color);
    const from = this.last.clone();
    const step = this.spacing_m / from.distanceTo(to);
    for (let part = step; part <= 1; part += step) this.push(from.clone().lerp(to, part), color);
  }
  lift() {
    this.last = null;
  }
  clear() {
    this.count = 0;
    this.lift();
    this.geometry.setDrawRange(0, 0);
  }
  private push(at: THREE.Vector3, color: THREE.Color) {
    if (this.count === MAX_POINTS) return;
    this.geometry.attributes.position.setXYZ(this.count, at.x, at.y, at.z);
    this.geometry.attributes.color.setXYZ(this.count, color.r, color.g, color.b);
    this.geometry.attributes.position.needsUpdate = true;
    this.geometry.attributes.color.needsUpdate = true;
    this.geometry.setDrawRange(0, ++this.count);
    this.last = at.clone();
  }
}

const flown = new GrowingPoints(0.01);
const flownLine = new THREE.Line(
  flown.geometry,
  new THREE.LineBasicMaterial({ color: FLOWN_COLOR, transparent: true, opacity: 0.35 }),
);
const light = new GrowingPoints(LIGHT_SPACING_M);
const glow = makeGlowTexture();
for (const object of [
  flownLine,
  ...[[0.09, 0.22], [0.026, 0.9]].map(
    ([size, opacity]) =>
      new THREE.Points(
        light.geometry,
        new THREE.PointsMaterial({
          size,
          opacity,
          map: glow,
          vertexColors: true,
          transparent: true,
          depthWrite: false,
          blending: THREE.AdditiveBlending,
        }),
      ),
  ),
]) {
  object.frustumCulled = false;
  scene.add(object);
}

const drone = await createDrone();
drone.root.visible = false;
scene.add(drone.root);

const space = new THREE.Group();
scene.add(space);
function drawSpace(corners: Vec3[]) {
  const at = corners.map(toScene);
  for (const [a, b, c, d] of WALLS) {
    const wall = new THREE.BufferGeometry().setFromPoints([at[a], at[b], at[c], at[a], at[c], at[d]]);
    space.add(
      new THREE.Mesh(
        wall,
        new THREE.MeshBasicMaterial({
          color: WALL_COLOR, transparent: true, opacity: 0.07, side: THREE.DoubleSide, depthWrite: false,
        }),
      ),
      new THREE.LineLoop(
        new THREE.BufferGeometry().setFromPoints([at[a], at[b], at[c], at[d]]),
        new THREE.LineBasicMaterial({ color: WALL_COLOR }),
      ),
    );
  }
}

let size = 1; // of the space, against the real room: the views step back for a bigger one
let photo = false;
let lastTime_s = Infinity;
import.meta.hot?.on("room:now", (now: RoomNow) => {
  if (now.time_s < lastTime_s) {
    // A new simulation started.
    flown.clear();
    light.clear();
    space.clear();
    drawSpace(now.corners);
    size = Math.abs(now.corners[4][0] - now.corners[5][0]) / 2.4;
    look("front");
  }
  lastTime_s = now.time_s;
  const at = toScene(now.drone);
  const off = isOff(now.light);
  const [r, g, b] = toRgb(now.light);
  const color = new THREE.Color().setRGB(r / 255, g / 255, b / 255, THREE.SRGBColorSpace);
  drone.root.visible = !photo;
  // The light is on top of the drone; the tracker follows the marker there.
  drone.root.position.copy(at).y -= drone.led.position.y;
  (drone.led.material as THREE.MeshBasicMaterial).color.copy(color);
  flown.extend(at, color);
  if (off) light.lift();
  else light.extend(at, color);
  status.value = `${now.code_steers ? "The code steers" : "The remote steers"}, light ${off ? "off" : "on"}, ${now.time_s.toFixed(0)} s`;
});

const VIEWS: Record<string, THREE.Vector3> = {
  front: new THREE.Vector3(0, 0.15, 4.2),
  corner: new THREE.Vector3(2.9, 1.6, 2.9),
  top: new THREE.Vector3(0, 4.4, 0.01),
};
function look(view: string) {
  camera.position.copy(VIEWS[view]).multiplyScalar(size);
  controls.target.copy(middle).multiplyScalar(size);
  for (const button of document.querySelectorAll<HTMLButtonElement>("[data-view]"))
    button.setAttribute("aria-pressed", String(button.dataset.view === view));
}
for (const button of document.querySelectorAll<HTMLButtonElement>("[data-view]"))
  button.addEventListener("click", () => look(button.dataset.view!));

// Photo: only the light, as the camera would keep it.
const photoButton = element<HTMLButtonElement>("#photo");
photoButton.addEventListener("click", () => {
  photo = !photo;
  photoButton.setAttribute("aria-pressed", String(photo));
  space.visible = flownLine.visible = !photo;
  drone.root.visible = !photo;
});
element("#clear").addEventListener("click", () => light.clear());

new ResizeObserver(() => {
  const { clientWidth: width, clientHeight: height } = canvas.parentElement!;
  renderer.setSize(width, height, false);
  camera.aspect = width / height;
  // In a narrow window, wide enough to keep the whole space in view.
  camera.fov = camera.aspect < 1.3 ? THREE.MathUtils.radToDeg(2 * Math.atan(0.42 / camera.aspect)) : 36;
  camera.updateProjectionMatrix();
}).observe(canvas.parentElement!);
look("front");
renderer.setAnimationLoop(() => {
  controls.update();
  renderer.render(scene, camera);
});
