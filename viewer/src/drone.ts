// The drone on stage: the DJI Mini 2 SE model if it is present locally, otherwise a simple
// stand-in. The model is not in git (see .gitignore): its copyright likely belongs to DJI.

import * as THREE from "three";
import { GLTFLoader } from "three/addons/loaders/GLTFLoader.js";

export interface DroneVisual {
  root: THREE.Group;
  led: THREE.Mesh; // the light on top; its colour follows the show
  rotors: THREE.Object3D[]; // spun while playing (empty for the real model)
  credit: string | null; // HTML attribution, when a third-party model is used
}

const MODEL_URLS = [
  "/models/dji-mini-2-se/scene.gltf",
  "/models/dji-mini-2-se/scene.glb",
  "/models/dji-mini-2-se/model.glb",
];

const MODEL_CREDIT =
  'Drone model: <a href="https://sketchfab.com/3d-models/dji-mini-2-se-784000e6d1f944459fb19a7f85487e0f" ' +
  'target="_blank" rel="noopener">DJI Mini 2 SE</a> by aurumjuda747, CC BY 4.0';

// A Mini 2 is about 0.29 m across with its arms unfolded.
const DRONE_SPAN_M = 0.29;

export async function createDrone(): Promise<DroneVisual> {
  const loaded = await loadModel();
  const visual = loaded ?? standIn();
  addLed(visual);
  return visual;
}

async function loadModel(): Promise<DroneVisual | null> {
  const loader = new GLTFLoader();
  for (const url of MODEL_URLS) {
    try {
      const gltf = await loader.loadAsync(url);
      const model = gltf.scene;
      fitToSpan(model, DRONE_SPAN_M);
      const root = new THREE.Group();
      root.add(model);
      return { root, led: new THREE.Mesh(), rotors: [], credit: MODEL_CREDIT };
    } catch {
      // Not there (or not a model): try the next name, then fall back to the stand-in.
    }
  }
  return null;
}

// Scales the model so its widest horizontal side is `span` metres, centred, resting at y = 0.
function fitToSpan(model: THREE.Object3D, span: number) {
  const box = new THREE.Box3().setFromObject(model);
  const size = box.getSize(new THREE.Vector3());
  model.scale.setScalar(span / Math.max(size.x, size.z));
  box.setFromObject(model);
  const center = box.getCenter(new THREE.Vector3());
  model.position.sub(new THREE.Vector3(center.x, box.min.y, center.z));
}

function standIn(): DroneVisual {
  const root = new THREE.Group();
  const shell = new THREE.MeshStandardMaterial({ color: 0x3a3936, roughness: 0.55, metalness: 0.1 });
  const dark = new THREE.MeshStandardMaterial({ color: 0x1e1d1b, roughness: 0.7 });

  const body = new THREE.Mesh(new THREE.BoxGeometry(0.075, 0.045, 0.14), shell);
  body.position.y = 0.03;
  root.add(body);

  const rotors: THREE.Object3D[] = [];
  const blade = new THREE.MeshBasicMaterial({ color: 0x8c877d, transparent: true, opacity: 0.18, side: THREE.DoubleSide });
  for (const [x, z] of [[1, 1], [-1, 1], [1, -1], [-1, -1]] as const) {
    const arm = new THREE.Mesh(new THREE.BoxGeometry(0.09, 0.012, 0.014), dark);
    arm.position.set(x * 0.055, 0.035, z * 0.06);
    arm.rotation.y = Math.atan2(z, x) * -1;
    root.add(arm);

    const motor = new THREE.Mesh(new THREE.CylinderGeometry(0.011, 0.011, 0.02, 16), dark);
    motor.position.set(x * 0.1, 0.045, z * 0.1);
    root.add(motor);

    const disc = new THREE.Mesh(new THREE.CircleGeometry(0.065, 32), blade);
    disc.rotation.x = -Math.PI / 2;
    disc.position.set(x * 0.1, 0.057, z * 0.1);
    root.add(disc);
    rotors.push(disc);
  }
  return { root, led: new THREE.Mesh(), rotors, credit: null };
}

function addLed(visual: DroneVisual) {
  const box = new THREE.Box3().setFromObject(visual.root);
  // toneMapped: false keeps the LED at full brightness so the bloom pass makes it glow.
  const led = new THREE.Mesh(
    new THREE.SphereGeometry(0.014, 20, 12),
    new THREE.MeshBasicMaterial({ color: 0x000000, toneMapped: false }),
  );
  led.position.y = box.max.y + 0.012;
  visual.root.add(led);
  visual.led = led;
}
