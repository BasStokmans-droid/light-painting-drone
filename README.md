<h1 align="center">Light Painting Drone</h1>

<p align="center">A holiday drone that paints in the air with light. Indoors, in 3D, steered by my own software.</p>

<p align="center">
<img src="https://img.shields.io/badge/C%2B%2B20-00599C?style=flat-square&logo=cplusplus&logoColor=white" alt="C++20">
<img src="https://img.shields.io/badge/OpenCV-5C3EE8?style=flat-square&logo=opencv&logoColor=white" alt="OpenCV">
<img src="https://img.shields.io/badge/Kotlin-7F52FF?style=flat-square&logo=kotlin&logoColor=white" alt="Kotlin">
<img src="https://img.shields.io/badge/ESP32-E7352C?style=flat-square&logo=espressif&logoColor=white" alt="ESP32">
<img src="https://img.shields.io/badge/TypeScript-3178C6?style=flat-square&logo=typescript&logoColor=white" alt="TypeScript">
</p>

![A jellyfish, a fish, seaweed and waves, drawn in the air of a room with coloured light](docs/pictures/sea-photo.jpg)

<p align="center"><em>Every line in this picture was drawn by the drone, in one flight.</em></p>

<p align="center">
<a href="docs/the-whole-story.md"><b>The whole story</b></a> ·
<a href="docs/build-guide.md"><b>Build guide</b></a> ·
<a href="docs/project-report.md"><b>Results and design</b></a>
</p>

## How it works

You give it a drawing, and it flies the lines with a light on its nose. The drone is an ordinary DJI Mini 2. It takes
no orders from a computer, has no light, and doesn't know exactly where it is indoors. So I built those three things.

```mermaid
flowchart LR
    drawing["<b>Drawing</b>"] --> pc["<b>PC</b><br/>decides where to fly"]
    pc -- speed --> drone["<b>Drone</b>"]
    pc -- colour --> light["<b>Light</b>"] --- drone
    drone -. infrared marker .-> eyes["<b>Two sensors</b><br/>see where it is"] -- position --> pc
```

## Steering it from a PC

**Problem.** The drone only listens to its remote, and the remote only talks to a phone or tablet. A PC can't join in.

**Solution.** I wrote an Android app that sits in between and passes the PC's commands on.

```mermaid
flowchart LR
    pc["<b>PC</b><br/>my C++ program"] -- WiFi --> app["<b>Tablet</b><br/>my app"] -- USB --> remote["<b>Remote</b>"] -- radio --> drone["<b>Drone</b>"]
```

The app is also the safety net. It limits the speed, and when the PC goes quiet, it makes the drone hover.

## The light

**Problem.** The light has to change colour in mid-air, and be small enough to fly.

**Solution.** Eight LEDs on a controller the size of a thumb, switched over WiFi, in a box I 3D-printed.

| <img src="docs/pictures/light-first-build.gif" width="270" alt="Hands build the circuit on a breadboard, step by step, until the strip lights up green"> | <img src="docs/pictures/light-cat-inspection.jpg" width="360" alt="A calico cat stands over the breadboard and looks at the wiring"> |
|:---:|:---:|
| First light | Quality control |

<p align="center"><img src="docs/hardware/wiring-overview.svg" width="640" alt="The wiring of the controller, the LED strip and the infrared marker on a breadboard"></p>

<p align="center"><img src="docs/pictures/box-v8-v9-v10-exploded.jpg" width="640" alt="Three versions of the 3D-printed box, taken apart, side by side"></p>

<p align="center"><a href="docs/models/light-box-v10.stl">Turn the box around in 3D →</a></p>

## Its eyes

**Problem.** A webcam loses the drone as soon as the light goes off. Before that, it had been happily following a chair.

**Solution.** Two sensors from an old Oculus Rift, which only see infrared. I wrote a program that reads them without the
headset, building on the open [OpenHMD](https://github.com/thaytan/OpenHMD) driver. The drone carries a marker that blinks,
which is how the program tells it from a lamp.

| <img src="docs/pictures/rift-sensor-in-hand.jpg" width="270" alt="A black cylinder with a dark glass front, held in a hand"> | <img src="docs/pictures/box-v10-printed-ball.jpg" width="270" alt="A ping-pong ball on the round mount of the printed box"> | <img src="docs/pictures/infrared-light-seen-by-a-sensor.gif" width="270" alt="An infrared light flashing in a black picture"> |
|:---:|:---:|:---:|
| The sensor | The marker: a TV remote's LED in a ping-pong ball | Infrared, as the sensor sees it |

## Staying inside the room

**Problem.** The program knew where the drone was, but not where the walls were.

**Solution.** I fly the drone to eight corners and press a key at each one. The program turns them into a space, crooked walls
and all, fits the drawing inside, and keeps the drone away from the edges.

<p align="center"><img src="docs/pictures/flight-space-turning.gif" width="720" alt="The marked flight space turning slowly, with the sea drawing inside"></p>

## What went wrong

| What happened | Why | What I changed |
|---|---|---|
| It flew towards the ceiling | One sensor was following another light | A sensor now has to prove it can be trusted |
| It bounced off a wall that wasn't there | I had put a straight box inside a crooked room | The real, crooked walls count |
| Every line shook | The drawing kept stopping to wait for the drone | It waits less while the light is on |

## Where it stands

It draws complete 3D pictures, with the light switching between the lines. Not perfect yet: the light switches a moment too
early, and drawings come out stretched. After that, these two are waiting to be flown:

<p align="center"><img src="docs/pictures/next-black-hole-and-water-lily.jpg" width="640" alt="A black hole and a water lily, as calculated"></p>

## The code

| Folder | What it does |
|---|---|
| [`engine`](engine) | Steering, calibration and safety, in C++20 with 184 automated tests |
| [`experiments/rift-sensor`](experiments/rift-sensor) | Reads the Rift sensors and finds the marker, in C++20 |
| [`bridge-android`](bridge-android) | The tablet app, in Kotlin |
| [`firmware`](firmware/esp32-light) | The light and the blinking marker, on an ESP32 |
| [`viewer`](viewer) | Shows drawings in 3D, in TypeScript with three.js |

<sub>Made by Bas Stokmans. Built on [OpenCV](https://opencv.org), [libusb](https://libusb.info),
[GoogleTest](https://github.com/google/googletest), [Rerun](https://rerun.io), [three.js](https://threejs.org) and the DJI Mobile
SDK. Reading the Rift sensors is based on the driver by Philipp Zabel and Jan Schmidt in OpenHMD (Boost Software License 1.0).</sub>
