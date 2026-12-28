<h1 align="center">Light Painting Drone</h1>

<p align="center">A holiday drone that paints in the air with light. Indoors, in 3D, steered by my own software.</p>

<p align="center">
<img src="https://img.shields.io/badge/C%2B%2B20-00599C?style=flat-square&logo=cplusplus&logoColor=white" alt="C++20">
<img src="https://img.shields.io/badge/OpenCV-5C3EE8?style=flat-square&logo=opencv&logoColor=white" alt="OpenCV">
<img src="https://img.shields.io/badge/Kotlin-7F52FF?style=flat-square&logo=kotlin&logoColor=white" alt="Kotlin">
<img src="https://img.shields.io/badge/ESP32-E7352C?style=flat-square&logo=espressif&logoColor=white" alt="ESP32">
<img src="https://img.shields.io/badge/TypeScript-3178C6?style=flat-square&logo=typescript&logoColor=white" alt="TypeScript">
</p>

<p align="center">
<img src="docs/pictures/word-photo.jpg" width="46.3%" alt="The word VERiTY in white light with blue rays around it, drawn in the air of a room">
<img src="docs/pictures/sea-photo.jpg" width="52.1%" alt="A jellyfish, a fish, seaweed and waves, drawn in the air of a room with coloured light">
</p>

<p align="center"><em>Drawn in the air by the drone: a word in one flight, a sea in another.</em></p>

<p align="center">
<a href="docs/the-whole-story.md"><b>The whole story</b></a> ·
<a href="docs/build-guide.md"><b>Build guide</b></a> ·
<a href="docs/project-report.md"><b>Results and design</b></a>
</p>

I had a drone for holiday videos, and I wanted it to paint. There were three things in the way. It takes no orders from a
computer. It has no light. And indoors, it doesn't know exactly where it is.

This is what it became:

<p align="center"><img src="docs/pictures/box-v10-on-drone.jpg" width="720" alt="A DJI Mini 2 with a dark box on its back and a white ball on top"></p>

<p align="center"><em>A computer render. The box holds the light, and the white ball is how the drone gets seen.</em></p>

## Getting a computer to steer it

Everything depended on this one. The drone only listens to its remote, and the remote only talks to a phone or a tablet.
There is no place for a PC in that chain, so I made one: an Android app that takes orders from my program and passes them on.

```mermaid
flowchart LR
    pc["<b>PC</b><br/>my program"] -- WiFi --> app["<b>Tablet</b><br/>my app"] -- USB --> remote["<b>Remote</b>"] -- radio --> drone["<b>Drone</b>"]
```

The first time, it refused to start its motors. Then it started, but couldn't hold still, because my room was too dark for the
sensors in its belly. A lamp on the floor fixed that, and it moved because a program told it to.

The app is also the one that keeps its head. It limits the speed, and if my program goes quiet, the drone stops and hovers.

## Giving it a light

Eight LEDs, and a controller the size of a thumb that changes their colour over WiFi. It fought back. The strip stayed dark,
then showed the wrong colours, then worked on a cable but not on its battery. That last one was a single bad solder joint.

| <img src="docs/pictures/light-first-build.gif" width="270" alt="Hands build the circuit on a breadboard, step by step, until the strip lights up green"> | <img src="docs/pictures/light-cat-inspection.jpg" width="360" alt="A calico cat stands over the breadboard and looks at the wiring"> |
|:---:|:---:|
| First light | Quality control |

<p align="center"><img src="docs/hardware/wiring-overview.svg" width="640" alt="The wiring of the controller, the LED strip and the infrared marker on a breadboard"></p>

A breadboard doesn't fly, so it all moved to one small board, in a box I 3D-printed. It took ten versions.
[Turn the last one around in 3D →](docs/models/light-box-v10.stl)

<p align="center"><img src="docs/pictures/box-v8-v9-v10-exploded.jpg" width="640" alt="The last three versions of the 3D-printed box, taken apart, side by side"></p>

## Teaching it where it is

I started with a webcam that looked for the light. It reported that it had found it in every single picture. It was following
a chair.

In the dark it did work, until I thought about what a drawing is. There are gaps between the lines, and in a gap the light is
off. Then a webcam sees nothing at all.

But I had an old Oculus Rift, and its two sensors only see infrared. They were made to follow a headset, and Windows doesn't
even recognise them as cameras. The people behind [OpenHMD](https://github.com/thaytan/OpenHMD) had worked out how they talk.
With that as my map, I got them running without the headset.

Lamps glow in infrared too. So I took the LED out of a TV remote, put it in a ping-pong ball, and made it blink. Lamps don't
blink like that.

| <img src="docs/pictures/rift-sensor-in-hand.jpg" width="270" alt="A black cylinder with a dark glass front, held in a hand"> | <img src="docs/pictures/box-v10-printed-ball.jpg" width="270" alt="A ping-pong ball on the round mount of the printed box"> | <img src="docs/pictures/infrared-light-seen-by-a-sensor.gif" width="270" alt="An infrared light flashing in a black picture"> |
|:---:|:---:|:---:|
| A Rift sensor | The ball that blinks | Infrared, as the sensor sees it |

On its first flight with these eyes, it held its place, started a circle, and then flew at the ceiling. One sensor had locked on to another
light, thought the drone was too low, and kept sending it up. Since then, a sensor has to prove it can be trusted.

## Showing it the room

Now the program knew where the drone was, but not where the walls were. So I showed it. I fly to the eight corners of the
space, press a key in each one, and it joins them into a room of its own.

My first version put a neat, straight box inside those corners. The drone kept bouncing off a wall that wasn't there. My room
isn't neat, and now the program knows that too: it fits the drawing between the real, crooked walls and stays away from them.

<p align="center"><img src="docs/pictures/flight-space-turning.gif" width="720" alt="The marked flight space turning slowly, with the sea drawing inside"></p>

## The night it started to draw

It could fly, see and stay inside the room. So I let it write the word at the top of this page. You can read it, but every line shook.

It turned out to be politeness. Whenever the drone fell a little behind, the drawing stopped to wait for it. Stop, go, stop,
go, through the whole word. I let it wait less, and somewhere past one in the morning it drew the sea beside that word.

## What's next

It isn't perfect. The light switches a moment too early, which you can see in the tail of the fish, and drawings come out a
bit stretched. When that's fixed, these two are waiting for their first flight:

<p align="center"><img src="docs/pictures/next-black-hole-and-water-lily.jpg" width="640" alt="A black hole and a water lily, as calculated"></p>

<p align="center"><em>Calculated, not flown yet.</em></p>

## How it all fits together

```mermaid
flowchart LR
    drawing["<b>Drawing</b>"] --> pc["<b>PC</b><br/>decides where to fly"]
    pc -- speed --> drone["<b>Drone</b>"]
    pc -- colour --> light["<b>Light</b>"] --- drone
    drone -. blinking ball .-> eyes["<b>Two sensors</b><br/>see where it is"] -- position --> pc
```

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
