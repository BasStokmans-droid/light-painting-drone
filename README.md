<h1 align="center">Light Painting Drone</h1>

<p align="center">
A small consumer drone that draws in the air with light. Indoors, in 3D, steered by a computer.
</p>

![A jellyfish, a fish, seaweed and waves, drawn in the air of a room with coloured light](docs/pictures/sea-photo.jpg)

<p align="center"><em>A sea, drawn by the drone in one flight on 14 December 2026.</em></p>

<div align="center">

| 122 seconds | about 2 m | 0.7 cm | 8 weeks |
|:---:|:---:|:---:|:---:|
| in one flight | wide, with real depth | typical shake of a line | from idea to this picture |

</div>

In a light painting, the camera collects the whole path of a moving light in one picture. I'm Bas Stokmans, and I
wanted a drone to hold the light.

The one I own is a DJI Mini 2, made for holiday videos. It has no light, it takes no orders from a computer, and indoors it
doesn't know exactly where it is. This project solves all three.

## How it works

| ![The drone on the floor, with its light on and a white ball on top](docs/pictures/drone-on-the-floor.jpg) | ![The drone hovering with its light on](docs/pictures/drone-with-light-and-marker.jpg) |
|:---:|:---:|

**The light** is a strip of eight LEDs. **The marker** is a ping-pong ball with the infrared LED of an old TV remote inside.
It blinks four times a second, and that rhythm is how two old **Oculus Rift sensors** tell the drone from every lamp in the
room.

```mermaid
flowchart LR
    drawing["<b>Drawing</b><br/>points, times, colours"] --> engine["<b>Engine</b><br/>C++ on a laptop"]
    engine -- speed --> tablet["<b>Bridge app</b><br/>speed limits"] --> drone["<b>DJI Mini 2</b>"]
    engine -- colour --> light["<b>Light</b><br/>ESP32"]
    light --- drone
    drone -. blinking marker .-> sensors["<b>2 Oculus Rift<br/>sensors</b>"] -- position --> engine
```

About 30 times a second, the engine compares where the drone is with where the drawing wants it, and sends a new speed.
The speed limits live in the tablet app, so a mistake on the laptop can't get past them. After 0.3 seconds
without a command, the app tells the drone to hover.

The electronics sit in a 3D-printed box on the drone's back. The last three versions, taken apart in a computer
render:

![Versions 8, 9 and 10 of the box, taken apart, side by side](docs/pictures/box-v8-v9-v10-exploded.jpg)

**[Turn version 10 around in 3D →](docs/models/light-box-v10.stl)**

### Building the light

<p align="center"><img src="docs/pictures/making-of/breadboard-to-first-light.gif" width="300" alt="Time-lapse: the light is wired on a breadboard, the strip lights up, two thumbs up"></p>

| ![The LED strip on its reel with the other parts](docs/pictures/making-of/parts.jpg) | ![The small soldered board held in two hands](docs/pictures/making-of/module.jpg) | ![The soldered board held on the back of the drone](docs/pictures/making-of/module-on-drone.jpg) |
|:---:|:---:|:---:|
| The parts | Soldered | On the drone |

## The story

### 1. Simulate first

*November.* Before anything flew, the drawings flew on the computer, with a drone that reacts late and drifts, like a real
one. The first fox came out with round corners and lines that don't quite close. Correcting mistakes afterwards is always
too late, so the drone also has to look ahead.

![A fox drawn by a simulated drone in the 3D viewer](docs/pictures/viewer-simulated-fox.png)

### 2. Give it eyes

The first eyes were webcams. They followed a chair, then a lamp, and in a dark room finally the light.

![Three webcam pictures: the tracker's circle on a chair, on a lamp, and on the light](docs/pictures/webcam-chair-lamp-light.jpg)

*14 November.* That was enough for the first flight with a camera in the loop. Left alone, the drone drifts
away. Then the code gives it one push, to measure how far it moves in the picture, and from there it holds the drone at the
orange cross. (Twice as fast as real.)

<img src="docs/pictures/webcam-first-hold.gif" width="100%" alt="The drone drifts away from its home point, gets one push back, and is then held there by the code">

### 3. Better eyes

A webcam sees nothing when the light is off, and a drawing needs dark gaps between its lines. Two old Oculus Rift sensors
see only infrared, so they can follow the marker all the time. Reading them took another driver and a new program.

*December.* On the first flight, one sensor followed the wrong light and the drone climbed towards the ceiling. Since then
every sensor has to prove that it can be trusted, and the pilot gets the drone back when it can't. Nine days later it flew
two full circles, on average within 3 cm of the line.

### 4. The night it started to draw

*13 December.* It began with a crash and a first, wobbly word. The word was readable, but every line shook. The cause was
politeness: as soon as the drone was 2 cm behind, the drawing stopped to wait for it, all the way through. Once it waited
less, the lines became calm, and at one in the morning the drone drew the sea.

![The same flight, replayed line by line from the flight log, as seen by both sensors](docs/pictures/sea-flight-replay.svg)

*The same flight, replayed from its log: where both sensors saw the drone, in the colour its light was told to have.*

**[Read the full story of that night →](docs/story-2026-12-13.md)**

## Problems worth telling

| What happened | What was really going on | What changed |
|---|---|---|
| The drone climbed towards the ceiling | One sensor was following another light | Jumps, distance and height are checked before a sensor is believed |
| It bounced against a wall that wasn't there | The code used a small straight box inside a crooked room | It now uses the crooked walls themselves, seen by both sensors |
| It drifted, however well it was corrected | Correcting the distance never quite cancels a steady push | It learns the push and leans against it |
| A word came out too small | The ruler was wrong: the drone moves further than it is asked | Measured with both sensors, the space was twice as large. The word grew to 1.8 m |
| A calculation said 446 seconds for a 202 second flight | Up and forward were swapped | A model is only trusted once it matches a real flight |

## Where it stands

- **Flown:** holding its place, circles, a word, and a 3D drawing with the light switching between the lines.
- **Not right yet:** the light switches about 0.3 seconds too early. You can see it in the tail of the fish. And the
  calibration still uses the wrong ruler, so drawings come out stretched.
- **Next:** exact light timing, a bigger space, and these two. They are ready, but have not flown yet.

![A black hole and a water lily, as calculated](docs/pictures/next-black-hole-and-water-lily.jpg)

<p align="center"><em>Calculated, not photographed: a black hole and a water lily.</em></p>

## Look inside

| Read | Code |
|---|---|
| [Project report](docs/project-report.md): status, results and design decisions | [`engine/`](engine): steering, calibration, safety and simulator, in C++20 |
| [Journey log](docs/journey-log.md): every step, including what went wrong | [`experiments/rift-sensor/`](experiments/rift-sensor): reading the Oculus sensors, in C++20 |
| [Build guide](docs/build-guide.md): from the parts to your first drawing | [`bridge-android/`](bridge-android): the tablet app, in Kotlin |
| [Wiring](docs/hardware/breadboard-ledstrip.svg): the light and the marker | [`firmware/`](firmware/esp32-light): the light, on an ESP32 |
| [Tests](engine/tests): 184 automated tests | [`viewer/`](viewer): the 3D viewer, in TypeScript and three.js |

---

<sub>Built on [OpenCV](https://opencv.org), [libusb](https://libusb.info),
[GoogleTest](https://github.com/google/googletest), [Rerun](https://rerun.io), [three.js](https://threejs.org) and the DJI
Mobile SDK. Reading the Rift sensors is based on the open driver by Philipp Zabel and Jan Schmidt in
[OpenHMD](https://github.com/thaytan/OpenHMD) (Boost Software License 1.0).</sub>
