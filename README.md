# Light Painting Drone

**I taught a small consumer drone to draw in the air with light. It was never built for that, and when I started I had
never written a line of C++.**

![Replay of the sea flight of 14 December 2026: the drone draws waves, seaweed, a jellyfish, two cells and a fish](docs/pictures/sea-flight-replay.svg)

*A real flight, not a simulation. At one in the morning on 14 December 2026 the drone drew this sea, about 2 metres
wide, in one go: a seabed, seaweed, a jellyfish, two cells and a fish. This replay comes from the flight log, sped
up from 122 seconds. Left and right are the same flight, seen by two sensors from two sides.*

| 8 weeks | 2.2 cm | 184 | 3 languages |
|:---:|:---:|:---:|:---:|
| from idea to a 3D drawing in the air | of shake or less, for 90% of that flight | automated tests | C++, Kotlin and TypeScript |

I'm Bas Stokmans. I made this to show how I work: take an idea that sounds a bit impossible, build every part it needs,
and keep going until it flies. That meant electronics, 3D-printed parts, a tablet app, computer vision, control
software and one real crash. This page is the short version.

**Short on time?** [The problem](#the-problem) · [What I built](#what-i-built) · [What went wrong](#what-went-wrong) ·
[Where it stands](#where-it-stands) · [The code](#where-to-find-what)

## The problem

A light painting is a photo with the shutter left open while a light moves through the dark. The light draws, the
camera remembers. I wanted a drone to hold the pen.

The one I own is a DJI Mini 2, a holiday-video drone. That gave me three problems:

1. **It does not know where it is.** There is no GPS indoors, so it drifts.
2. **It does not take orders from a computer.** It only listens to its own remote.
3. **It has no pen.** No light, and nowhere to put one.

## What I built

### 1. A pen

Eight RGBW LEDs on an ESP32, small enough to fly along and controlled over WiFi. On top sits a ping-pong ball with the
infrared LED from an old TV remote inside. People can't see it blink. The sensors can.

![The real drone hovering with its light on and the ping-pong ball on top](docs/pictures/drone-with-light-and-marker.jpg)

All of that needs a home on the drone's back, so I designed a box for it. These are the last three versions, taken
apart:

![Versions 8, 9 and 10 of the box, taken apart, side by side](docs/pictures/box-v8-v9-v10-exploded.jpg)

- **Version 8:** a lid, a tray that follows the curve of the drone's back, and two straps that hook around its belly.
- **Version 9:** the back opens up, and a **drawer** slides in.
- **Version 10:** the lid gets a **mount for the ball**, so the marker always sits in the same place.

And on the drone, version 8 next to version 10:

| Version 8 | Version 10 |
|:---:|:---:|
| ![Version 8 on the drone](docs/pictures/box-v8-on-drone.jpg) | ![Version 10 on the drone, with the ball on top](docs/pictures/box-v10-on-drone.jpg) |

**This is version 10. Drag it to turn it around, scroll to zoom:**

```stl
solid lightbox
facet normal 0 0 1
outer loop
vertex 17.5 -14.2 56.9
vertex 17.5 -32.2 56.9
vertex 17.8 -16.8 56.9
endloop
endfacet
facet normal 0.3 -0.8 0.6
outer loop
vertex -21.6 -15.1 54
vertex -22.5 -16.1 53.1
vertex -19.3 -15 53.1
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex 4.1 31.4 64
vertex -1.8 32.2 64.1
vertex 2 26.4 63.8
endloop
endfacet
facet normal -0.9 0.3 0.3
outer loop
vertex -12.2 24.7 67.1
vertex -12 23.3 68.9
vertex -10.2 28.6 69.1
endloop
endfacet
facet normal -0.8 -0.6 0
outer loop
vertex -19.2 -18 52.1
vertex -19.2 -17.9 53.1
vertex -20.7 -16 53.1
endloop
endfacet
facet normal 0.9 -0.3 -0.4
outer loop
vertex -8.6 27.7 63.8
vertex -7.3 28.9 65.9
vertex -9.7 22.6 65.5
endloop
endfacet
facet normal -1 0 0.1
outer loop
vertex -23 -31.9 54
vertex -22.8 -14.2 56.9
vertex -23 -14.5 54
endloop
endfacet
facet normal -0.5 -0.7 0.5
outer loop
vertex -17.3 -34.2 51.1
vertex -17.6 -31.9 54
vertex -18.1 -32.9 52.1
endloop
endfacet
facet normal -0.8 -0.5 -0.2
outer loop
vertex 9 26.4 63.8
vertex 9.5 25 65.7
vertex 5.6 30.4 66
endloop
endfacet
facet normal 0.5 0 0.8
outer loop
vertex 11.8 25.2 68.5
vertex 11.8 19.7 68.4
vertex 13.5 23.4 67.4
endloop
endfacet
facet normal 0 1 -0.2
outer loop
vertex -1.3 34.3 69.5
vertex 4.1 33.9 67
vertex -5.6 33.7 67.2
endloop
endfacet
facet normal -0.8 0.6 -0.3
outer loop
vertex -10.2 28.6 69.1
vertex -5.6 33.7 67.2
vertex -12.2 24.7 67.1
endloop
endfacet
facet normal -0.7 -0.6 0.4
outer loop
vertex -9 14 66.9
vertex -7.8 13.3 68.2
vertex -11 17.7 68.5
endloop
endfacet
facet normal -0.6 0 0.8
outer loop
vertex 15.6 54 64.7
vertex 15.5 -34.2 59.8
vertex 15.6 30.1 63.4
endloop
endfacet
facet normal -0.9 -0.2 -0.4
outer loop
vertex -11 17.7 68.5
vertex -12.2 24.7 67.1
vertex -9 14 66.9
endloop
endfacet
facet normal -0.4 -0.9 -0.1
outer loop
vertex -7.8 13.3 68.2
vertex -9 14 66.9
vertex -2.9 10.9 68.1
endloop
endfacet
facet normal -0.3 -0.8 -0.6
outer loop
vertex -2.9 10.9 68.1
vertex -9 14 66.9
vertex 1.6 10.2 67
endloop
endfacet
facet normal 0.5 -0.9 -0.1
outer loop
vertex 2.9 10.8 68.2
vertex 1.6 10.2 67
vertex 8.1 13.5 67.6
endloop
endfacet
facet normal 0.7 -0.4 -0.6
outer loop
vertex 10 16 68.5
vertex 8.1 13.5 67.6
vertex 11.8 19.7 68.4
endloop
endfacet
facet normal -1 0 0.1
outer loop
vertex -23 -31.9 54
vertex -22.8 -32.2 56.9
vertex -22.8 -14.2 56.9
endloop
endfacet
facet normal -0.2 -1 0
outer loop
vertex 0 10.7 64.8
vertex -4.9 11.5 64.9
vertex -0.2 10.7 62.3
endloop
endfacet
facet normal 0.9 -0.3 0.1
outer loop
vertex 17.4 30.2 61.4
vertex 23.7 47.5 58.8
vertex 24.4 50.7 62.5
endloop
endfacet
facet normal 1 0 0.1
outer loop
vertex 17.4 30.2 51.1
vertex 17.6 -14.5 54
vertex 17.7 -14 52.1
endloop
endfacet
facet normal -0.6 -0.8 0.1
outer loop
vertex -7.4 13.2 62.4
vertex -4.9 11.5 64.9
vertex -10.1 15.9 64.9
endloop
endfacet
facet normal -0.9 -0.3 0.3
outer loop
vertex -11.9 19.9 62.8
vertex -10.1 15.9 64.9
vertex -12.1 22.4 65
endloop
endfacet
facet normal -0.2 -0.5 0.8
outer loop
vertex -8.2 12.1 65.9
vertex -1.9 9.4 65.9
vertex -9 14 66.9
endloop
endfacet
facet normal -1 0.3 0.2
outer loop
vertex -11 28 63.2
vertex -12.1 22.4 65
vertex -10.4 29 65.2
endloop
endfacet
facet normal 0.1 0.7 -0.7
outer loop
vertex 6.3 33.3 64.8
vertex -0.4 36 66.2
vertex 6.4 34.4 65.9
endloop
endfacet
facet normal -0.3 0.8 0.5
outer loop
vertex -0.4 36 66.2
vertex -7.7 33.4 66.6
vertex -5.6 33.7 67.2
endloop
endfacet
facet normal -0.6 0.7 0.4
outer loop
vertex -6.5 33.1 63.5
vertex -10.4 29 65.2
vertex -3.7 34.5 65.2
endloop
endfacet
facet normal 0.3 0.9 -0.3
outer loop
vertex 0.1 34.9 63.6
vertex 6.3 33.3 64.8
vertex 7.6 32.4 63.5
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex -17.1 -34.2 59.5
vertex -6 -34.2 59.4
vertex -6 -30.4 59.7
endloop
endfacet
facet normal 0.8 0.5 0.4
outer loop
vertex 7.6 32.4 63.5
vertex 6.3 33.3 64.8
vertex 11.6 26.1 63.7
endloop
endfacet
facet normal 0.3 -0.6 -0.7
outer loop
vertex 3.7 11.2 64.9
vertex 7.8 11.8 66.4
vertex 3.1 9.7 65.9
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex 6 -30.1 59.9
vertex 15.5 -34.2 59.8
vertex 8.7 14.3 62.8
endloop
endfacet
facet normal 0.4 -0.4 0.8
outer loop
vertex 11.8 19.7 68.4
vertex 8.1 13.5 67.6
vertex 11.8 16.1 66.7
endloop
endfacet
facet normal 0 0.1 1
outer loop
vertex 22 55.1 64.4
vertex 15.6 54 64.7
vertex 23 53.9 64.5
endloop
endfacet
facet normal 0.1 -0.7 0.7
outer loop
vertex 3.7 11.2 64.9
vertex 0 10.7 64.8
vertex 0 9.4 63.4
endloop
endfacet
facet normal 0.4 -0.6 0.7
outer loop
vertex 3.7 11.2 64.9
vertex 4.8 10.4 63.6
vertex 9.9 13.6 63.9
endloop
endfacet
facet normal 0.1 -0.8 0.6
outer loop
vertex 3.7 11.2 64.9
vertex 0 9.4 63.4
vertex 4.8 10.4 63.6
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex -17.1 -34.2 59.5
vertex -17.3 -34.2 51.1
vertex -16 -34.2 54.1
endloop
endfacet
facet normal 0.5 0.3 0.8
outer loop
vertex 11.5 26.4 66.4
vertex 10.8 30.4 65.5
vertex 8.1 31.5 66.9
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex -24.1 48.9 51.1
vertex -20 55 51.1
vertex -16.5 55 51.1
endloop
endfacet
facet normal 0.7 0.3 0.6
outer loop
vertex 13.5 23.4 67.4
vertex 9.6 31.9 68.1
vertex 11.8 25.2 68.5
endloop
endfacet
facet normal -0.5 0.5 -0.7
outer loop
vertex -10.4 29 65.2
vertex -11.7 28.9 66.1
vertex -6.7 34.2 65.9
endloop
endfacet
facet normal 0.3 0.5 0.8
outer loop
vertex 4.1 33.9 67
vertex 8.1 31.5 66.9
vertex 6.4 34.4 65.9
endloop
endfacet
facet normal 0.9 0.3 0.4
outer loop
vertex 9.6 31.9 68.1
vertex 10.4 28.3 69.1
vertex 11.8 25.2 68.5
endloop
endfacet
facet normal 0.6 0 0.8
outer loop
vertex 11.7 19.5 65.7
vertex 13.1 20.1 64.6
vertex 12.9 25.9 65
endloop
endfacet
facet normal 0.2 -0.7 0.7
outer loop
vertex 1.6 10.2 67
vertex 3.1 9.7 65.9
vertex 7.8 11.8 66.4
endloop
endfacet
facet normal 0.2 0.7 0.7
outer loop
vertex 4.1 33.9 67
vertex 6.4 34.4 65.9
vertex -0.4 36 66.2
endloop
endfacet
facet normal -0.1 -0.1 1
outer loop
vertex 4.2 11.4 62.6
vertex -0.2 10.7 62.3
vertex 6 -30.1 59.9
endloop
endfacet
facet normal 0.7 0 0.7
outer loop
vertex 11.7 19.5 65.7
vertex 12.9 25.9 65
vertex 11.5 26.4 66.4
endloop
endfacet
facet normal -0.4 0.9 -0.1
outer loop
vertex 15.8 53.9 54.2
vertex 17.4 56 62.8
vertex 18.9 55.2 54.1
endloop
endfacet
facet normal 0.1 -0.1 1
outer loop
vertex 15.5 -34.2 59.8
vertex 16.5 33.8 63.4
vertex 15.6 30.1 63.4
endloop
endfacet
facet normal -1 0 0
outer loop
vertex 15.7 53.9 62.7
vertex 15.5 50.4 59.8
vertex 15.5 47.4 59.8
endloop
endfacet
facet normal 0.7 0.3 0.7
outer loop
vertex 11.5 26.4 66.4
vertex 12.9 25.9 65
vertex 10.8 30.4 65.5
endloop
endfacet
facet normal 0.8 -0.2 0.5
outer loop
vertex 11.8 19.7 68.4
vertex 11.8 16.1 66.7
vertex 13.5 23.4 67.4
endloop
endfacet
facet normal 0 -0.6 -0.8
outer loop
vertex 3.7 11.2 64.9
vertex 3.1 9.7 65.9
vertex -1.9 9.4 65.9
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex -1.9 24.2 66.7
vertex -2.4 20.8 66.5
vertex -1 20.7 66.5
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex 23.7 47.5 58.8
vertex 17.5 47.4 58.8
vertex 22 54.1 58.8
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -24.7 54 51.1
vertex -22.1 54 51.1
vertex -16 60.5 51.1
endloop
endfacet
facet normal 0 1 0
outer loop
vertex -24.7 54 62.6
vertex -22.1 54 62.6
vertex -22.1 54 51.1
endloop
endfacet
facet normal 0.9 -0.3 0.1
outer loop
vertex 17.6 -32 54
vertex 17.2 -34.2 51.1
vertex 17.7 -32.3 52.1
endloop
endfacet
facet normal -0.5 0.2 -0.8
outer loop
vertex -12.1 22.4 65
vertex -13.2 24.2 66.1
vertex -11.7 28.9 66.1
endloop
endfacet
facet normal -1 0 0
outer loop
vertex 15.5 47.4 59.8
vertex 15.7 47.3 54.2
vertex 15.5 -34.2 57.8
endloop
endfacet
facet normal 0 0.9 -0.4
outer loop
vertex 19.6 -13.2 54
vertex 22.8 -14 52.1
vertex 17.7 -14 52.1
endloop
endfacet
facet normal -0.2 -0.4 0.9
outer loop
vertex -1.9 9.4 65.9
vertex 1.6 10.2 67
vertex -9 14 66.9
endloop
endfacet
facet normal 0.2 -0.6 -0.8
outer loop
vertex 4.2 11.4 62.6
vertex 4.8 10.4 63.6
vertex 0 9.4 63.4
endloop
endfacet
facet normal 0.5 0.4 -0.8
outer loop
vertex 8.1 31.5 66.9
vertex 9.6 31.9 68.1
vertex 12.8 26 67.2
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex 2.9 10.8 68.2
vertex 10 16 68.5
vertex 1.6 20.1 68.8
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex -1 32.4 66.1
vertex 5.6 30.4 66
vertex -2.1 26.5 65.8
endloop
endfacet
facet normal 0.5 -0.8 0.1
outer loop
vertex -22.5 -28.4 54.1
vertex -19.9 -26.7 54.1
vertex -22.1 -27.6 56.9
endloop
endfacet
facet normal -0.7 0.2 0.6
outer loop
vertex -12.2 24.7 67.1
vertex -11.7 28.9 66.1
vertex -13.2 24.2 66.1
endloop
endfacet
facet normal -0.2 0.3 -0.9
outer loop
vertex -10.4 29 65.2
vertex -6.7 34.2 65.9
vertex -3.7 34.5 65.2
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 19.7 -14.7 53.1
vertex 19.5 -16.3 53.1
vertex 21.4 -16.8 53.1
endloop
endfacet
facet normal 0.6 -0.4 0.7
outer loop
vertex 11.7 19.5 65.7
vertex 8.6 14.3 65.2
vertex 9.9 13.6 63.9
endloop
endfacet
facet normal 0.2 -0.6 -0.8
outer loop
vertex 4.2 11.4 62.6
vertex 0 9.4 63.4
vertex -0.2 10.7 62.3
endloop
endfacet
facet normal 0.4 -0.6 -0.7
outer loop
vertex 8.7 14.3 62.8
vertex 9.9 13.6 63.9
vertex 4.2 11.4 62.6
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 22.6 -16.6 53.1
vertex 19.7 -14.7 53.1
vertex 21.4 -16.8 53.1
endloop
endfacet
facet normal 0 0.5 -0.9
outer loop
vertex -3.7 34.5 65.2
vertex -0.4 36 66.2
vertex 6.3 33.3 64.8
endloop
endfacet
facet normal 0 0.9 -0.5
outer loop
vertex 21 -30.2 52.1
vertex 19 -29.6 53.1
vertex 21.4 -29.7 53.1
endloop
endfacet
facet normal 0.7 0.1 -0.7
outer loop
vertex 11.6 26.1 63.7
vertex 13.1 20.1 64.6
vertex 11.6 19.3 63.1
endloop
endfacet
facet normal 0 1 -0.1
outer loop
vertex -23.6 54.1 63.2
vertex -23.6 54 62.8
vertex -24.7 54 62.6
endloop
endfacet
facet normal 0.6 -0.2 0.7
outer loop
vertex 23 53.9 64.5
vertex 16.5 33.8 63.4
vertex 17.4 30.2 61.4
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -23 -14.5 54
vertex -17.6 -14.5 54
vertex -20.1 -13.3 54
endloop
endfacet
facet normal 0 1 0
outer loop
vertex 23.6 54 62.8
vertex 24.7 54 62.6
vertex 22.1 54 62.6
endloop
endfacet
facet normal -0.6 0.2 -0.8
outer loop
vertex -12.1 22.4 65
vertex -11.7 28.9 66.1
vertex -10.4 29 65.2
endloop
endfacet
facet normal -0.3 -0.4 -0.9
outer loop
vertex -4.9 11.5 64.9
vertex -8.2 12.1 65.9
vertex -10.1 15.9 64.9
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex -19.4 54 62.8
vertex -23.6 54 62.8
vertex -22.1 54 62.6
endloop
endfacet
facet normal 0 1 0
outer loop
vertex 19.4 54 62.8
vertex 23.6 54 62.8
vertex 22.1 54 62.6
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 17.9 -18 53.1
vertex 21.1 -19.6 53.1
vertex 19.9 -18.4 53.1
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 19.9 -18.4 53.1
vertex 19.5 -16.3 53.1
vertex 17.9 -18 53.1
endloop
endfacet
facet normal -0.1 -0.5 -0.8
outer loop
vertex 0 10.7 64.8
vertex -1.9 9.4 65.9
vertex -4.9 11.5 64.9
endloop
endfacet
facet normal 0.6 0.1 -0.8
outer loop
vertex 11.5 26.4 66.4
vertex 13.5 23.4 67.4
vertex 11.7 19.5 65.7
endloop
endfacet
facet normal 0.6 0.4 -0.7
outer loop
vertex 8.1 31.5 66.9
vertex 12.8 26 67.2
vertex 11.5 26.4 66.4
endloop
endfacet
facet normal -0.2 1 0.2
outer loop
vertex -23.6 54.1 63.2
vertex -24.7 54 62.6
vertex -23 53.9 64.5
endloop
endfacet
facet normal 0.1 -0.7 -0.7
outer loop
vertex 3.7 11.2 64.9
vertex -1.9 9.4 65.9
vertex 0 10.7 64.8
endloop
endfacet
facet normal -0.1 -1 0.1
outer loop
vertex -21.6 -15.1 54
vertex -18.5 -15.5 54.1
vertex -20.8 -14.8 56.9
endloop
endfacet
facet normal 0.5 -0.2 -0.8
outer loop
vertex 11.7 19.5 65.7
vertex 11.8 16.1 66.7
vertex 8.6 14.3 65.2
endloop
endfacet
facet normal 0.4 0.7 -0.7
outer loop
vertex 4.1 33.9 67
vertex 9.6 31.9 68.1
vertex 8.1 31.5 66.9
endloop
endfacet
facet normal -0.5 -0.1 -0.9
outer loop
vertex -10.1 15.9 64.9
vertex -12.5 17.7 65.9
vertex -12.1 22.4 65
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 21.1 -19.6 53.1
vertex 22.6 -16.6 53.1
vertex 21.4 -16.8 53.1
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex -12 23.3 68.9
vertex -11 17.7 68.5
vertex -2.9 22.6 69
endloop
endfacet
facet normal 0.4 0.4 -0.8
outer loop
vertex 6.3 33.3 64.8
vertex 10.8 30.4 65.5
vertex 11.6 26.1 63.7
endloop
endfacet
facet normal 0.7 -0.4 0.6
outer loop
vertex 9.9 13.6 63.9
vertex 13.1 20.1 64.6
vertex 11.7 19.5 65.7
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 19.9 -18.4 53.1
vertex 21.1 -19.6 53.1
vertex 21.4 -16.8 53.1
endloop
endfacet
facet normal 0.4 -0.5 -0.8
outer loop
vertex 8.6 14.3 65.2
vertex 7.8 11.8 66.4
vertex 3.7 11.2 64.9
endloop
endfacet
facet normal 0.3 0.3 0.9
outer loop
vertex 9.6 31.9 68.1
vertex 4.5 33.6 69.5
vertex 10.4 28.3 69.1
endloop
endfacet
facet normal -0.9 -0.3 0
outer loop
vertex -17.4 30.2 61.4
vertex -24.3 49.8 62.5
vertex -24.1 48.9 51.1
endloop
endfacet
facet normal 0 0.1 1
outer loop
vertex 15.6 54 64.7
vertex 22 55.1 64.4
vertex 17.2 62.1 64.2
endloop
endfacet
facet normal 0 0.1 1
outer loop
vertex 15.6 54 64.7
vertex 17.2 62.1 64.2
vertex -15.6 54 64.7
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex 8.1 17.2 65.2
vertex 3 13.6 65
vertex 4 21.1 65.5
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex 9.5 25 65.7
vertex 8.1 17.2 65.2
vertex 4 21.1 65.5
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex -6 -34.2 59.4
vertex -17.1 -34.2 59.5
vertex -15.5 -34.2 57.8
endloop
endfacet
facet normal 0 -1 -0.1
outer loop
vertex 22.8 -32.2 56.9
vertex 17.5 -32.2 56.9
vertex 17.6 -32 54
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex -23.1 -31.9 52.1
vertex -22.8 -13.8 52.1
vertex -21.1 -28.5 52.1
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex -17.7 -14.1 52.1
vertex -18.1 -32.9 52.1
vertex -19 -28.8 52.1
endloop
endfacet
facet normal 0.8 0.5 -0.2
outer loop
vertex -1.3 19.8 68.8
vertex -2.4 20.8 66.5
vertex -2.9 22.6 69
endloop
endfacet
facet normal 0.9 0 -0.4
outer loop
vertex 17.2 -34.2 51.1
vertex 17.4 30.2 51.1
vertex 17.7 -14 52.1
endloop
endfacet
facet normal -0.7 0.7 -0.1
outer loop
vertex -10.4 29 65.2
vertex -6.5 33.1 63.5
vertex -11 28 63.2
endloop
endfacet
facet normal 0 -1 -0.1
outer loop
vertex -17.5 -32.2 56.9
vertex -22.8 -32.2 56.9
vertex -17.6 -31.9 54
endloop
endfacet
facet normal 0 1 0
outer loop
vertex 22 54.1 58.8
vertex 24.7 54 62.6
vertex 24.7 54 58.8
endloop
endfacet
facet normal -0.8 0.6 0.2
outer loop
vertex 20.8 -31.6 54.1
vertex 22.2 -30.9 56.9
vertex 22.8 -28.9 54.1
endloop
endfacet
facet normal 0.7 0.7 -0.2
outer loop
vertex -20.8 -19.6 54.1
vertex -21.3 -19.5 53.1
vertex -22.6 -17.7 54.1
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex 4 21.1 65.5
vertex 3 13.6 65
vertex 0.7 18.6 65.3
endloop
endfacet
facet normal 0 1 0
outer loop
vertex -22.1 54 51.1
vertex -17.5 54 51.1
vertex -24.7 54 51.1
endloop
endfacet
facet normal 0.8 -0.6 0
outer loop
vertex -15.5 59.5 54.1
vertex -15.6 58.8 63
vertex -18.1 55.8 62.7
endloop
endfacet
facet normal -0.8 0.6 0
outer loop
vertex 15.8 53.9 54.2
vertex 15.7 53.9 62.7
vertex 17.4 56 62.8
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex -7.8 13.3 68.2
vertex -2.9 10.9 68.1
vertex -1.3 19.8 68.8
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex -2.9 10.9 68.1
vertex 2.9 10.8 68.2
vertex -1.3 19.8 68.8
endloop
endfacet
facet normal -1 0.1 -0.2
outer loop
vertex -12.1 22.4 65
vertex -11 28 63.2
vertex -11.9 19.9 62.8
endloop
endfacet
facet normal -1 0.1 0
outer loop
vertex 15.7 53.9 62.7
vertex 15.8 53.9 54.2
vertex 15.5 50.4 59.8
endloop
endfacet
facet normal -1 0 -0.2
outer loop
vertex 16.2 -34.2 54.1
vertex 15.5 -34.2 57.8
vertex 15.7 47.3 54.2
endloop
endfacet
facet normal -0.5 -0.7 0.5
outer loop
vertex 22.2 -15.7 54.1
vertex 19.7 -14.7 53.1
vertex 22.6 -16.6 53.1
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex 20.6 -16 52.1
vertex 19.2 -18 52.1
vertex 17.7 -14 52.1
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex 16.5 33.8 63.4
vertex 23 53.9 64.5
vertex 15.6 54 64.7
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex -15.7 54 62.7
vertex -0.9 25.1 61.1
vertex -1 20.8 60.8
endloop
endfacet
facet normal 0 1 -0.1
outer loop
vertex 23 -14.5 54
vertex 17.6 -14.5 54
vertex 22.8 -14.2 56.9
endloop
endfacet
facet normal -1 0 -0.3
outer loop
vertex 16.2 -34.2 54.1
vertex 15.7 47.3 54.2
vertex 16.5 47.3 51.8
endloop
endfacet
facet normal -0.7 -0.8 0
outer loop
vertex 20.3 -26.8 54.1
vertex 21.9 -28.2 53.1
vertex 22.8 -28.9 54.1
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex 0.7 18.6 65.3
vertex -3 13.4 65
vertex -3.8 20.4 65.4
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex 17 50.3 51.8
vertex 17.5 50.3 54.4
vertex 15.9 50.3 54.2
endloop
endfacet
facet normal -0.7 0.3 0.7
outer loop
vertex 20.9 -28.3 52.1
vertex 21.4 -29.7 53.1
vertex 21.9 -28.2 53.1
endloop
endfacet
facet normal -0.9 0.2 -0.3
outer loop
vertex 9.1 19.5 63.4
vertex 8.1 17.2 65.2
vertex 9.5 25 65.7
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex -1.8 32.2 64.1
vertex -3.4 25.6 63.7
vertex 2 26.4 63.8
endloop
endfacet
facet normal -0.2 1 0
outer loop
vertex 1.9 21.5 66.6
vertex -1 20.8 60.8
vertex -1 20.7 66.5
endloop
endfacet
facet normal 0.9 0.1 0.4
outer loop
vertex -21 -30.2 52.1
vertex -21.1 -28.5 52.1
vertex -21.5 -29.6 53.1
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 19.6 -19.5 56.9
vertex 18.3 -27.5 56.9
vertex 22 -27.5 56.9
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex -19 -28.8 52.1
vertex -18.1 -32.9 52.1
vertex -21 -30.2 52.1
endloop
endfacet
facet normal 0.4 -0.9 0.2
outer loop
vertex -0.4 25.5 69.1
vertex -1.9 24.2 66.7
vertex 0.2 25.3 66.8
endloop
endfacet
facet normal 1 0 0.2
outer loop
vertex -1.9 24.2 66.7
vertex -1 20.8 60.8
vertex -0.9 25.1 61.1
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex -3 13.4 65
vertex -7.7 17 65.2
vertex -3.8 20.4 65.4
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex 19.2 -18 52.1
vertex 19 -29.1 52.1
vertex 17.7 -32.3 52.1
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex -7.7 17 65.2
vertex -9.7 22.6 65.5
vertex -3.8 20.4 65.4
endloop
endfacet
facet normal -0.4 0.9 0.3
outer loop
vertex -20.1 -13.3 54
vertex -22.8 -13.8 52.1
vertex -23 -14.5 54
endloop
endfacet
facet normal 0 1 0
outer loop
vertex 16.6 60.8 62.6
vertex -16 60.5 51.1
vertex -16.6 60.8 62.6
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex -11 17.7 68.5
vertex -1.3 19.8 68.8
vertex -2.9 22.6 69
endloop
endfacet
facet normal -0.4 0.9 -0.1
outer loop
vertex 18.9 55.2 54.1
vertex 19.7 55.3 51.1
vertex 17.5 54.2 51.1
endloop
endfacet
facet normal 0.8 -0.4 0.5
outer loop
vertex 18.9 -15.1 54
vertex 17.9 -18 53.1
vertex 19.7 -14.7 53.1
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex 17.7 -14 52.1
vertex 22.8 -14 52.1
vertex 20.6 -16 52.1
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex 22.8 -32.6 52.1
vertex 17.7 -32.3 52.1
vertex 21 -30.2 52.1
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex 17.7 -32.3 52.1
vertex 17.7 -14 52.1
vertex 19.2 -18 52.1
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex -20 55 51.1
vertex -24.7 54 51.1
vertex -16 60.5 51.1
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex -7.3 28.9 65.9
vertex -1 32.4 66.1
vertex -2.1 26.5 65.8
endloop
endfacet
facet normal 0.4 -0.9 0.3
outer loop
vertex 23 -31.9 54
vertex 20.1 -33.2 54
vertex 22.8 -32.6 52.1
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex -21.1 -28.5 52.1
vertex -21 -30.2 52.1
vertex -23.1 -31.9 52.1
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex -19.2 -18 52.1
vertex -20.6 -16 52.1
vertex -17.7 -14.1 52.1
endloop
endfacet
facet normal -0.8 -0.4 -0.4
outer loop
vertex -19 -28.8 52.1
vertex -19.1 -29.7 53.1
vertex -19.9 -28.1 53.1
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex 2.2 22.9 61
vertex -0.9 25.1 61.1
vertex 15.7 53.9 62.7
endloop
endfacet
facet normal 0 -1 0.2
outer loop
vertex 6 -34.1 59.3
vertex -6 -34.2 59.4
vertex 15.5 -34.2 57.8
endloop
endfacet
facet normal 1 0 0.1
outer loop
vertex 17.3 -34.2 59
vertex 17.5 -32.2 56.9
vertex 17.5 -14.2 56.9
endloop
endfacet
facet normal -1 -0.2 0
outer loop
vertex -17.5 -32.2 56.9
vertex -17.6 -31.9 54
vertex -17.1 -34.2 59.5
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex -19 -28.8 52.1
vertex -21.1 -28.5 52.1
vertex -21.2 -17.9 52.6
endloop
endfacet
facet normal 1 0 0.1
outer loop
vertex 17.3 -34.2 59
vertex 17.5 -14.2 56.9
vertex 17.4 30.2 61.4
endloop
endfacet
facet normal -0.9 -0.3 0
outer loop
vertex -17.4 30.2 61.4
vertex -24.1 48.9 51.1
vertex -17.4 30.1 51.1
endloop
endfacet
facet normal 0.6 -0.2 0.8
outer loop
vertex 17.4 30.2 61.4
vertex 24.4 50.7 62.5
vertex 23 53.9 64.5
endloop
endfacet
facet normal 0.7 0.7 -0.1
outer loop
vertex -22.6 -17.7 54.1
vertex -22.7 -17.3 56.9
vertex -20.2 -19.8 56.9
endloop
endfacet
facet normal 0.3 0.9 0.2
outer loop
vertex 19.6 -13.2 54
vertex 23 -14.5 54
vertex 22.8 -14 52.1
endloop
endfacet
facet normal 0.3 -0.1 0.9
outer loop
vertex 15.6 54 64.7
vertex 11.6 26.1 63.7
vertex 11.6 19.3 63.1
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex -15.6 54 64.7
vertex -6.5 33.1 63.5
vertex 0.1 34.9 63.6
endloop
endfacet
facet normal -0.2 0.8 -0.6
outer loop
vertex -3.7 34.5 65.2
vertex -6.7 34.2 65.9
vertex -0.4 36 66.2
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 10.4 28.3 69.1
vertex 4.5 33.6 69.5
vertex 2.9 23 69
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex 0.2 25.3 66.8
vertex 1.9 21.5 66.6
vertex 3 23.2 66.7
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex -3.8 20.4 65.4
vertex -9.7 22.6 65.5
vertex -2.1 26.5 65.8
endloop
endfacet
facet normal 0 1 -0.1
outer loop
vertex 17.5 -14.2 56.9
vertex 22.8 -14.2 56.9
vertex 17.6 -14.5 54
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex 17.2 -34.2 51.1
vertex 17.3 -34.2 59
vertex 16.2 -34.2 54.1
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex -22.1 54 62.6
vertex -24.7 54 62.6
vertex -17.5 62.6 62.6
endloop
endfacet
facet normal 0.7 0.6 0.4
outer loop
vertex 22 55.1 64.4
vertex 23 53.9 64.5
vertex 23.6 54.1 63.3
endloop
endfacet
facet normal 0.2 -0.6 0.8
outer loop
vertex 1.6 10.2 67
vertex 7.8 11.8 66.4
vertex 8.1 13.5 67.6
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -6.5 32.6 69.3
vertex -10.2 28.6 69.1
vertex -0.4 25.5 69.1
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex 15.5 -34.2 57.8
vertex -15.5 -34.2 57.8
vertex -1 20.8 60.8
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex 2.9 23 69
vertex 11.8 19.7 68.4
vertex 10.4 28.3 69.1
endloop
endfacet
facet normal 0.4 0 -0.9
outer loop
vertex 17.4 30.2 51.1
vertex 16.6 52.9 51.1
vertex 17.5 47.4 51.4
endloop
endfacet
facet normal 0.5 0.1 -0.8
outer loop
vertex 11.5 26.4 66.4
vertex 12.8 26 67.2
vertex 13.5 23.4 67.4
endloop
endfacet
facet normal -0.1 -1 0.1
outer loop
vertex -23.6 54.1 63.2
vertex -24.3 54.2 63.5
vertex -23.6 54 62.8
endloop
endfacet
facet normal 0 -1 0.2
outer loop
vertex -23.6 54 62.8
vertex -24.3 54.2 63.5
vertex -24.7 54 62.6
endloop
endfacet
facet normal 0.3 0 0.9
outer loop
vertex 11.8 25.2 68.5
vertex 10.4 28.3 69.1
vertex 11.8 19.7 68.4
endloop
endfacet
facet normal -0.3 -0.7 -0.6
outer loop
vertex -4.9 11.5 64.9
vertex -1.9 9.4 65.9
vertex -8.2 12.1 65.9
endloop
endfacet
facet normal -0.3 0.8 0.5
outer loop
vertex -6.7 34.2 65.9
vertex -7.7 33.4 66.6
vertex -0.4 36 66.2
endloop
endfacet
facet normal 0.4 -0.5 -0.8
outer loop
vertex 4.2 11.4 62.6
vertex 9.9 13.6 63.9
vertex 4.8 10.4 63.6
endloop
endfacet
facet normal 0.2 -1 -0.2
outer loop
vertex 19.7 55.3 51.1
vertex 22 54.1 58.8
vertex 17.5 54.2 54.1
endloop
endfacet
facet normal -0.8 -0.1 0.7
outer loop
vertex -23 53.9 64.5
vertex -24.7 54 62.6
vertex -24.3 49.8 62.5
endloop
endfacet
facet normal -1 0 0
outer loop
vertex 15.5 50.4 59.8
vertex 15.7 47.3 54.2
vertex 15.5 47.4 59.8
endloop
endfacet
facet normal 0.5 0.6 -0.6
outer loop
vertex 6.3 33.3 64.8
vertex 6.4 34.4 65.9
vertex 10.8 30.4 65.5
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex -17.7 -14.1 52.1
vertex -19 -28.8 52.1
vertex -19.2 -18 52.1
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex -15.6 58.8 63
vertex 16 59.1 54.1
vertex 15.6 58.8 63
endloop
endfacet
facet normal 0 -1 -0.1
outer loop
vertex -22.8 -32.2 56.9
vertex -23 -31.9 54
vertex -17.6 -31.9 54
endloop
endfacet
facet normal 0 -1 -0.1
outer loop
vertex -15.6 58.8 63
vertex -15.5 59.5 54.1
vertex 16 59.1 54.1
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex 22 54.1 58.8
vertex 17.5 54.2 58.8
vertex 17.5 54.2 54.1
endloop
endfacet
facet normal 0.7 0.4 -0.6
outer loop
vertex 11.6 26.1 63.7
vertex 10.8 30.4 65.5
vertex 12.9 25.9 65
endloop
endfacet
facet normal 0 -0.2 1
outer loop
vertex 6 -30.1 59.9
vertex -6 -30.4 59.7
vertex 6 -34.1 59.3
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -19.3 -15 53.1
vertex -22.5 -16.1 53.1
vertex -20.7 -16 53.1
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex -15.5 -34.2 57.8
vertex 15.5 -34.2 57.8
vertex -6 -34.2 59.4
endloop
endfacet
facet normal -0.3 -0.7 0.7
outer loop
vertex -19.9 -26.7 54.1
vertex -21.5 -26.9 53.1
vertex -17.8 -28.8 53.1
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 19.7 -14.7 53.1
vertex 17.9 -18 53.1
vertex 19.5 -16.3 53.1
endloop
endfacet
facet normal -1 0 -0.1
outer loop
vertex 15.8 53.9 54.2
vertex 15.9 50.3 54.2
vertex 15.5 50.4 59.8
endloop
endfacet
facet normal 0.9 0 0.4
outer loop
vertex 17.3 -34.2 59
vertex 17.4 30.2 61.4
vertex 16.5 33.8 63.4
endloop
endfacet
facet normal -1 0 0.1
outer loop
vertex -17.5 -14.2 56.9
vertex -17.1 -34.2 59.5
vertex -17.4 30.2 61.4
endloop
endfacet
facet normal -0.4 -0.1 0.9
outer loop
vertex -9 14 66.9
vertex -12.2 24.7 67.1
vertex -12.5 17.7 65.9
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -1.3 34.3 69.5
vertex -6.5 32.6 69.3
vertex -0.4 25.5 69.1
endloop
endfacet
facet normal -0.8 0.6 0
outer loop
vertex 17.5 54.2 51.1
vertex 16.6 53 54.1
vertex 17.5 54.2 54.1
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex -16.6 34.3 63.5
vertex -17.1 -34.2 59.5
vertex -15.6 54 64.7
endloop
endfacet
facet normal 1 -0.1 0
outer loop
vertex 24.7 54 58.8
vertex 24.7 54 62.6
vertex 24.4 50.7 62.5
endloop
endfacet
facet normal 0.4 0 -0.9
outer loop
vertex -21.2 -17.9 52.6
vertex -21.1 -28.5 52.1
vertex -22.8 -13.8 52.1
endloop
endfacet
facet normal -1 0 -0.1
outer loop
vertex -22.8 -13.8 52.1
vertex -23 -31.9 54
vertex -23 -14.5 54
endloop
endfacet
facet normal 0.1 1 -0.1
outer loop
vertex -19.6 -31.6 54.1
vertex -22.1 -30.9 56.9
vertex -18.9 -31.2 56.9
endloop
endfacet
facet normal 0.7 -0.6 -0.1
outer loop
vertex -2.9 22.6 69
vertex -1.9 24.2 66.7
vertex -0.4 25.5 69.1
endloop
endfacet
facet normal -0.6 0.1 0.8
outer loop
vertex 16.5 47.3 51.8
vertex 17 50.3 51.8
vertex 16.6 52.9 51.1
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex 9.1 19.5 63.4
vertex 9 26.4 63.8
vertex 4.2 22.2 63.5
endloop
endfacet
facet normal -0.8 0.6 0.2
outer loop
vertex -17.8 -29.1 54.1
vertex -17.8 -28.8 53.1
vertex -19.7 -31.6 53.1
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex -3 13.5 63
vertex 1.3 18.9 63.3
vertex -3 19.7 63.4
endloop
endfacet
facet normal -0.1 -0.8 -0.5
outer loop
vertex 22.2 -15.7 54.1
vertex 18.9 -15.1 54
vertex 19.7 -14.7 53.1
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -17.9 -18.1 53.1
vertex -19.3 -15 53.1
vertex -19.2 -17.9 53.1
endloop
endfacet
facet normal -0.5 0.7 0.5
outer loop
vertex -21 -30.2 52.1
vertex -19.1 -29.7 53.1
vertex -19 -28.8 52.1
endloop
endfacet
facet normal 0.6 0.2 0.8
outer loop
vertex 12.8 26 67.2
vertex 9.6 31.9 68.1
vertex 13.5 23.4 67.4
endloop
endfacet
facet normal -1 0 0.2
outer loop
vertex 22.7 -18 56.9
vertex 22.2 -15.7 54.1
vertex 22.1 -18.8 54
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex 8.7 14.3 62.8
vertex 4.2 11.4 62.6
vertex 6 -30.1 59.9
endloop
endfacet
facet normal 0 -0.3 1
outer loop
vertex -21.2 -17.9 52.6
vertex -20.7 -16 53.1
vertex -22.5 -16.1 53.1
endloop
endfacet
facet normal -1 0 0
outer loop
vertex -22.8 -13.8 52.1
vertex -23.1 -31.9 52.1
vertex -23 -31.9 54
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -21.5 -26.9 53.1
vertex -22.3 -30.4 53.1
vertex -21.5 -29.6 53.1
endloop
endfacet
facet normal -0.8 0.6 0
outer loop
vertex -17.8 -29.1 54.1
vertex -19.7 -31.6 53.1
vertex -19.6 -31.6 54.1
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -17.8 -28.8 53.1
vertex -21.5 -26.9 53.1
vertex -19.9 -28.1 53.1
endloop
endfacet
facet normal -0.1 -0.9 -0.4
outer loop
vertex -18.5 -15.5 54.1
vertex -21.6 -15.1 54
vertex -19.3 -15 53.1
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -17.5 -32.2 56.9
vertex -18.9 -31.2 56.9
vertex -22.8 -32.2 56.9
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex 1.6 20.1 68.8
vertex -1.3 19.8 68.8
vertex 2.9 10.8 68.2
endloop
endfacet
facet normal -0.1 0 1
outer loop
vertex 15.6 54 64.7
vertex 7.6 32.4 63.5
vertex 11.6 26.1 63.7
endloop
endfacet
facet normal 0.8 -0.3 -0.5
outer loop
vertex -22.6 -17.7 54.1
vertex -22.5 -16.1 53.1
vertex -21.6 -15.1 54
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -19.7 -31.6 53.1
vertex -17.8 -28.8 53.1
vertex -19.1 -29.7 53.1
endloop
endfacet
facet normal -0.8 -0.1 0.6
outer loop
vertex 22.8 -28.9 54.1
vertex 21.9 -28.2 53.1
vertex 22.1 -30.9 53.1
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -22.3 -30.4 53.1
vertex -19.7 -31.6 53.1
vertex -21.5 -29.6 53.1
endloop
endfacet
facet normal 1 0 0.1
outer loop
vertex 23 -31.9 54
vertex 22.8 -14.2 56.9
vertex 22.8 -32.2 56.9
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -22.1 -30.9 56.9
vertex -22.7 -17.3 56.9
vertex -22.8 -32.2 56.9
endloop
endfacet
facet normal -0.9 0.2 0.5
outer loop
vertex -3.4 25.6 63.7
vertex -3.8 20.4 65.4
vertex -2.1 26.5 65.8
endloop
endfacet
facet normal 0.4 -0.9 -0.1
outer loop
vertex 20.3 -26.8 54.1
vertex 18.5 -27.6 54.1
vertex 20.1 -26.8 53.1
endloop
endfacet
facet normal 0.2 1 0.2
outer loop
vertex 23 53.9 64.5
vertex 24.7 54 62.6
vertex 23.6 54.1 63.3
endloop
endfacet
facet normal 0.4 0.8 -0.4
outer loop
vertex 18 -30.2 54
vertex 20.8 -31.6 54.1
vertex 19.3 -31.4 53.1
endloop
endfacet
facet normal -0.8 -0.3 0.5
outer loop
vertex 21.2 -17.8 52.1
vertex 21.4 -16.8 53.1
vertex 20.6 -16 52.1
endloop
endfacet
facet normal 0 1 0
outer loop
vertex -18.1 55.8 62.7
vertex -15.8 55.5 54.1
vertex -19.2 55.5 54.1
endloop
endfacet
facet normal 0 -0.9 -0.3
outer loop
vertex -15.5 59.5 54.1
vertex -16 60.5 51.1
vertex 16.7 60.1 51.1
endloop
endfacet
facet normal -0.5 -0.8 -0.2
outer loop
vertex -18.5 -15.5 54.1
vertex -17.8 -16.8 56.9
vertex -20.8 -14.8 56.9
endloop
endfacet
facet normal 0.5 -0.6 0.6
outer loop
vertex 8.1 13.5 67.6
vertex 7.8 11.8 66.4
vertex 11.8 16.1 66.7
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex 22.8 -14 52.1
vertex 20.9 -28.3 52.1
vertex 21.2 -17.8 52.1
endloop
endfacet
facet normal 1 0 -0.1
outer loop
vertex 22.8 -32.6 52.1
vertex 23 -14.5 54
vertex 23 -31.9 54
endloop
endfacet
facet normal 0.1 0.8 0.5
outer loop
vertex -3.7 34.5 65.2
vertex 6.3 33.3 64.8
vertex 0.1 34.9 63.6
endloop
endfacet
facet normal 0 -0.9 -0.4
outer loop
vertex 20.1 -33.2 54
vertex 17.7 -32.3 52.1
vertex 22.8 -32.6 52.1
endloop
endfacet
facet normal 0.5 -0.8 -0.3
outer loop
vertex 17.8 -16.8 56.9
vertex 18.9 -15.1 54
vertex 20.8 -14.8 56.9
endloop
endfacet
facet normal 0.9 0 -0.4
outer loop
vertex -16.5 55 51.1
vertex -16 -34.2 54.1
vertex -17.3 -34.2 51.1
endloop
endfacet
facet normal 0 -0.9 -0.3
outer loop
vertex -15.5 59.5 54.1
vertex 16.7 60.1 51.1
vertex 16 59.1 54.1
endloop
endfacet
facet normal 0.2 0.9 0.3
outer loop
vertex -1.3 19.8 68.8
vertex 1.1 19.9 66.5
vertex -2.4 20.8 66.5
endloop
endfacet
facet normal 1 0 -0.2
outer loop
vertex 17.5 50.3 54.4
vertex 17 50.3 51.8
vertex 17.5 54.2 54.1
endloop
endfacet
facet normal -0.4 -0.9 0.1
outer loop
vertex 17.6 -32 54
vertex 17.7 -32.3 52.1
vertex 20.1 -33.2 54
endloop
endfacet
facet normal 0 1 -0.2
outer loop
vertex -15.8 55.5 54.1
vertex -16.5 55 51.1
vertex -20 55 51.1
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex -15.7 54 62.7
vertex -15.6 58.8 63
vertex 15.7 53.9 62.7
endloop
endfacet
facet normal -0.9 0 -0.4
outer loop
vertex 22.2 -15.7 54.1
vertex 22.6 -16.6 53.1
vertex 22.1 -18.8 54
endloop
endfacet
facet normal -0.6 -0.7 0.2
outer loop
vertex 22.8 -28.9 54.1
vertex 22 -27.5 56.9
vertex 20.3 -26.8 54.1
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex -8.9 18.8 63.3
vertex -3 13.5 63
vertex -3 19.7 63.4
endloop
endfacet
facet normal -0.9 0.2 -0.2
outer loop
vertex -17.8 -29.1 54.1
vertex -18.9 -31.2 56.9
vertex -18.2 -27.6 56.9
endloop
endfacet
facet normal 0.8 -0.6 -0.2
outer loop
vertex -21.6 -15.1 54
vertex -20.8 -14.8 56.9
vertex -22.7 -17.3 56.9
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex 15.5 -34.2 59.8
vertex 6 -34.1 59.3
vertex 15.5 -34.2 57.8
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex 5.6 30.4 66
vertex 9.5 25 65.7
vertex 2.9 25.6 65.7
endloop
endfacet
facet normal 0.9 0.5 -0.2
outer loop
vertex 2.9 25.6 65.7
vertex 4.2 22.2 63.5
vertex 2 26.4 63.8
endloop
endfacet
facet normal -0.9 0 0.4
outer loop
vertex 21 -30.2 52.1
vertex 21.4 -29.7 53.1
vertex 20.9 -28.3 52.1
endloop
endfacet
facet normal -0.8 0 -0.7
outer loop
vertex -18.1 -32.9 52.1
vertex -17.7 -14.1 52.1
vertex -17.3 -34.2 51.1
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex 15.5 -34.2 59.8
vertex 11.6 19.3 63.1
vertex 8.7 14.3 62.8
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -20.2 -19.8 56.9
vertex -22.7 -17.3 56.9
vertex -22.1 -27.6 56.9
endloop
endfacet
facet normal -0.8 -0.5 -0.1
outer loop
vertex 15.6 58.8 63
vertex 16 59.1 54.1
vertex 17.4 56 62.8
endloop
endfacet
facet normal 1 -0.1 0
outer loop
vertex -15.5 56 62.6
vertex -15.7 54 62.7
vertex -15.8 55.5 54.1
endloop
endfacet
facet normal -0.5 0.8 0.2
outer loop
vertex 17.6 -14.5 54
vertex 19.6 -13.2 54
vertex 17.7 -14 52.1
endloop
endfacet
facet normal 0.6 -0.6 0.5
outer loop
vertex 18.5 -27.6 54.1
vertex 17.8 -29 53.1
vertex 20.1 -26.8 53.1
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 22.2 -30.9 56.9
vertex 22.8 -32.2 56.9
vertex 22.7 -18 56.9
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex 15.6 58.8 63
vertex 17.4 56 62.8
vertex 15.7 53.9 62.7
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex -17.5 62.6 62.6
vertex 17.4 62.7 62.6
vertex -16.6 60.8 62.6
endloop
endfacet
facet normal 1 0 -0.2
outer loop
vertex -22.5 -28.4 54.1
vertex -22.1 -27.6 56.9
vertex -22.1 -30.9 56.9
endloop
endfacet
facet normal 0.4 0.9 0.1
outer loop
vertex -22.3 -30.6 54.1
vertex -19.7 -31.6 53.1
vertex -22.3 -30.4 53.1
endloop
endfacet
facet normal 1 -0.2 -0.1
outer loop
vertex -22.3 -30.6 54.1
vertex -22.3 -30.4 53.1
vertex -21.5 -26.9 53.1
endloop
endfacet
facet normal 0.7 0.7 -0.1
outer loop
vertex -22.6 -17.7 54.1
vertex -20.2 -19.8 56.9
vertex -20.8 -19.6 54.1
endloop
endfacet
facet normal 0 1 -0.2
outer loop
vertex 20.8 -31.6 54.1
vertex 18.7 -31.1 56.9
vertex 22.2 -30.9 56.9
endloop
endfacet
facet normal -0.8 -0.5 -0.3
outer loop
vertex 22.7 -18 56.9
vertex 20.8 -14.8 56.9
vertex 22.2 -15.7 54.1
endloop
endfacet
facet normal -0.9 0.5 0.1
outer loop
vertex 1.6 20.1 68.8
vertex 3 23.2 66.7
vertex 1.1 19.9 66.5
endloop
endfacet
facet normal -0.2 0.9 0.5
outer loop
vertex 20.8 -31.6 54.1
vertex 22.1 -30.9 53.1
vertex 19.3 -31.4 53.1
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex 4.2 22.2 63.5
vertex 1.3 18.9 63.3
vertex 4.9 14.4 63.1
endloop
endfacet
facet normal 0 1 -0.1
outer loop
vertex 24.7 54 62.6
vertex 23.6 54 62.8
vertex 23.6 54.1 63.3
endloop
endfacet
facet normal 0.8 0.5 -0.2
outer loop
vertex 19.7 55.3 51.1
vertex 16.7 60.1 51.1
vertex 22 54.1 58.8
endloop
endfacet
facet normal 0.8 0.6 0
outer loop
vertex 16.6 60.8 62.6
vertex 22.1 54 62.6
vertex 22 54.1 58.8
endloop
endfacet
facet normal 1 0 -0.1
outer loop
vertex 22.8 -32.6 52.1
vertex 22.8 -14 52.1
vertex 23 -14.5 54
endloop
endfacet
facet normal -0.1 1 -0.1
outer loop
vertex -18.1 55.8 62.7
vertex -15.5 56 62.6
vertex -15.8 55.5 54.1
endloop
endfacet
facet normal 0.8 0.3 0.6
outer loop
vertex -22.6 -17.7 54.1
vertex -21.3 -19.5 53.1
vertex -22.5 -16.1 53.1
endloop
endfacet
facet normal -0.6 -0.8 -0.1
outer loop
vertex -0.4 25.5 69.1
vertex 3 23.2 66.7
vertex 2.9 23 69
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex 9 26.4 63.8
vertex 2 26.4 63.8
vertex 4.2 22.2 63.5
endloop
endfacet
facet normal 0.7 -0.6 -0.3
outer loop
vertex -19.2 55.5 54.1
vertex -16 60.5 51.1
vertex -15.5 59.5 54.1
endloop
endfacet
facet normal -0.9 0.4 0
outer loop
vertex 1.6 20.1 68.8
vertex 2.9 23 69
vertex 3 23.2 66.7
endloop
endfacet
facet normal 0 1 -0.1
outer loop
vertex -22.8 -14.2 56.9
vertex -17.5 -14.2 56.9
vertex -17.6 -14.5 54
endloop
endfacet
facet normal -0.3 -0.8 -0.4
outer loop
vertex -23 -31.9 54
vertex -18.1 -32.9 52.1
vertex -20 -33.2 54
endloop
endfacet
facet normal 0 1 0
outer loop
vertex -3 13.5 63
vertex -3 13.4 65
vertex 3 13.6 65
endloop
endfacet
facet normal -1 -0.2 0
outer loop
vertex -12.2 24.7 67.1
vertex -11 17.7 68.5
vertex -12 23.3 68.9
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -22.1 -30.9 56.9
vertex -22.1 -27.6 56.9
vertex -22.7 -17.3 56.9
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -22.7 -17.3 56.9
vertex -20.8 -14.8 56.9
vertex -22.8 -14.2 56.9
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex 3 13.6 65
vertex -3 13.4 65
vertex 0.7 18.6 65.3
endloop
endfacet
facet normal 0.7 0.5 0.5
outer loop
vertex 18 -30.2 54
vertex 19.3 -31.4 53.1
vertex 17.8 -29 53.1
endloop
endfacet
facet normal 0.6 0.8 0
outer loop
vertex -3 13.5 63
vertex -7.7 17 65.2
vertex -3 13.4 65
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -17.5 -32.2 56.9
vertex -17.8 -16.8 56.9
vertex -18.2 -27.6 56.9
endloop
endfacet
facet normal -1 -0.1 0
outer loop
vertex -24.3 49.8 62.5
vertex -24.7 54 62.6
vertex -24.7 54 51.1
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -20.8 -14.8 56.9
vertex -17.8 -16.8 56.9
vertex -17.5 -14.2 56.9
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 19.3 -31.4 53.1
vertex 19 -29.6 53.1
vertex 17.8 -29 53.1
endloop
endfacet
facet normal 0 1 0
outer loop
vertex 17.5 47.4 54.4
vertex 17.5 47.4 51.4
vertex 15.7 47.3 54.2
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 23 -31.9 54
vertex 17.6 -32 54
vertex 20.1 -33.2 54
endloop
endfacet
facet normal 0.9 -0.2 -0.4
outer loop
vertex 18.5 -27.6 54.1
vertex 18 -30.2 54
vertex 17.8 -29 53.1
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 19.6 -13.2 54
vertex 17.6 -14.5 54
vertex 23 -14.5 54
endloop
endfacet
facet normal 1 -0.1 0
outer loop
vertex 17 50.3 51.8
vertex 17.5 54.2 51.1
vertex 17.5 54.2 54.1
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex -17.4 30.1 51.1
vertex -24.1 48.9 51.1
vertex -16.5 55 51.1
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex -11.9 19.9 62.8
vertex -17.1 -34.2 59.5
vertex -7.4 13.2 62.4
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex 17.7 -32.3 52.1
vertex 19 -29.1 52.1
vertex 21 -30.2 52.1
endloop
endfacet
facet normal -0.8 0.6 0
outer loop
vertex 17.5 54.2 51.1
vertex 16.6 52.9 51.1
vertex 16.6 53 54.1
endloop
endfacet
facet normal -0.7 -0.7 0.2
outer loop
vertex 4.1 31.4 64
vertex 9 26.4 63.8
vertex 5.6 30.4 66
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -17.5 -32.2 56.9
vertex -18.2 -27.6 56.9
vertex -18.9 -31.2 56.9
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex 22 54.1 58.8
vertex 24.7 54 58.8
vertex 23.7 47.5 58.8
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -22.7 -17.3 56.9
vertex -22.8 -14.2 56.9
vertex -22.8 -32.2 56.9
endloop
endfacet
facet normal 0.5 -0.9 0
outer loop
vertex -1.9 24.2 66.7
vertex -0.9 25.1 61.1
vertex 0.2 25.3 66.8
endloop
endfacet
facet normal -0.2 0 -1
outer loop
vertex -19 -28.8 52.1
vertex -21.2 -17.9 52.6
vertex -19.2 -18 52.1
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex -0.9 25.1 61.1
vertex -15.7 54 62.7
vertex 15.7 53.9 62.7
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex 21.2 -17.8 52.1
vertex 20.6 -16 52.1
vertex 22.8 -14 52.1
endloop
endfacet
facet normal -0.1 1 -0.1
outer loop
vertex 1.6 20.1 68.8
vertex 1.1 19.9 66.5
vertex -1.3 19.8 68.8
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex 20.9 -28.3 52.1
vertex 19 -29.1 52.1
vertex 19.2 -18 52.1
endloop
endfacet
facet normal -0.4 0.3 0.9
outer loop
vertex -5.6 33.7 67.2
vertex -11.7 28.9 66.1
vertex -12.2 24.7 67.1
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex 15.6 54 64.7
vertex -15.6 54 64.7
vertex 0.1 34.9 63.6
endloop
endfacet
facet normal 0.4 -0.9 0
outer loop
vertex 17.5 54.2 54.1
vertex 17.5 54.2 51.1
vertex 19.7 55.3 51.1
endloop
endfacet
facet normal -1 -0.1 0
outer loop
vertex -24.3 49.8 62.5
vertex -24.7 54 51.1
vertex -24.1 48.9 51.1
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex 6 -34.1 59.3
vertex -6 -30.4 59.7
vertex -6 -34.2 59.4
endloop
endfacet
facet normal 0 0.1 1
outer loop
vertex 17.2 62.1 64.2
vertex -17.2 62.1 64.2
vertex -15.6 54 64.7
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex -11.9 19.9 62.8
vertex -11 28 63.2
vertex -15.6 54 64.7
endloop
endfacet
facet normal 0 1 0
outer loop
vertex -23.6 54 62.8
vertex -22.1 54 62.6
vertex -24.7 54 62.6
endloop
endfacet
facet normal 1 0 0
outer loop
vertex 17.4 30.2 51.1
vertex 17.5 -14.2 56.9
vertex 17.6 -14.5 54
endloop
endfacet
facet normal -0.7 0.7 -0.3
outer loop
vertex -11.7 28.9 66.1
vertex -7.7 33.4 66.6
vertex -6.7 34.2 65.9
endloop
endfacet
facet normal 0 1 0
outer loop
vertex -24.7 54 51.1
vertex -24.7 54 62.6
vertex -22.1 54 51.1
endloop
endfacet
facet normal 0.9 -0.3 0
outer loop
vertex 23.6 47.4 51.1
vertex 17.4 30.2 61.4
vertex 17.4 30.2 51.1
endloop
endfacet
facet normal -1 0 -0.1
outer loop
vertex 15.5 50.4 59.8
vertex 15.9 50.3 54.2
vertex 15.7 47.3 54.2
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex -15.5 -34.2 57.8
vertex -15.7 54 62.7
vertex -1 20.8 60.8
endloop
endfacet
facet normal -0.2 0.9 -0.4
outer loop
vertex -3.7 34.5 65.2
vertex 0.1 34.9 63.6
vertex -6.5 33.1 63.5
endloop
endfacet
facet normal 0.6 -0.3 -0.8
outer loop
vertex 11.6 19.3 63.1
vertex 9.9 13.6 63.9
vertex 8.7 14.3 62.8
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex -22.8 -13.8 52.1
vertex -17.7 -14.1 52.1
vertex -20.6 -16 52.1
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 4.5 33.6 69.5
vertex -1.3 34.3 69.5
vertex -0.4 25.5 69.1
endloop
endfacet
facet normal 1 0 0.1
outer loop
vertex 23 -31.9 54
vertex 23 -14.5 54
vertex 22.8 -14.2 56.9
endloop
endfacet
facet normal -1 -0.2 0
outer loop
vertex 16.6 53 54.1
vertex 16.6 52.9 51.1
vertex 17 50.3 51.8
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -10.2 28.6 69.1
vertex -12 23.3 68.9
vertex -2.9 22.6 69
endloop
endfacet
facet normal -0.1 -0.2 1
outer loop
vertex 6 -30.1 59.9
vertex 6 -34.1 59.3
vertex 15.5 -34.2 59.8
endloop
endfacet
facet normal -0.9 0 -0.3
outer loop
vertex 17.2 -34.2 51.1
vertex 16.2 -34.2 54.1
vertex 16.5 47.3 51.8
endloop
endfacet
facet normal -0.9 0.2 -0.4
outer loop
vertex 15.9 50.3 54.2
vertex 16.6 53 54.1
vertex 17 50.3 51.8
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex -16.5 56 62.8
vertex -18.1 55.8 62.7
vertex -15.6 58.8 63
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 4.5 33.6 69.5
vertex -0.4 25.5 69.1
vertex 2.9 23 69
endloop
endfacet
facet normal -0.6 -0.8 -0.1
outer loop
vertex -0.4 25.5 69.1
vertex 0.2 25.3 66.8
vertex 3 23.2 66.7
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex 22.8 -14 52.1
vertex 22.8 -32.6 52.1
vertex 20.9 -28.3 52.1
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex -24.1 48.9 51.1
vertex -24.7 54 51.1
vertex -20 55 51.1
endloop
endfacet
facet normal -0.6 -0.5 -0.6
outer loop
vertex -10.1 15.9 64.9
vertex -8.2 12.1 65.9
vertex -12.5 17.7 65.9
endloop
endfacet
facet normal 1 -0.1 -0.1
outer loop
vertex 24.7 54 58.8
vertex 24.4 50.7 62.5
vertex 23.7 47.5 58.8
endloop
endfacet
facet normal 0.4 -0.6 0.7
outer loop
vertex 8.6 14.3 65.2
vertex 3.7 11.2 64.9
vertex 9.9 13.6 63.9
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex -16.5 55 51.1
vertex -17.3 -34.2 51.1
vertex -17.4 30.1 51.1
endloop
endfacet
facet normal -0.6 0.8 0
outer loop
vertex 18.9 55.2 54.1
vertex 17.5 54.2 51.1
vertex 17.5 54.2 54.1
endloop
endfacet
facet normal 0 -1 -0.1
outer loop
vertex 17.6 -32 54
vertex 23 -31.9 54
vertex 22.8 -32.2 56.9
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex -7.4 13.2 62.4
vertex -6 -30.4 59.7
vertex -0.2 10.7 62.3
endloop
endfacet
facet normal 0.1 0 1
outer loop
vertex 10 16 68.5
vertex 11.8 19.7 68.4
vertex 2.9 23 69
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex -11 28 63.2
vertex -6.5 33.1 63.5
vertex -15.6 54 64.7
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex 16.2 -34.2 54.1
vertex 17.3 -34.2 59
vertex 15.5 -34.2 57.8
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -17.5 -14.2 56.9
vertex -22.8 -14.2 56.9
vertex -20.8 -14.8 56.9
endloop
endfacet
facet normal -0.6 0.6 -0.5
outer loop
vertex 21.2 -17.8 52.1
vertex 19.9 -18.4 53.1
vertex 21.4 -16.8 53.1
endloop
endfacet
facet normal -1 0 0.2
outer loop
vertex -17.5 -14.2 56.9
vertex -17.5 -32.2 56.9
vertex -17.1 -34.2 59.5
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -0.4 25.5 69.1
vertex -10.2 28.6 69.1
vertex -2.9 22.6 69
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex 21.2 -17.8 52.1
vertex 20.9 -28.3 52.1
vertex 19.2 -18 52.1
endloop
endfacet
facet normal 0.4 -0.5 0.8
outer loop
vertex 8.1 13.5 67.6
vertex 10 16 68.5
vertex 2.9 10.8 68.2
endloop
endfacet
facet normal 0.1 -0.1 1
outer loop
vertex 15.5 -34.2 59.8
vertex 15.6 54 64.7
vertex 11.6 19.3 63.1
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex -21 -30.2 52.1
vertex -18.1 -32.9 52.1
vertex -23.1 -31.9 52.1
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex 24.7 54 62.6
vertex 22.1 54 62.6
vertex 17.4 62.7 62.6
endloop
endfacet
facet normal 0 1 0
outer loop
vertex -19.4 54 62.8
vertex -22.1 54 62.6
vertex -23.6 54 62.8
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex -15.6 54 64.7
vertex -17.1 -34.2 59.5
vertex -11.9 19.9 62.8
endloop
endfacet
facet normal -0.7 -0.1 -0.7
outer loop
vertex -12.1 22.4 65
vertex -12.5 17.7 65.9
vertex -13.2 24.2 66.1
endloop
endfacet
facet normal -0.7 -0.5 0.5
outer loop
vertex -9 14 66.9
vertex -12.5 17.7 65.9
vertex -8.2 12.1 65.9
endloop
endfacet
facet normal 1 0.1 -0.1
outer loop
vertex -22.3 -30.6 54.1
vertex -22.5 -28.4 54.1
vertex -22.1 -30.9 56.9
endloop
endfacet
facet normal -0.1 -0.9 0.5
outer loop
vertex -21.1 -28.5 52.1
vertex -19 -28.8 52.1
vertex -19.9 -28.1 53.1
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex 15.6 30.1 63.4
vertex 15.8 31.9 63.5
vertex 16 33.7 63.6
endloop
endfacet
facet normal 0.4 0.7 -0.6
outer loop
vertex 4.1 33.9 67
vertex 4.9 34.8 68.7
vertex 9.6 31.9 68.1
endloop
endfacet
facet normal -0.3 0.1 0.9
outer loop
vertex -5.6 33.7 67.2
vertex -7.7 33.4 66.6
vertex -11.7 28.9 66.1
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex -11 17.7 68.5
vertex -7.8 13.3 68.2
vertex -1.3 19.8 68.8
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex -16.6 34.3 63.5
vertex -15.6 54 64.7
vertex -23 53.9 64.5
endloop
endfacet
facet normal 0.1 0 -1
outer loop
vertex 17.5 54.2 51.1
vertex 17.5 47.4 51.4
vertex 16.6 52.9 51.1
endloop
endfacet
facet normal 0.2 -0.1 1
outer loop
vertex 15.8 31.9 63.5
vertex 16.5 33.8 63.4
vertex 15.6 54 64.7
endloop
endfacet
facet normal 0.4 0.9 0.2
outer loop
vertex 20.8 -31.6 54.1
vertex 18 -30.2 54
vertex 18.7 -31.1 56.9
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex 2.2 22.9 61
vertex 15.5 -34.2 57.8
vertex -1 20.8 60.8
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex 15.7 53.9 62.7
vertex 15.5 -34.2 57.8
vertex 2.2 22.9 61
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -21.3 -19.5 53.1
vertex -17.9 -18.1 53.1
vertex -19.2 -17.9 53.1
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex -3 13.5 63
vertex 4.9 14.4 63.1
vertex 1.3 18.9 63.3
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex -15.6 58.8 63
vertex -15.7 54 62.7
vertex -16.5 56 62.8
endloop
endfacet
facet normal 0.8 -0.1 0.7
outer loop
vertex 23 53.9 64.5
vertex 24.4 50.7 62.5
vertex 24.7 54 62.6
endloop
endfacet
facet normal 0.5 0.8 0.4
outer loop
vertex 21 -30.2 52.1
vertex 19 -29.1 52.1
vertex 19 -29.6 53.1
endloop
endfacet
facet normal -0.2 -1 0.2
outer loop
vertex 20.8 -14.8 56.9
vertex 18.9 -15.1 54
vertex 22.2 -15.7 54.1
endloop
endfacet
facet normal 0.9 -0.5 0.1
outer loop
vertex 17.8 -16.8 56.9
vertex 17.8 -17.2 54.1
vertex 18.9 -15.1 54
endloop
endfacet
facet normal 0.6 -0.5 0.6
outer loop
vertex 19.2 -18 52.1
vertex 20.6 -16 52.1
vertex 19.5 -16.3 53.1
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex 17.2 -34.2 51.1
vertex 16.6 52.9 51.1
vertex 17.4 30.2 51.1
endloop
endfacet
facet normal -1 0 0.1
outer loop
vertex 15.5 -34.2 57.8
vertex 15.7 53.9 62.7
vertex 15.5 47.4 59.8
endloop
endfacet
facet normal 0.2 -0.1 1
outer loop
vertex 16.5 33.8 63.4
vertex 15.8 31.9 63.5
vertex 15.6 30.1 63.4
endloop
endfacet
facet normal 1 -0.3 0
outer loop
vertex -21.2 -17.9 52.6
vertex -20.6 -16 52.1
vertex -20.7 -16 53.1
endloop
endfacet
facet normal 0 1 -0.1
outer loop
vertex -17.6 -14.5 54
vertex -23 -14.5 54
vertex -22.8 -14.2 56.9
endloop
endfacet
facet normal 1 0 0
outer loop
vertex 17.5 54.2 58.8
vertex 17.5 47.4 58.8
vertex 17.5 50.3 54.4
endloop
endfacet
facet normal 0.6 -0.5 -0.7
outer loop
vertex 8.6 14.3 65.2
vertex 11.8 16.1 66.7
vertex 7.8 11.8 66.4
endloop
endfacet
facet normal -0.2 0.3 0.9
outer loop
vertex -19.2 -17.9 53.1
vertex -21.2 -17.9 52.6
vertex -21.3 -19.5 53.1
endloop
endfacet
facet normal -1 0 -0.2
outer loop
vertex 17.2 -34.2 51.1
vertex 16.5 47.3 51.8
vertex 16.6 52.9 51.1
endloop
endfacet
facet normal 0.7 -0.3 -0.6
outer loop
vertex 11.6 19.3 63.1
vertex 13.1 20.1 64.6
vertex 9.9 13.6 63.9
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 20.1 -26.8 53.1
vertex 19 -29.6 53.1
vertex 21.9 -28.2 53.1
endloop
endfacet
facet normal 0.5 -0.8 -0.1
outer loop
vertex -8.6 27.7 63.8
vertex -1.8 32.2 64.1
vertex -1 32.4 66.1
endloop
endfacet
facet normal 1 0 0
outer loop
vertex 17.5 54.2 54.1
vertex 17.5 54.2 58.8
vertex 17.5 50.3 54.4
endloop
endfacet
facet normal 0.7 0 0.7
outer loop
vertex 17 50.3 51.8
vertex 17.5 47.4 51.4
vertex 17.5 54.2 51.1
endloop
endfacet
facet normal 1 0 0
outer loop
vertex 17.5 47.4 58.8
vertex 17.5 47.4 54.4
vertex 17.5 50.3 54.4
endloop
endfacet
facet normal -0.8 -0.6 0
outer loop
vertex -19.2 -18 52.1
vertex -20.7 -16 53.1
vertex -20.6 -16 52.1
endloop
endfacet
facet normal 0 1 0
outer loop
vertex 23.7 47.5 58.8
vertex 23.6 47.4 51.1
vertex 17.5 47.4 54.4
endloop
endfacet
facet normal 0 1 0
outer loop
vertex -19.2 -18 52.1
vertex -21.2 -17.9 52.6
vertex -19.2 -17.9 53.1
endloop
endfacet
facet normal -0.3 0.9 0.4
outer loop
vertex -20.8 -19.6 54.1
vertex -18.2 -18.6 54.1
vertex -17.9 -18.1 53.1
endloop
endfacet
facet normal 0.7 0.1 -0.7
outer loop
vertex 11.6 26.1 63.7
vertex 12.9 25.9 65
vertex 13.1 20.1 64.6
endloop
endfacet
facet normal 0.1 1 0.1
outer loop
vertex 4.1 33.9 67
vertex -1.3 34.3 69.5
vertex 4.5 33.6 69.5
endloop
endfacet
facet normal 0 -1 -0.3
outer loop
vertex -19.9 -26.7 54.1
vertex -18.2 -27.6 56.9
vertex -22.1 -27.6 56.9
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 21.4 -29.7 53.1
vertex 19 -29.6 53.1
vertex 22.1 -30.9 53.1
endloop
endfacet
facet normal 0.6 0.1 0.8
outer loop
vertex -22.3 -30.6 54.1
vertex -21.5 -26.9 53.1
vertex -22.5 -28.4 54.1
endloop
endfacet
facet normal 0.9 0.2 -0.5
outer loop
vertex 19.2 -18 52.1
vertex 19.5 -16.3 53.1
vertex 19.9 -18.4 53.1
endloop
endfacet
facet normal -1 -0.1 0.1
outer loop
vertex 0 9.4 63.4
vertex 0 10.7 64.8
vertex -0.2 10.7 62.3
endloop
endfacet
facet normal -0.7 0.7 -0.1
outer loop
vertex -16.6 60.8 62.6
vertex -16 60.5 51.1
vertex -22.1 54 51.1
endloop
endfacet
facet normal 0.4 -0.9 0.1
outer loop
vertex 20.3 -26.8 54.1
vertex 18.3 -27.5 56.9
vertex 18.5 -27.6 54.1
endloop
endfacet
facet normal 1 -0.2 0
outer loop
vertex 17.6 -32 54
vertex 17.3 -34.2 59
vertex 17.2 -34.2 51.1
endloop
endfacet
facet normal -1 0 0
outer loop
vertex -17.6 -14.5 54
vertex -17.5 -14.2 56.9
vertex -17.4 30.1 51.1
endloop
endfacet
facet normal 0 1 0
outer loop
vertex 17.5 47.4 58.8
vertex 23.7 47.5 58.8
vertex 17.5 47.4 54.4
endloop
endfacet
facet normal 0 -0.9 0.5
outer loop
vertex 1.6 10.2 67
vertex 2.9 10.8 68.2
vertex -2.9 10.9 68.1
endloop
endfacet
facet normal -0.3 -0.9 -0.3
outer loop
vertex -4.9 11.5 64.9
vertex -7.4 13.2 62.4
vertex -0.2 10.7 62.3
endloop
endfacet
facet normal 0.4 -0.8 -0.4
outer loop
vertex 19 -29.1 52.1
vertex 21.9 -28.2 53.1
vertex 19 -29.6 53.1
endloop
endfacet
facet normal -1 0 -0.3
outer loop
vertex -17.7 -14.1 52.1
vertex -17.4 30.1 51.1
vertex -17.3 -34.2 51.1
endloop
endfacet
facet normal 0.4 0.9 0.1
outer loop
vertex -22.3 -30.6 54.1
vertex -22.1 -30.9 56.9
vertex -19.6 -31.6 54.1
endloop
endfacet
facet normal 0.9 -0.4 0.1
outer loop
vertex -21.6 -15.1 54
vertex -22.7 -17.3 56.9
vertex -22.6 -17.7 54.1
endloop
endfacet
facet normal 0.9 0 0.4
outer loop
vertex -8.6 27.7 63.8
vertex -9.7 22.6 65.5
vertex -8.9 18.8 63.3
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex 4.9 14.4 63.1
vertex 9.1 19.5 63.4
vertex 4.2 22.2 63.5
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex 9 26.4 63.8
vertex 4.1 31.4 64
vertex 2 26.4 63.8
endloop
endfacet
facet normal -0.4 0.9 -0.2
outer loop
vertex 22.7 -18 56.9
vertex 22.1 -18.8 54
vertex 19.6 -19.5 56.9
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -19.2 -17.9 53.1
vertex -19.3 -15 53.1
vertex -20.7 -16 53.1
endloop
endfacet
facet normal 0 1 -0.2
outer loop
vertex -15.8 55.5 54.1
vertex -20 55 51.1
vertex -19.2 55.5 54.1
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 17.8 -16.8 56.9
vertex 18.3 -27.5 56.9
vertex 19.6 -19.5 56.9
endloop
endfacet
facet normal 0.4 -0.1 0.9
outer loop
vertex 16.5 33.8 63.4
vertex 15.5 -34.2 59.8
vertex 17.3 -34.2 59
endloop
endfacet
facet normal -0.2 -0.8 0.5
outer loop
vertex 24.1 54.3 63.7
vertex 22 55.1 64.4
vertex 23.6 54.1 63.3
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex 22.1 54 62.6
vertex 16.6 60.8 62.6
vertex 17.4 62.7 62.6
endloop
endfacet
facet normal -0.9 -0.4 -0.1
outer loop
vertex 0.2 25.3 66.8
vertex 2.2 22.9 61
vertex 1.9 21.5 66.6
endloop
endfacet
facet normal 0.9 0.3 -0.2
outer loop
vertex -8.9 18.8 63.3
vertex -9.7 22.6 65.5
vertex -7.7 17 65.2
endloop
endfacet
facet normal -0.8 -0.5 -0.3
outer loop
vertex 16 59.1 54.1
vertex 16.7 60.1 51.1
vertex 19.7 55.3 51.1
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex -16.6 60.8 62.6
vertex -22.1 54 62.6
vertex -17.5 62.6 62.6
endloop
endfacet
facet normal -0.5 0.8 0.2
outer loop
vertex 1.9 21.5 66.6
vertex 2.2 22.9 61
vertex -1 20.8 60.8
endloop
endfacet
facet normal -1 0 0.2
outer loop
vertex 9 26.4 63.8
vertex 9.1 19.5 63.4
vertex 9.5 25 65.7
endloop
endfacet
facet normal -0.8 0.6 0.1
outer loop
vertex -19.6 -31.6 54.1
vertex -18.9 -31.2 56.9
vertex -17.8 -29.1 54.1
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex -16 -34.2 54.1
vertex -15.5 -34.2 57.8
vertex -17.1 -34.2 59.5
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex 1.1 19.9 66.5
vertex 3 23.2 66.7
vertex 1.9 21.5 66.6
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex 1.9 21.5 66.6
vertex -1 20.7 66.5
vertex 1.1 19.9 66.5
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -19.9 -28.1 53.1
vertex -19.1 -29.7 53.1
vertex -17.8 -28.8 53.1
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -21.5 -29.6 53.1
vertex -19.9 -28.1 53.1
vertex -21.5 -26.9 53.1
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -20 -33.2 54
vertex -17.6 -31.9 54
vertex -23 -31.9 54
endloop
endfacet
facet normal 0 0.9 -0.5
outer loop
vertex -21 -30.2 52.1
vertex -21.5 -29.6 53.1
vertex -19.1 -29.7 53.1
endloop
endfacet
facet normal 0.6 0.2 0.8
outer loop
vertex -22.5 -16.1 53.1
vertex -21.3 -19.5 53.1
vertex -21.2 -17.9 52.6
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex -15.7 54 62.7
vertex -18.1 55.8 62.7
vertex -16.5 56 62.8
endloop
endfacet
facet normal -0.2 -0.8 -0.5
outer loop
vertex 20.6 -16 52.1
vertex 21.4 -16.8 53.1
vertex 19.5 -16.3 53.1
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -21.5 -29.6 53.1
vertex -19.7 -31.6 53.1
vertex -19.1 -29.7 53.1
endloop
endfacet
facet normal -0.7 -0.7 0.3
outer loop
vertex -19.9 -26.7 54.1
vertex -17.8 -29.1 54.1
vertex -18.2 -27.6 56.9
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 19.3 -31.4 53.1
vertex 22.1 -30.9 53.1
vertex 19 -29.6 53.1
endloop
endfacet
facet normal 0 1 0
outer loop
vertex 23.6 47.4 51.1
vertex 17.5 47.4 51.4
vertex 17.5 47.4 54.4
endloop
endfacet
facet normal 0.1 0.9 -0.4
outer loop
vertex -20.1 -13.3 54
vertex -17.7 -14.1 52.1
vertex -22.8 -13.8 52.1
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex 1.6 20.1 68.8
vertex 10 16 68.5
vertex 2.9 23 69
endloop
endfacet
facet normal -0.3 1 0
outer loop
vertex 19.6 -19.5 56.9
vertex 22.1 -18.8 54
vertex 19.6 -19.5 54
endloop
endfacet
facet normal -1 -0.1 0.2
outer loop
vertex -18.2 -18.6 54.1
vertex -17.8 -16.8 56.9
vertex -18.5 -15.5 54.1
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex -17.1 -34.2 59.5
vertex -6 -30.4 59.7
vertex -7.4 13.2 62.4
endloop
endfacet
facet normal -0.7 0.6 0.4
outer loop
vertex -23 53.9 64.5
vertex -21.9 55.2 64.4
vertex -23.6 54.1 63.2
endloop
endfacet
facet normal 1 0 -0.2
outer loop
vertex -16.5 55 51.1
vertex -15.8 55.5 54.1
vertex -16 -34.2 54.1
endloop
endfacet
facet normal 0.4 0.9 -0.1
outer loop
vertex -22.3 -30.6 54.1
vertex -19.6 -31.6 54.1
vertex -19.7 -31.6 53.1
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -18.9 -31.2 56.9
vertex -22.1 -30.9 56.9
vertex -22.8 -32.2 56.9
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -17.8 -16.8 56.9
vertex -17.5 -32.2 56.9
vertex -17.5 -14.2 56.9
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 22.7 -18 56.9
vertex 19.6 -19.5 56.9
vertex 22 -27.5 56.9
endloop
endfacet
facet normal -0.1 0.9 -0.3
outer loop
vertex 2 26.4 63.8
vertex -3.4 25.6 63.7
vertex -2.1 26.5 65.8
endloop
endfacet
facet normal 0.6 -0.6 -0.5
outer loop
vertex -21.1 -28.5 52.1
vertex -19.9 -28.1 53.1
vertex -21.5 -29.6 53.1
endloop
endfacet
facet normal -0.7 0.6 -0.3
outer loop
vertex -18.2 -18.6 54.1
vertex -20.2 -19.8 56.9
vertex -17.8 -16.8 56.9
endloop
endfacet
facet normal 0.6 -0.8 0.1
outer loop
vertex 0.7 18.6 65.3
vertex 1.3 18.9 63.3
vertex 4 21.1 65.5
endloop
endfacet
facet normal 0.4 -0.7 -0.6
outer loop
vertex -19.9 -26.7 54.1
vertex -22.5 -28.4 54.1
vertex -21.5 -26.9 53.1
endloop
endfacet
facet normal -0.3 0.9 0.1
outer loop
vertex -20.8 -19.6 54.1
vertex -20.2 -19.8 56.9
vertex -18.2 -18.6 54.1
endloop
endfacet
facet normal 0.7 -0.6 -0.3
outer loop
vertex 4 21.1 65.5
vertex 1.3 18.9 63.3
vertex 4.2 22.2 63.5
endloop
endfacet
facet normal -0.1 0 -1
outer loop
vertex 17.5 47.4 51.4
vertex 23.6 47.4 51.1
vertex 17.4 30.2 51.1
endloop
endfacet
facet normal -0.1 0.9 0.4
outer loop
vertex 19.2 -18 52.1
vertex 19.9 -18.4 53.1
vertex 21.2 -17.8 52.1
endloop
endfacet
facet normal -0.2 -1 0
outer loop
vertex -23 -31.9 54
vertex -23.1 -31.9 52.1
vertex -18.1 -32.9 52.1
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex -2.4 20.8 66.5
vertex 1.1 19.9 66.5
vertex -1 20.7 66.5
endloop
endfacet
facet normal 0 -1 -0.2
outer loop
vertex 20.3 -26.8 54.1
vertex 22 -27.5 56.9
vertex 18.3 -27.5 56.9
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex 9.5 25 65.7
vertex 4 21.1 65.5
vertex 2.9 25.6 65.7
endloop
endfacet
facet normal 1 -0.2 0.1
outer loop
vertex 18 -30.2 54
vertex 18.5 -27.6 54.1
vertex 18.3 -27.5 56.9
endloop
endfacet
facet normal 0.9 -0.1 0.3
outer loop
vertex -2.9 22.6 69
vertex -2.4 20.8 66.5
vertex -1.9 24.2 66.7
endloop
endfacet
facet normal -0.9 0 -0.4
outer loop
vertex -3.4 25.6 63.7
vertex -3 19.7 63.4
vertex -3.8 20.4 65.4
endloop
endfacet
facet normal -0.7 -0.1 0.7
outer loop
vertex -12.2 24.7 67.1
vertex -13.2 24.2 66.1
vertex -12.5 17.7 65.9
endloop
endfacet
facet normal 1 0.1 -0.2
outer loop
vertex 18 -30.2 54
vertex 18.3 -27.5 56.9
vertex 18.7 -31.1 56.9
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex -3.4 25.6 63.7
vertex -1.8 32.2 64.1
vertex -8.6 27.7 63.8
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -22.1 -27.6 56.9
vertex -18.2 -27.6 56.9
vertex -20.2 -19.8 56.9
endloop
endfacet
facet normal 0.1 0 -1
outer loop
vertex 15.9 50.3 54.2
vertex 17.5 50.3 54.4
vertex 17.5 47.4 54.4
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 22.1 -30.9 53.1
vertex 21.9 -28.2 53.1
vertex 21.4 -29.7 53.1
endloop
endfacet
facet normal -0.7 0.5 -0.5
outer loop
vertex 22.8 -28.9 54.1
vertex 22.1 -30.9 53.1
vertex 20.8 -31.6 54.1
endloop
endfacet
facet normal 0 0.4 0.9
outer loop
vertex -5.6 33.7 67.2
vertex 4.1 33.9 67
vertex -0.4 36 66.2
endloop
endfacet
facet normal -0.1 -1 0.1
outer loop
vertex -1.8 32.2 64.1
vertex 4.1 31.4 64
vertex -1 32.4 66.1
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex -2.1 26.5 65.8
vertex 5.6 30.4 66
vertex 2.9 25.6 65.7
endloop
endfacet
facet normal -0.7 0.6 0.3
outer loop
vertex 9.1 19.5 63.4
vertex 4.9 14.4 63.1
vertex 8.1 17.2 65.2
endloop
endfacet
facet normal -0.2 -1 -0.2
outer loop
vertex -3 19.7 63.4
vertex 1.3 18.9 63.3
vertex 0.7 18.6 65.3
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex 15.6 54 64.7
vertex 0.1 34.9 63.6
vertex 7.6 32.4 63.5
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -18.2 -27.6 56.9
vertex -17.8 -16.8 56.9
vertex -20.2 -19.8 56.9
endloop
endfacet
facet normal 0.8 0.6 0
outer loop
vertex 19.6 -19.5 56.9
vertex 19.6 -19.5 54
vertex 17.8 -17.2 54.1
endloop
endfacet
facet normal -0.8 0.4 0.5
outer loop
vertex 22.1 -18.8 54
vertex 22.6 -16.6 53.1
vertex 21.1 -19.6 53.1
endloop
endfacet
facet normal 0.4 -0.8 0.3
outer loop
vertex -20 -33.2 54
vertex -18.1 -32.9 52.1
vertex -17.6 -31.9 54
endloop
endfacet
facet normal 0 1 0
outer loop
vertex 17.5 47.4 51.4
vertex 16.5 47.3 51.8
vertex 15.7 47.3 54.2
endloop
endfacet
facet normal 0.8 -0.4 0.5
outer loop
vertex 17.8 -17.2 54.1
vertex 17.9 -18 53.1
vertex 18.9 -15.1 54
endloop
endfacet
facet normal 0.1 0 -1
outer loop
vertex 15.7 47.3 54.2
vertex 15.9 50.3 54.2
vertex 17.5 47.4 54.4
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex -15.6 58.8 63
vertex 15.6 58.8 63
vertex 15.7 53.9 62.7
endloop
endfacet
facet normal 0.4 0.7 0.6
outer loop
vertex 19.6 -19.5 54
vertex 21.1 -19.6 53.1
vertex 17.9 -18 53.1
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 20.1 -26.8 53.1
vertex 17.8 -29 53.1
vertex 19 -29.6 53.1
endloop
endfacet
facet normal 1 0 0
outer loop
vertex -15.8 55.5 54.1
vertex -15.7 54 62.7
vertex -16 -34.2 54.1
endloop
endfacet
facet normal 0 0.9 0.3
outer loop
vertex 17.4 62.7 62.6
vertex -17.5 62.6 62.6
vertex -17.2 62.1 64.2
endloop
endfacet
facet normal 0.4 0.9 0.1
outer loop
vertex -17.6 -14.5 54
vertex -17.7 -14.1 52.1
vertex -20.1 -13.3 54
endloop
endfacet
facet normal 0.4 0.4 0.8
outer loop
vertex 9.6 31.9 68.1
vertex 4.9 34.8 68.7
vertex 4.5 33.6 69.5
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex -8.6 27.7 63.8
vertex -8.9 18.8 63.3
vertex -3.4 25.6 63.7
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex -3 19.7 63.4
vertex -3.4 25.6 63.7
vertex -8.9 18.8 63.3
endloop
endfacet
facet normal -0.7 0.7 0
outer loop
vertex -5.6 33.7 67.2
vertex -10.2 28.6 69.1
vertex -6.5 32.6 69.3
endloop
endfacet
facet normal 0.8 0.6 -0.1
outer loop
vertex 19.6 -19.5 56.9
vertex 17.8 -17.2 54.1
vertex 17.8 -16.8 56.9
endloop
endfacet
facet normal -0.2 0.9 -0.5
outer loop
vertex 22.1 -18.8 54
vertex 21.1 -19.6 53.1
vertex 19.6 -19.5 54
endloop
endfacet
facet normal -0.9 -0.1 -0.3
outer loop
vertex -18.2 -18.6 54.1
vertex -18.5 -15.5 54.1
vertex -17.9 -18.1 53.1
endloop
endfacet
facet normal 0 -1 0.2
outer loop
vertex 24.7 54 62.6
vertex 24.1 54.3 63.7
vertex 23.6 54 62.8
endloop
endfacet
facet normal 0.3 -0.9 0.1
outer loop
vertex 23.6 54 62.8
vertex 24.1 54.3 63.7
vertex 23.6 54.1 63.3
endloop
endfacet
facet normal -0.3 0.9 0.3
outer loop
vertex -5.6 33.7 67.2
vertex -6.5 32.6 69.3
vertex -1.3 34.3 69.5
endloop
endfacet
facet normal 0 -0.9 0.5
outer loop
vertex 1.6 10.2 67
vertex -1.9 9.4 65.9
vertex 3.1 9.7 65.9
endloop
endfacet
facet normal 0.8 -0.1 -0.6
outer loop
vertex 11.7 19.5 65.7
vertex 13.5 23.4 67.4
vertex 11.8 16.1 66.7
endloop
endfacet
facet normal 0 0.1 1
outer loop
vertex -23 53.9 64.5
vertex -15.6 54 64.7
vertex -21.9 55.2 64.4
endloop
endfacet
facet normal -1 0 0
outer loop
vertex -17.4 30.2 61.4
vertex -17.4 30.1 51.1
vertex -17.5 -14.2 56.9
endloop
endfacet
facet normal 0 1 -0.1
outer loop
vertex 16.6 60.8 62.6
vertex 16.7 60.1 51.1
vertex -16 60.5 51.1
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex -6 -30.4 59.7
vertex 6 -30.1 59.9
vertex -0.2 10.7 62.3
endloop
endfacet
facet normal -0.6 -0.8 0.1
outer loop
vertex 20.3 -26.8 54.1
vertex 20.1 -26.8 53.1
vertex 21.9 -28.2 53.1
endloop
endfacet
facet normal -0.2 -0.2 -1
outer loop
vertex -20.6 -16 52.1
vertex -21.2 -17.9 52.6
vertex -22.8 -13.8 52.1
endloop
endfacet
facet normal 1 -0.1 0
outer loop
vertex 17.3 -34.2 59
vertex 17.6 -32 54
vertex 17.5 -32.2 56.9
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex 17.5 47.4 58.8
vertex 17.5 54.2 58.8
vertex 22 54.1 58.8
endloop
endfacet
facet normal -0.8 -0.5 -0.3
outer loop
vertex -10.1 15.9 64.9
vertex -11.9 19.9 62.8
vertex -7.4 13.2 62.4
endloop
endfacet
facet normal 0.9 -0.3 0
outer loop
vertex 17.4 30.2 61.4
vertex 23.6 47.4 51.1
vertex 23.7 47.5 58.8
endloop
endfacet
facet normal -0.5 -0.2 0.8
outer loop
vertex -17.4 30.2 61.4
vertex -23 53.9 64.5
vertex -24.3 49.8 62.5
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex 17.3 -34.2 59
vertex 15.5 -34.2 59.8
vertex 15.5 -34.2 57.8
endloop
endfacet
facet normal -0.9 0 0.4
outer loop
vertex -16.6 34.3 63.5
vertex -17.4 30.2 61.4
vertex -17.1 -34.2 59.5
endloop
endfacet
facet normal 0 0.9 0.4
outer loop
vertex 17.4 62.7 62.6
vertex -17.2 62.1 64.2
vertex 17.2 62.1 64.2
endloop
endfacet
facet normal 0 1 0
outer loop
vertex 22 54.1 58.8
vertex 22.1 54 62.6
vertex 24.7 54 62.6
endloop
endfacet
facet normal 1 0 0
outer loop
vertex 17.5 -14.2 56.9
vertex 17.4 30.2 51.1
vertex 17.4 30.2 61.4
endloop
endfacet
facet normal 0.9 0 -0.5
outer loop
vertex 17.7 -14 52.1
vertex 17.7 -32.3 52.1
vertex 17.2 -34.2 51.1
endloop
endfacet
facet normal 1 0.3 0
outer loop
vertex -1 20.7 66.5
vertex -1 20.8 60.8
vertex -1.9 24.2 66.7
endloop
endfacet
facet normal -0.8 -0.6 -0.2
outer loop
vertex 16 59.1 54.1
vertex 19.7 55.3 51.1
vertex 18.9 55.2 54.1
endloop
endfacet
facet normal 0.7 0.6 0.2
outer loop
vertex 24.7 54 62.6
vertex 17.4 62.7 62.6
vertex 24.1 54.3 63.7
endloop
endfacet
facet normal 0.7 0.6 0.3
outer loop
vertex 24.1 54.3 63.7
vertex 17.4 62.7 62.6
vertex 17.2 62.1 64.2
endloop
endfacet
facet normal 0.4 0.3 0.9
outer loop
vertex 24.1 54.3 63.7
vertex 17.2 62.1 64.2
vertex 22 55.1 64.4
endloop
endfacet
facet normal -0.3 -0.9 -0.3
outer loop
vertex 4.1 31.4 64
vertex 5.6 30.4 66
vertex -1 32.4 66.1
endloop
endfacet
facet normal -0.5 0.3 0.8
outer loop
vertex -21.9 55.2 64.4
vertex -17.2 62.1 64.2
vertex -24.3 54.2 63.5
endloop
endfacet
facet normal -0.7 0.6 0.3
outer loop
vertex -24.3 54.2 63.5
vertex -17.2 62.1 64.2
vertex -17.5 62.6 62.6
endloop
endfacet
facet normal -0.8 0.6 0.2
outer loop
vertex -24.3 54.2 63.5
vertex -17.5 62.6 62.6
vertex -24.7 54 62.6
endloop
endfacet
facet normal 1 0 -0.1
outer loop
vertex -15.7 54 62.7
vertex -15.5 -34.2 57.8
vertex -16 -34.2 54.1
endloop
endfacet
facet normal 0.7 -0.7 -0.1
outer loop
vertex -18.1 55.8 62.7
vertex -19.2 55.5 54.1
vertex -15.5 59.5 54.1
endloop
endfacet
facet normal -0.6 -0.2 0.7
outer loop
vertex -16.6 34.3 63.5
vertex -23 53.9 64.5
vertex -17.4 30.2 61.4
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 22.8 -32.2 56.9
vertex 22.8 -14.2 56.9
vertex 22.7 -18 56.9
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 22 -27.5 56.9
vertex 22.2 -30.9 56.9
vertex 22.7 -18 56.9
endloop
endfacet
facet normal -0.4 -0.9 0.2
outer loop
vertex -3 19.7 63.4
vertex 0.7 18.6 65.3
vertex -3.8 20.4 65.4
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex 22.1 54 62.6
vertex 23.6 54 62.8
vertex 19.4 54 62.8
endloop
endfacet
facet normal 0.8 0.6 0
outer loop
vertex 16.7 60.1 51.1
vertex 16.6 60.8 62.6
vertex 22 54.1 58.8
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex -2.1 26.5 65.8
vertex -9.7 22.6 65.5
vertex -7.3 28.9 65.9
endloop
endfacet
facet normal -1 -0.1 -0.2
outer loop
vertex 22.8 -28.9 54.1
vertex 22.2 -30.9 56.9
vertex 22 -27.5 56.9
endloop
endfacet
facet normal -0.8 0.6 0
outer loop
vertex -16.6 60.8 62.6
vertex -22.1 54 51.1
vertex -22.1 54 62.6
endloop
endfacet
facet normal 0.4 -0.9 -0.3
outer loop
vertex 19 -29.1 52.1
vertex 20.9 -28.3 52.1
vertex 21.9 -28.2 53.1
endloop
endfacet
facet normal -1 -0.2 0
outer loop
vertex -17.3 -34.2 51.1
vertex -17.1 -34.2 59.5
vertex -17.6 -31.9 54
endloop
endfacet
facet normal -1 0 0
outer loop
vertex -17.6 -14.5 54
vertex -17.4 30.1 51.1
vertex -17.7 -14.1 52.1
endloop
endfacet
facet normal 0.8 -0.6 -0.1
outer loop
vertex -19.2 55.5 54.1
vertex -20 55 51.1
vertex -16 60.5 51.1
endloop
endfacet
facet normal -0.8 -0.4 0.4
outer loop
vertex -18.5 -15.5 54.1
vertex -19.3 -15 53.1
vertex -17.9 -18.1 53.1
endloop
endfacet
facet normal 0.5 0.5 0.7
outer loop
vertex 8.1 31.5 66.9
vertex 10.8 30.4 65.5
vertex 6.4 34.4 65.9
endloop
endfacet
facet normal 0.9 0.2 0.2
outer loop
vertex 4 21.1 65.5
vertex 4.2 22.2 63.5
vertex 2.9 25.6 65.7
endloop
endfacet
facet normal 0.1 -0.8 0.6
outer loop
vertex -23.6 54.1 63.2
vertex -21.9 55.2 64.4
vertex -24.3 54.2 63.5
endloop
endfacet
facet normal -0.4 0.9 0.2
outer loop
vertex -20.8 -19.6 54.1
vertex -17.9 -18.1 53.1
vertex -21.3 -19.5 53.1
endloop
endfacet
facet normal -0.9 0.4 0.2
outer loop
vertex 4.9 34.8 68.7
vertex 4.1 33.9 67
vertex 4.5 33.6 69.5
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex 22.8 -32.6 52.1
vertex 21 -30.2 52.1
vertex 20.9 -28.3 52.1
endloop
endfacet
facet normal 0.1 0 1
outer loop
vertex -15.5 56 62.6
vertex -18.1 55.8 62.7
vertex -15.7 54 62.7
endloop
endfacet
facet normal 0.5 -0.9 0.2
outer loop
vertex -8.6 27.7 63.8
vertex -1 32.4 66.1
vertex -7.3 28.9 65.9
endloop
endfacet
facet normal -0.1 0.1 -1
outer loop
vertex 17.5 54.2 54.1
vertex 15.8 53.9 54.2
vertex 18.9 55.2 54.1
endloop
endfacet
facet normal -0.6 -0.8 0.1
outer loop
vertex 0.2 25.3 66.8
vertex -0.9 25.1 61.1
vertex 2.2 22.9 61
endloop
endfacet
facet normal 0.3 -0.1 0.9
outer loop
vertex 17.5 47.4 51.4
vertex 17 50.3 51.8
vertex 16.5 47.3 51.8
endloop
endfacet
facet normal 0 0.1 1
outer loop
vertex -17.2 62.1 64.2
vertex -21.9 55.2 64.4
vertex -15.6 54 64.7
endloop
endfacet
facet normal -0.7 -0.7 -0.2
outer loop
vertex -17.8 -29.1 54.1
vertex -19.9 -26.7 54.1
vertex -17.8 -28.8 53.1
endloop
endfacet
facet normal -0.6 0.8 -0.2
outer loop
vertex 4.9 14.4 63.1
vertex 3 13.6 65
vertex 8.1 17.2 65.2
endloop
endfacet
facet normal -0.8 -0.6 -0.1
outer loop
vertex 16 59.1 54.1
vertex 18.9 55.2 54.1
vertex 17.4 56 62.8
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 22.8 -14.2 56.9
vertex 17.5 -14.2 56.9
vertex 20.8 -14.8 56.9
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 22.8 -32.2 56.9
vertex 22.2 -30.9 56.9
vertex 18.7 -31.1 56.9
endloop
endfacet
facet normal 0.7 0.7 0.3
outer loop
vertex -3 13.5 63
vertex -8.9 18.8 63.3
vertex -7.7 17 65.2
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex 16.6 60.8 62.6
vertex -16.6 60.8 62.6
vertex 17.4 62.7 62.6
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 17.5 -32.2 56.9
vertex 18.3 -27.5 56.9
vertex 17.8 -16.8 56.9
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 22.8 -14.2 56.9
vertex 20.8 -14.8 56.9
vertex 22.7 -18 56.9
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 18.7 -31.1 56.9
vertex 18.3 -27.5 56.9
vertex 17.5 -32.2 56.9
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex 15.6 54 64.7
vertex 15.6 30.1 63.4
vertex 15.8 31.9 63.5
endloop
endfacet
facet normal -0.1 1 0.3
outer loop
vertex -3 13.5 63
vertex 3 13.6 65
vertex 4.9 14.4 63.1
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 17.5 -14.2 56.9
vertex 17.8 -16.8 56.9
vertex 20.8 -14.8 56.9
endloop
endfacet
facet normal 0.7 0.6 -0.4
outer loop
vertex 19.6 -19.5 54
vertex 17.9 -18 53.1
vertex 17.8 -17.2 54.1
endloop
endfacet
facet normal -0.2 0 -1
outer loop
vertex 16.6 53 54.1
vertex 15.9 50.3 54.2
vertex 15.8 53.9 54.2
endloop
endfacet
facet normal -0.1 0.1 -1
outer loop
vertex 17.5 54.2 54.1
vertex 16.6 53 54.1
vertex 15.8 53.9 54.2
endloop
endfacet
facet normal 0.2 0.9 0.3
outer loop
vertex 2.9 25.6 65.7
vertex 2 26.4 63.8
vertex -2.1 26.5 65.8
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 17.5 -32.2 56.9
vertex 22.8 -32.2 56.9
vertex 18.7 -31.1 56.9
endloop
endfacet
facet normal -0.3 0.3 0.9
outer loop
vertex -22.3 54 50.7
vertex -17.1 62 50.4
vertex -24.4 54 49.9
endloop
endfacet
facet normal -0.6 0.5 0.6
outer loop
vertex -24.4 54 49.9
vertex -17.1 62 50.4
vertex -17.4 62.6 49.6
endloop
endfacet
facet normal -0.8 0.6 0.2
outer loop
vertex -24.4 54 49.9
vertex -17.4 62.6 49.6
vertex -24.8 54 48.6
endloop
endfacet
facet normal -0.9 0.4 0
outer loop
vertex 15.6 52.8 48.9
vertex 15.6 52.8 54.1
vertex 16.5 54.7 54.1
endloop
endfacet
facet normal 0.3 0.3 0.9
outer loop
vertex 17.1 61.9 50.4
vertex 22.3 54 50.7
vertex 24.4 54 49.9
endloop
endfacet
facet normal 0.6 0.5 0.6
outer loop
vertex 17.1 61.9 50.4
vertex 24.4 54 49.9
vertex 17.2 62.7 49.7
endloop
endfacet
facet normal 0.7 0.6 0.3
outer loop
vertex 17.2 62.7 49.7
vertex 24.4 54 49.9
vertex 17.9 62.4 48.6
endloop
endfacet
facet normal 0.8 0.6 0.2
outer loop
vertex 17.9 62.4 48.6
vertex 24.4 54 49.9
vertex 24.8 54 48.6
endloop
endfacet
facet normal -0.9 0.5 0
outer loop
vertex 15.6 52.8 48.9
vertex 16.5 54.7 54.1
vertex 16.6 54.8 48.9
endloop
endfacet
facet normal 0.5 0.9 0
outer loop
vertex -18.1 55.7 54.1
vertex -16.6 54.9 48.9
vertex -18.1 55.7 48.8
endloop
endfacet
facet normal -0.8 -0.6 0
outer loop
vertex -17.5 54.3 54.1
vertex -17.8 54.5 51.1
vertex -16.6 53.1 51.1
endloop
endfacet
facet normal 1 -0.1 0.1
outer loop
vertex -15.7 -16.6 48.7
vertex -16 -17 53.4
vertex -15.9 -17.8 48.7
endloop
endfacet
facet normal 1 0 0
outer loop
vertex -15.5 2.8 49.1
vertex -15.5 2.8 50.6
vertex -15.5 -16.5 50.6
endloop
endfacet
facet normal 0.7 -0.7 0
outer loop
vertex -16 -17 53.4
vertex -15.7 -16.6 48.7
vertex -15.5 -16.5 50.6
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex -16 -17 53.4
vertex -15.5 -16.5 53.4
vertex -15.6 -18.1 53.4
endloop
endfacet
facet normal 0.3 -0.1 -1
outer loop
vertex -18.1 51.9 43.3
vertex -18.3 44.3 43.9
vertex -20.4 54.1 42.4
endloop
endfacet
facet normal 0 -0.1 -1
outer loop
vertex -17.5 57 42.6
vertex 17.6 55.5 42.8
vertex -18.1 51.9 43.3
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex -15.6 58.8 54.1
vertex -15.6 58.8 48.7
vertex 15.6 58.8 48.7
endloop
endfacet
facet normal 1 0 -0.2
outer loop
vertex -15.5 -18.1 50.6
vertex -15.5 -34.2 48.7
vertex -15.9 -17.8 48.7
endloop
endfacet
facet normal 1 0 0
outer loop
vertex -15.5 -16.5 53.4
vertex -15.5 52.7 54.1
vertex -15.5 -34.2 54.1
endloop
endfacet
facet normal -1 0 0
outer loop
vertex 15.5 2.8 49.1
vertex 15.5 -16.5 50.6
vertex 15.5 2.8 50.6
endloop
endfacet
facet normal 0.4 0 -0.9
outer loop
vertex 16.5 -41 46.1
vertex 16.7 -32.8 46.4
vertex 17.5 -41 46.6
endloop
endfacet
facet normal 0 1 0
outer loop
vertex 16.5 47.4 54.1
vertex 15.5 47.4 51.8
vertex 15.5 47.4 54.1
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 15.5 -34.2 48.7
vertex 15.7 -18 48.7
vertex 13.8 -34.2 48.7
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex 15.5 -34.2 50.6
vertex 17.5 -34.2 48.7
vertex 16.5 -34.2 51.1
endloop
endfacet
facet normal 1 -0.2 -0.1
outer loop
vertex 23.3 46.6 46.6
vertex 24.8 53.7 46.6
vertex 24.1 49 51.1
endloop
endfacet
facet normal 1 0 0.1
outer loop
vertex 16.5 -34.2 51.1
vertex 16.5 52.6 51.1
vertex 16.5 47.4 51.8
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 15.5 47.4 54.1
vertex 16.5 -34.2 54.1
vertex 16.5 47.4 54.1
endloop
endfacet
facet normal 0.4 -0.9 0
outer loop
vertex 17.8 54.5 54.1
vertex 19.8 55.3 51.1
vertex 19.8 55.3 54.1
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex -15.5 -34.2 54.1
vertex -16.5 -34.2 54.1
vertex -16.5 -34.2 51.1
endloop
endfacet
facet normal 0.9 -0.4 0
outer loop
vertex 20.3 39 48.6
vertex 23.3 46.6 46.6
vertex 21.8 42.6 48.6
endloop
endfacet
facet normal 1 0 0
outer loop
vertex -15.5 -34.2 50.6
vertex -15.5 -18.1 50.6
vertex -15.6 -18.1 53.4
endloop
endfacet
facet normal -0.1 0 -1
outer loop
vertex 17.6 55.5 42.8
vertex 17.3 58.4 42.9
vertex 20.3 54 42.4
endloop
endfacet
facet normal -0.5 0.8 0
outer loop
vertex 15.5 -18.1 50.6
vertex 15.6 -18.1 53.4
vertex 15.7 -18 48.7
endloop
endfacet
facet normal -0.9 -0.4 0.1
outer loop
vertex -18.7 34.9 48.6
vertex -24.2 49.5 51.1
vertex -23.3 46.5 48.6
endloop
endfacet
facet normal 0 1 0
outer loop
vertex 22.1 54 51.1
vertex 24.7 54 51.1
vertex 22.3 54 50.7
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 17.4 -39.9 48.6
vertex 17.5 -34.2 48.7
vertex 15.5 -34.2 48.7
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 15.6 52.8 48.9
vertex 15.6 58.8 48.7
vertex -15.6 52.9 48.9
endloop
endfacet
facet normal 0 1 0
outer loop
vertex 24.4 54 49.9
vertex 22.3 54 50.7
vertex 24.7 54 51.1
endloop
endfacet
facet normal 0.1 -0.1 -1
outer loop
vertex 16.2 34.9 44.8
vertex 17.2 35.8 44.9
vertex 15.8 22.5 45.8
endloop
endfacet
facet normal 0.2 0.1 1
outer loop
vertex 22.3 54 50.7
vertex 17.1 61.9 50.4
vertex 16.5 60.9 50.6
endloop
endfacet
facet normal -0.9 -0.2 -0.5
outer loop
vertex -18.5 35.8 45.8
vertex -16.8 29.1 45.6
vertex -18.8 35.3 46.6
endloop
endfacet
facet normal -1 -0.1 0
outer loop
vertex -24.4 51.1 46.6
vertex -24.2 49.5 51.1
vertex -24.8 54 48.6
endloop
endfacet
facet normal -0.8 -0.7 0
outer loop
vertex 16 -17 48.7
vertex 16 -17 53.4
vertex 15.5 -16.5 50.6
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex 17.4 -39.9 48.6
vertex 16 -41 48.6
vertex 17.5 -41 48.6
endloop
endfacet
facet normal 1 0 0
outer loop
vertex 17.5 27.6 47.5
vertex 17.5 29.4 46.5
vertex 17.6 30.1 48.6
endloop
endfacet
facet normal 0.9 -0.3 0
outer loop
vertex 24.1 49 51.1
vertex 22.2 43.7 48.6
vertex 23.4 46.8 48.6
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -22.1 54 51.1
vertex -24.7 54 51.1
vertex -24.2 49.5 51.1
endloop
endfacet
facet normal -1 -0.1 0
outer loop
vertex -24.4 51.1 46.6
vertex -24.8 54 48.6
vertex -24.7 54 46.6
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -17.5 52 51.1
vertex -16.5 -34.2 51.1
vertex -16.6 53.1 51.1
endloop
endfacet
facet normal -1 0 0
outer loop
vertex 15.6 -18.1 53.4
vertex 15.5 -18.1 50.6
vertex 15.5 -34.2 50.6
endloop
endfacet
facet normal -0.8 -0.7 0
outer loop
vertex 15.5 -16.5 50.6
vertex 15.5 -16.5 48.7
vertex 16 -17 48.7
endloop
endfacet
facet normal 0.5 -0.2 -0.8
outer loop
vertex 21 47 44.2
vertex 18.2 35.8 45.5
vertex 17.2 35.8 44.9
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 17.5 30.1 51.1
vertex 17.5 54.3 51.1
vertex 17.5 -34.2 51.1
endloop
endfacet
facet normal -1 0 0
outer loop
vertex -17.5 29.5 46.5
vertex -17.5 27.7 47.5
vertex -17.6 30.1 48.6
endloop
endfacet
facet normal 0.8 0 -0.6
outer loop
vertex -15.5 -34.2 54.1
vertex -15.6 -18.1 53.4
vertex -15.5 -16.5 53.4
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 16.1 59.8 51.1
vertex 19.8 55.3 51.1
vertex 16.6 60.8 51.1
endloop
endfacet
facet normal 1 0 0
outer loop
vertex -15.5 -16.5 53.4
vertex -15.5 2.8 50.6
vertex -15.5 52.7 54.1
endloop
endfacet
facet normal 1 -0.2 0
outer loop
vertex 17.5 29.4 46.5
vertex 18.4 33.8 48.6
vertex 17.6 30.1 48.6
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex 15.5 -34.2 50.6
vertex 15.5 -34.2 48.7
vertex 17.5 -34.2 48.7
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -15.5 -34.2 54.1
vertex -15.5 52.7 54.1
vertex -16.6 52.7 54.1
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -15.6 58.8 48.7
vertex -16.6 54.9 48.9
vertex -15.6 52.9 48.9
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 16.5 47.4 51.8
vertex 16.5 50.4 51.8
vertex 15.5 50.4 51.8
endloop
endfacet
facet normal 0.6 0.5 -0.7
outer loop
vertex 23.7 54.1 45.9
vertex 20 59.7 46.5
vertex 24.8 53.7 46.6
endloop
endfacet
facet normal -0.6 -0.1 -0.8
outer loop
vertex -16.8 29.1 45.6
vertex -16.4 34.9 44.9
vertex -16.1 15.8 46.1
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 17.5 54.3 51.1
vertex 17.5 30.1 51.1
vertex 18.5 34.4 51.1
endloop
endfacet
facet normal 0 0.7 -0.7
outer loop
vertex -16.4 62.8 46.6
vertex 16.7 62.8 46.6
vertex -16.2 60.9 44.7
endloop
endfacet
facet normal 0.8 0.6 0
outer loop
vertex 20 59.7 46.5
vertex 24.8 54 48.6
vertex 24.8 53.7 46.6
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 22.2 43.7 48.6
vertex 21.3 41.5 48.6
vertex 21.8 42.6 48.6
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 20.3 39 48.6
vertex 19.7 37.6 48.6
vertex 19.5 37.1 48.6
endloop
endfacet
facet normal 0 1 0
outer loop
vertex -22.3 54 50.7
vertex -24.4 54 49.9
vertex -24.7 54 51.1
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 17.4 -39.9 48.6
vertex 15.5 -34.2 48.7
vertex 13.8 -34.2 48.7
endloop
endfacet
facet normal -0.9 -0.5 0
outer loop
vertex -16.6 52.7 54.1
vertex -17.5 54.3 54.1
vertex -16.6 53.1 51.1
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -17.8 54.5 51.1
vertex -19.8 55.3 51.1
vertex -22.1 54 51.1
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex 15.5 -16.5 53.4
vertex 16 -17 53.4
vertex 15.6 -18.1 53.4
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -15.9 -17.8 48.7
vertex -15.5 -34.2 48.7
vertex -13.8 -34.2 48.7
endloop
endfacet
facet normal 1 0 0
outer loop
vertex -15.5 -34.2 54.1
vertex -15.5 -34.2 50.6
vertex -15.6 -18.1 53.4
endloop
endfacet
facet normal -0.8 0 -0.6
outer loop
vertex -17.5 29.5 46.5
vertex -16.8 29.1 45.6
vertex -17 22.3 46.1
endloop
endfacet
facet normal 0.9 -0.4 0
outer loop
vertex 24.1 49 51.1
vertex 18.5 34.4 51.1
vertex 21.8 42.6 48.6
endloop
endfacet
facet normal 0.5 0.8 0
outer loop
vertex -18.1 55.7 54.1
vertex -16.5 54.7 54.1
vertex -16.6 54.9 48.9
endloop
endfacet
facet normal 0 0.7 -0.7
outer loop
vertex 16.3 59.4 43.2
vertex -16.5 59.5 43.3
vertex 16.7 62.8 46.6
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 15.5 47.4 54.1
vertex 15.5 -34.2 54.1
vertex 16.5 -34.2 54.1
endloop
endfacet
facet normal 0.3 0.3 -0.9
outer loop
vertex 20.3 54 42.4
vertex 17.3 58.4 42.9
vertex 21.2 54 42.6
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 18.1 55.7 54.1
vertex 19.8 55.3 54.1
vertex 16.1 59.8 54.1
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -13.8 2.8 49.6
vertex -13.8 -34.2 48.7
vertex 13.8 2.8 49.6
endloop
endfacet
facet normal -1 0.1 0
outer loop
vertex -17.5 -41 46.6
vertex -17.5 -41 48.6
vertex -17.4 -39.9 48.6
endloop
endfacet
facet normal 1 -0.2 0.2
outer loop
vertex 16.6 53 54.1
vertex 16 50.4 54.1
vertex 16.5 50.4 51.8
endloop
endfacet
facet normal -0.4 -0.9 0
outer loop
vertex -19.8 55.3 54.1
vertex -19.8 55.3 51.1
vertex -17.8 54.5 51.1
endloop
endfacet
facet normal -0.8 0.6 0.1
outer loop
vertex -16.6 60.8 50.6
vertex -22.1 54 51.1
vertex -16.6 60.8 51.1
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 24.1 49 51.1
vertex 22.1 54 51.1
vertex 17.5 54.3 51.1
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 15.5 -16.5 48.7
vertex 13.8 2.8 48.7
vertex 13.8 -34.2 48.7
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -17.4 -39.9 48.6
vertex -16 -41 48.6
vertex -13.8 -34.2 48.7
endloop
endfacet
facet normal -0.4 0 -0.9
outer loop
vertex -16.7 -41 46.2
vertex -17.5 -41 46.6
vertex -17.5 -22.7 46.6
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -13.8 -34.2 48.7
vertex 13.8 -34.2 48.7
vertex 13.8 2.8 49.6
endloop
endfacet
facet normal -1 -0.2 0
outer loop
vertex -17.6 30.1 48.6
vertex -17.6 30.1 51.1
vertex -18.7 34.9 48.6
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex -0.3 20.4 46.5
vertex 4.3 -14 47.4
vertex -16.1 15.8 46.1
endloop
endfacet
facet normal -0.8 -0.1 -0.6
outer loop
vertex -22.5 47.7 45.3
vertex -23.8 54.1 45.9
vertex -21.3 54.1 42.9
endloop
endfacet
facet normal -1 0 0
outer loop
vertex -16.6 52.7 54.1
vertex -16.6 53.1 51.1
vertex -16.5 -34.2 51.1
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 17.8 54.5 54.1
vertex 16.5 54.7 54.1
vertex 16.6 53 54.1
endloop
endfacet
facet normal -0.6 0 -0.8
outer loop
vertex -17.5 29.5 46.5
vertex -17 22.3 46.1
vertex -17.4 7.3 46.6
endloop
endfacet
facet normal 0 -0.1 -1
outer loop
vertex 11.6 38.3 44.7
vertex 17.6 55.5 42.8
vertex 18 52.3 43.2
endloop
endfacet
facet normal 0 -0.1 -1
outer loop
vertex 17.6 55.5 42.8
vertex 11.6 38.3 44.7
vertex -18.1 51.9 43.3
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex -17.5 30.1 51.1
vertex -17.6 30.1 51.1
vertex -17.6 30.1 48.6
endloop
endfacet
facet normal -0.8 -0.2 -0.6
outer loop
vertex -17.5 29.5 46.5
vertex -18.8 35.3 46.6
vertex -16.8 29.1 45.6
endloop
endfacet
facet normal 0 -0.1 -1
outer loop
vertex 11.6 38.3 44.7
vertex 15.8 22.5 45.8
vertex -0.3 20.4 46.5
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex -15.5 -34.2 50.6
vertex -15.5 -34.2 54.1
vertex -16.5 -34.2 51.1
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 15.7 -18 48.7
vertex 16 -17 48.7
vertex 15.5 -16.5 48.7
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex 16.5 -41 46.1
vertex 17.5 -41 46.6
vertex 17.5 -41 48.6
endloop
endfacet
facet normal 0.2 -0.1 -1
outer loop
vertex -17.5 57 42.6
vertex -18.1 51.9 43.3
vertex -20.4 54.1 42.4
endloop
endfacet
facet normal 1 -0.2 0
outer loop
vertex 18.4 33.8 48.6
vertex 17.5 29.4 46.5
vertex 18.4 34.1 46.4
endloop
endfacet
facet normal -1 0 0
outer loop
vertex -17.5 -34.2 51.1
vertex -17.5 30.1 51.1
vertex -17.4 7.3 46.6
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -16.6 60.8 51.1
vertex -22.1 54 51.1
vertex -19.8 55.3 51.1
endloop
endfacet
facet normal -0.2 0.1 1
outer loop
vertex -17.1 62 50.4
vertex -22.3 54 50.7
vertex -16.6 60.8 50.6
endloop
endfacet
facet normal -0.4 -0.1 -0.9
outer loop
vertex -20.9 52 42.8
vertex -21.3 54.1 42.9
vertex -20.4 54.1 42.4
endloop
endfacet
facet normal -1 0 0
outer loop
vertex 15.5 2.8 49.1
vertex 15.5 -16.5 48.7
vertex 15.5 -16.5 50.6
endloop
endfacet
facet normal -0.3 -0.2 -0.9
outer loop
vertex -16.4 34.9 44.9
vertex -17.9 36.6 45
vertex -18.3 44.3 43.9
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex -17.5 -34.2 48.7
vertex -15.5 -34.2 50.6
vertex -16.5 -34.2 51.1
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -15.7 -16.6 48.7
vertex -15.9 -17.8 48.7
vertex -13.8 -34.2 48.7
endloop
endfacet
facet normal 0.9 -0.3 0
outer loop
vertex 22.2 43.7 48.6
vertex 23.3 46.6 46.6
vertex 23.4 46.8 48.6
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex -13.1 23.4 46
vertex -0.3 20.4 46.5
vertex -16.1 15.8 46.1
endloop
endfacet
facet normal 0.9 -0.4 0
outer loop
vertex 23.3 46.6 46.6
vertex 24.1 49 51.1
vertex 23.4 46.8 48.6
endloop
endfacet
facet normal 0.7 -0.2 -0.7
outer loop
vertex 23.3 46.6 46.6
vertex 18.2 35.8 45.5
vertex 21 47 44.2
endloop
endfacet
facet normal -0.8 0 -0.6
outer loop
vertex 15.5 -16.5 53.4
vertex 15.6 -18.1 53.4
vertex 15.5 -34.2 54.1
endloop
endfacet
facet normal 1 0 0
outer loop
vertex 16.5 52.6 51.1
vertex 16.6 53 54.1
vertex 16.5 50.4 51.8
endloop
endfacet
facet normal -0.3 0.7 -0.6
outer loop
vertex -16.4 62.8 46.6
vertex -17.4 62.2 46.3
vertex -17.8 62.3 46.6
endloop
endfacet
facet normal 0 1 0
outer loop
vertex 24.7 54 51.1
vertex 24.8 54 48.6
vertex 24.4 54 49.9
endloop
endfacet
facet normal -0.6 -0.1 -0.8
outer loop
vertex -23.8 54.1 45.9
vertex -24.4 51.1 46.6
vertex -24.7 54 46.6
endloop
endfacet
facet normal -0.5 0.4 -0.7
outer loop
vertex -19.1 60.8 46.5
vertex -23.8 54.1 45.9
vertex -24.7 54 46.6
endloop
endfacet
facet normal -0.8 0.6 0
outer loop
vertex -17.8 62.3 46.6
vertex -19.1 60.8 46.5
vertex -24.8 54 48.6
endloop
endfacet
facet normal -0.4 0.4 -0.8
outer loop
vertex -19.1 60.8 46.5
vertex -17.8 62.3 46.6
vertex -17.4 62.2 46.3
endloop
endfacet
facet normal -0.2 0.7 -0.7
outer loop
vertex -17.4 62.2 46.3
vertex -16.4 62.8 46.6
vertex -16.6 62.1 45.9
endloop
endfacet
facet normal -0.4 0.4 -0.9
outer loop
vertex -17.4 62.2 46.3
vertex -16.6 62.1 45.9
vertex -19.1 60.8 46.5
endloop
endfacet
facet normal -0.5 0.7 -0.6
outer loop
vertex -19.1 60.8 46.5
vertex -16.6 62.1 45.9
vertex -17.6 60.6 44.9
endloop
endfacet
facet normal 0.8 0.6 0
outer loop
vertex 20 59.7 46.5
vertex 18 62.1 46.6
vertex 17.9 62.4 48.6
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex 16 -41 48.6
vertex -16 -41 48.6
vertex 16.5 -41 46.1
endloop
endfacet
facet normal -0.7 -0.2 -0.7
outer loop
vertex -22.5 47.7 45.3
vertex -23.4 46.9 46.6
vertex -24.4 51.1 46.6
endloop
endfacet
facet normal 0.5 0.5 -0.7
outer loop
vertex 17.4 59.5 43.7
vertex 21.2 54 42.6
vertex 17.3 58.4 42.9
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex -17.5 -41 48.6
vertex -17.5 -41 46.6
vertex -16.7 -41 46.2
endloop
endfacet
facet normal 0.6 0.5 -0.6
outer loop
vertex 17.6 60.7 44.8
vertex 20 59.7 46.5
vertex 17.4 59.5 43.7
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -15.5 -34.2 48.7
vertex -17.4 -39.9 48.6
vertex -13.8 -34.2 48.7
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -17.5 52 51.1
vertex -17.8 54.5 51.1
vertex -22.1 54 51.1
endloop
endfacet
facet normal 1 0 0
outer loop
vertex -15.5 -18.1 50.6
vertex -15.5 -34.2 50.6
vertex -15.5 -34.2 48.7
endloop
endfacet
facet normal -0.4 0.4 -0.8
outer loop
vertex -21.3 54.1 42.9
vertex -17.3 58.9 43.2
vertex -20.4 54.1 42.4
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -18.7 34.8 51.1
vertex -17.5 30.1 51.1
vertex -17.5 52 51.1
endloop
endfacet
facet normal 0 -0.1 -1
outer loop
vertex 11.6 38.3 44.7
vertex -0.3 20.4 46.5
vertex -18.1 51.9 43.3
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 15.6 52.8 48.9
vertex 16.6 54.8 48.9
vertex 15.6 58.8 48.7
endloop
endfacet
facet normal -0.8 0.6 0
outer loop
vertex -16.1 59.8 54.1
vertex -16.1 59.8 51.1
vertex -19.8 55.3 51.1
endloop
endfacet
facet normal -0.3 0.5 -0.8
outer loop
vertex -17.3 58.9 43.2
vertex -16.5 59.5 43.3
vertex -16.5 58.3 42.5
endloop
endfacet
facet normal -0.5 0.3 -0.8
outer loop
vertex -17.3 58.9 43.2
vertex -16.5 58.3 42.5
vertex -17.5 57 42.6
endloop
endfacet
facet normal -0.2 0.3 -0.9
outer loop
vertex -17.3 58.9 43.2
vertex -17.5 57 42.6
vertex -20.4 54.1 42.4
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 16.5 -34.2 51.1
vertex 17.5 -34.2 51.1
vertex 17.5 54.3 51.1
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex 17.5 -34.2 48.7
vertex 17.5 -34.2 51.1
vertex 16.5 -34.2 51.1
endloop
endfacet
facet normal -1 0 0
outer loop
vertex 15.6 -18.1 53.4
vertex 15.5 -34.2 50.6
vertex 15.5 -34.2 54.1
endloop
endfacet
facet normal 0.2 0 1
outer loop
vertex 13.8 2.8 49.6
vertex 15.5 2.8 49.1
vertex 15.6 52.8 48.9
endloop
endfacet
facet normal -1 0 0
outer loop
vertex -17.4 7.3 46.6
vertex -17.5 -22.7 46.6
vertex -17.5 -34.2 51.1
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex -16 -41 48.6
vertex -17.5 -41 48.6
vertex -16.7 -41 46.2
endloop
endfacet
facet normal 0 -0.1 -1
outer loop
vertex -16.4 34.9 44.9
vertex -18.1 51.9 43.3
vertex -13.1 23.4 46
endloop
endfacet
facet normal 0.9 -0.4 0
outer loop
vertex 18.4 34.1 46.4
vertex 23.3 46.6 46.6
vertex 19.7 37.6 48.6
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 15.6 52.8 54.1
vertex 16 50.4 54.1
vertex 16.6 53 54.1
endloop
endfacet
facet normal -1 0 0
outer loop
vertex 15.5 47.4 54.1
vertex 15.5 47.4 51.8
vertex 15.5 2.8 50.6
endloop
endfacet
facet normal 0.2 0 -1
outer loop
vertex 17.5 -41 46.6
vertex 16.7 -32.8 46.4
vertex 17.5 -8 46.7
endloop
endfacet
facet normal -1 0 0
outer loop
vertex 15.5 47.4 51.8
vertex 15.5 50.4 51.8
vertex 15.6 52.8 48.9
endloop
endfacet
facet normal 0.3 0.7 -0.7
outer loop
vertex 16.3 59.4 43.2
vertex 16.7 62.8 46.6
vertex 17.4 59.5 43.7
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex -16.7 -41 46.2
vertex -17.5 -22.7 46.6
vertex 4.3 -14 47.4
endloop
endfacet
facet normal 0 1 0
outer loop
vertex 16.1 59.8 54.1
vertex 16.1 59.8 51.1
vertex -16.1 59.8 51.1
endloop
endfacet
facet normal 0.8 -0.2 -0.5
outer loop
vertex 16.7 27.2 45.8
vertex 18.2 35.8 45.5
vertex 18.4 34.1 46.4
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 16.5 52.6 51.1
vertex 16.5 -34.2 51.1
vertex 17.5 54.3 51.1
endloop
endfacet
facet normal -0.9 -0.4 0
outer loop
vertex -23.3 46.5 48.6
vertex -23.4 46.9 46.6
vertex -18.7 34.9 48.6
endloop
endfacet
facet normal -0.2 -0.1 -1
outer loop
vertex -16.4 34.9 44.9
vertex -16.8 29.1 45.6
vertex -17.9 36.6 45
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 18.1 55.7 54.1
vertex 16.5 54.7 54.1
vertex 17.8 54.5 54.1
endloop
endfacet
facet normal 0.8 -0.6 0
outer loop
vertex 17.8 54.5 54.1
vertex 16.6 53 54.1
vertex 17.5 54.3 51.1
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex 16.6 8.3 46.4
vertex 4.3 -14 47.4
vertex -0.3 20.4 46.5
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex -17.5 -34.2 51.1
vertex -17.5 -34.2 48.7
vertex -16.5 -34.2 51.1
endloop
endfacet
facet normal 0.9 -0.4 0
outer loop
vertex 22.2 43.7 48.6
vertex 21.8 42.6 48.6
vertex 23.3 46.6 46.6
endloop
endfacet
facet normal 0.3 0.7 -0.7
outer loop
vertex 16.7 62.8 46.6
vertex 18 62.1 46.6
vertex 17.6 60.7 44.8
endloop
endfacet
facet normal 0.6 0.5 -0.6
outer loop
vertex 17.6 60.7 44.8
vertex 18 62.1 46.6
vertex 20 59.7 46.5
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -15.5 -34.2 48.7
vertex -17.5 -34.2 48.7
vertex -17.4 -39.9 48.6
endloop
endfacet
facet normal 0 0.2 1
outer loop
vertex 17.1 61.9 50.4
vertex -17.1 62 50.4
vertex -16.6 60.8 50.6
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex 13.8 2.8 49.6
vertex 13.8 2.8 48.7
vertex 15.5 2.8 49.1
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex 15.5 -34.2 54.1
vertex 15.5 -34.2 50.6
vertex 16.5 -34.2 51.1
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 15.7 -18 48.7
vertex 15.5 -16.5 48.7
vertex 13.8 -34.2 48.7
endloop
endfacet
facet normal 0 0.5 -0.9
outer loop
vertex -16.5 59.5 43.3
vertex 16.3 59.4 43.2
vertex 16.4 58.1 42.5
endloop
endfacet
facet normal 0.5 0 -0.8
outer loop
vertex 23.7 54.1 45.9
vertex 24.8 53.7 46.6
vertex 23.3 51.3 45.5
endloop
endfacet
facet normal 0.9 -0.4 -0.1
outer loop
vertex 18.5 34.4 51.1
vertex 20.3 39 48.6
vertex 21.8 42.6 48.6
endloop
endfacet
facet normal -0.8 -0.3 -0.5
outer loop
vertex -18.8 35.3 46.6
vertex -23.4 46.9 46.6
vertex -18.5 35.8 45.8
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -24.2 49.5 51.1
vertex -18.7 34.8 51.1
vertex -17.5 52 51.1
endloop
endfacet
facet normal 0.8 -0.7 0
outer loop
vertex -15.5 -16.5 50.6
vertex -15.5 -16.5 53.4
vertex -16 -17 53.4
endloop
endfacet
facet normal -0.7 -0.2 -0.7
outer loop
vertex -16.8 29.1 45.6
vertex -18.5 35.8 45.8
vertex -17.9 36.6 45
endloop
endfacet
facet normal 1 -0.2 0
outer loop
vertex 17.6 30.1 48.6
vertex 18.4 33.8 48.6
vertex 18.5 34.4 51.1
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 18.5 34.4 51.1
vertex 24.1 49 51.1
vertex 17.5 54.3 51.1
endloop
endfacet
facet normal 0 -0.1 -1
outer loop
vertex -0.3 20.4 46.5
vertex -13.1 23.4 46
vertex -18.1 51.9 43.3
endloop
endfacet
facet normal 0.9 -0.2 -0.4
outer loop
vertex 17.5 29.4 46.5
vertex 16.7 27.2 45.8
vertex 18.4 34.1 46.4
endloop
endfacet
facet normal 1 0 0
outer loop
vertex 16.5 47.4 54.1
vertex 16.5 -34.2 54.1
vertex 16.5 47.4 51.8
endloop
endfacet
facet normal 0 0.7 -0.7
outer loop
vertex 16.7 62.8 46.6
vertex -16.5 59.5 43.3
vertex -16.2 60.9 44.7
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex -0.3 20.4 46.5
vertex 15.8 22.5 45.8
vertex 16.6 8.3 46.4
endloop
endfacet
facet normal 0.7 0 -0.7
outer loop
vertex 16.7 27.2 45.8
vertex 17.5 29.4 46.5
vertex 17.5 -8 46.7
endloop
endfacet
facet normal 0.7 -0.3 -0.7
outer loop
vertex 23.3 46.6 46.6
vertex 18.4 34.1 46.4
vertex 18.2 35.8 45.5
endloop
endfacet
facet normal 0 -0.1 -1
outer loop
vertex -16.5 58.3 42.5
vertex 16.4 58.1 42.5
vertex -17.5 57 42.6
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex -17.5 -34.2 48.7
vertex -15.5 -34.2 48.7
vertex -15.5 -34.2 50.6
endloop
endfacet
facet normal 0.9 0.4 0
outer loop
vertex -16.5 54.7 54.1
vertex -15.5 52.7 54.1
vertex -15.6 52.9 48.9
endloop
endfacet
facet normal 0.7 -0.1 -0.7
outer loop
vertex 24.8 53.7 46.6
vertex 23.3 46.6 46.6
vertex 23.3 51.3 45.5
endloop
endfacet
facet normal -1 0 -0.1
outer loop
vertex 15.5 -18.1 50.6
vertex 15.7 -18 48.7
vertex 15.5 -34.2 48.7
endloop
endfacet
facet normal -0.8 0.6 0
outer loop
vertex -16.1 59.8 54.1
vertex -19.8 55.3 51.1
vertex -19.8 55.3 54.1
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -15.6 58.8 54.1
vertex 15.6 58.8 54.1
vertex 16.1 59.8 54.1
endloop
endfacet
facet normal -1 0 0
outer loop
vertex -17.5 27.7 47.5
vertex -17.4 7.3 46.6
vertex -17.5 30.1 51.1
endloop
endfacet
facet normal -1 0 0
outer loop
vertex -17.5 -34.2 48.7
vertex -17.5 -34.2 51.1
vertex -17.5 -22.7 46.6
endloop
endfacet
facet normal -1 0 0.1
outer loop
vertex -17.5 29.5 46.5
vertex -17.4 7.3 46.6
vertex -17.5 27.7 47.5
endloop
endfacet
facet normal 0.3 0.6 -0.8
outer loop
vertex 17.3 58.4 42.9
vertex 16.3 59.4 43.2
vertex 17.4 59.5 43.7
endloop
endfacet
facet normal 0 0.5 -0.8
outer loop
vertex 16.4 58.1 42.5
vertex -16.5 58.3 42.5
vertex -16.5 59.5 43.3
endloop
endfacet
facet normal 0.9 -0.3 0
outer loop
vertex 19.7 37.6 48.6
vertex 18.5 34.4 51.1
vertex 18.4 33.8 48.6
endloop
endfacet
facet normal 1 0 0
outer loop
vertex 16.5 -34.2 54.1
vertex 16.5 -34.2 51.1
vertex 16.5 47.4 51.8
endloop
endfacet
facet normal -0.4 -0.1 -0.9
outer loop
vertex -16.8 29.1 45.6
vertex -16.1 15.8 46.1
vertex -17 22.3 46.1
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -16.6 60.8 51.1
vertex -16.1 59.8 51.1
vertex 16.1 59.8 51.1
endloop
endfacet
facet normal 1 0 0
outer loop
vertex 17.5 -41 46.6
vertex 17.5 -8 46.7
vertex 17.5 -34.2 48.7
endloop
endfacet
facet normal 0.9 -0.4 0
outer loop
vertex 23.3 46.6 46.6
vertex 20.3 39 48.6
vertex 19.7 37.6 48.6
endloop
endfacet
facet normal 0.9 0.4 0
outer loop
vertex -15.9 -17.8 48.7
vertex -16 -17 53.4
vertex -15.6 -18.1 53.4
endloop
endfacet
facet normal -0.1 -0.1 -1
outer loop
vertex 11.6 38.3 44.7
vertex 18 52.3 43.2
vertex 19.7 47.7 43.4
endloop
endfacet
facet normal 0.5 -0.1 -0.9
outer loop
vertex 16.7 27.2 45.8
vertex 17.2 35.8 44.9
vertex 18.2 35.8 45.5
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex 16.5 -34.2 51.1
vertex 16.5 -34.2 54.1
vertex 15.5 -34.2 54.1
endloop
endfacet
facet normal -1 0 0
outer loop
vertex 15.5 -18.1 50.6
vertex 15.5 -34.2 48.7
vertex 15.5 -34.2 50.6
endloop
endfacet
facet normal -0.9 -0.3 0
outer loop
vertex -24.2 49.5 51.1
vertex -23.4 46.9 46.6
vertex -23.3 46.5 48.6
endloop
endfacet
facet normal 0 1 0
outer loop
vertex -17.4 62.6 49.6
vertex 17.2 62.7 49.7
vertex 16.7 62.8 46.6
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -16.6 60.8 51.1
vertex -19.8 55.3 51.1
vertex -16.1 59.8 51.1
endloop
endfacet
facet normal -0.7 -0.1 -0.7
outer loop
vertex -20.9 52 42.8
vertex -22.5 47.7 45.3
vertex -21.3 54.1 42.9
endloop
endfacet
facet normal 0 -0.1 -1
outer loop
vertex 15.8 22.5 45.8
vertex 11.6 38.3 44.7
vertex 16.2 34.9 44.8
endloop
endfacet
facet normal -1 -0.2 0
outer loop
vertex -24.2 49.5 51.1
vertex -24.4 51.1 46.6
vertex -23.4 46.9 46.6
endloop
endfacet
facet normal -1 0 0
outer loop
vertex -13.8 -34.2 48.7
vertex -13.8 2.8 49.6
vertex -13.8 2.8 48.7
endloop
endfacet
facet normal 0.9 -0.4 0
outer loop
vertex 18.5 34.4 51.1
vertex 19.7 37.6 48.6
vertex 20.3 39 48.6
endloop
endfacet
facet normal -0.7 0.6 0.4
outer loop
vertex -16.6 60.8 50.6
vertex -22.3 54 50.7
vertex -22.1 54 51.1
endloop
endfacet
facet normal 0 1 0
outer loop
vertex -24.4 54 49.9
vertex -24.8 54 48.6
vertex -24.7 54 51.1
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -15.5 52.7 54.1
vertex -16.5 54.7 54.1
vertex -17.5 54.3 54.1
endloop
endfacet
facet normal -1 -0.1 0
outer loop
vertex -24.2 49.5 51.1
vertex -24.7 54 51.1
vertex -24.8 54 48.6
endloop
endfacet
facet normal -0.2 -0.1 -1
outer loop
vertex 19.7 47.7 43.4
vertex 18 52.3 43.2
vertex 20.3 54 42.4
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -18.7 34.8 51.1
vertex -17.6 30.1 51.1
vertex -17.5 30.1 51.1
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 24.1 49 51.1
vertex 24.7 54 51.1
vertex 22.1 54 51.1
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex -17.5 -22.7 46.6
vertex -17.4 7.3 46.6
vertex 4.3 -14 47.4
endloop
endfacet
facet normal 1 0 0
outer loop
vertex -15.5 -16.5 53.4
vertex -15.5 -16.5 50.6
vertex -15.5 2.8 50.6
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -15.6 58.8 48.7
vertex -18.1 55.7 48.8
vertex -16.6 54.9 48.9
endloop
endfacet
facet normal 0 1 0.1
outer loop
vertex -16.6 60.8 50.6
vertex -16.6 60.8 51.1
vertex 16.6 60.8 51.1
endloop
endfacet
facet normal -1 -0.2 0
outer loop
vertex -17.5 29.5 46.5
vertex -18.7 34.9 48.6
vertex -18.8 35.3 46.6
endloop
endfacet
facet normal -0.8 0.6 0
outer loop
vertex -19.1 60.8 46.5
vertex -24.7 54 46.6
vertex -24.8 54 48.6
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 16.6 60.8 51.1
vertex -16.6 60.8 51.1
vertex 16.1 59.8 51.1
endloop
endfacet
facet normal -0.1 -0.2 -1
outer loop
vertex -17.9 36.6 45
vertex -20.9 52 42.8
vertex -18.3 44.3 43.9
endloop
endfacet
facet normal -0.6 0.5 -0.7
outer loop
vertex -23.8 54.1 45.9
vertex -19.1 60.8 46.5
vertex -17.6 60.6 44.9
endloop
endfacet
facet normal 0.2 0 1
outer loop
vertex -13.8 2.8 48.7
vertex -15.5 2.8 49.1
vertex -15.7 -16.6 48.7
endloop
endfacet
facet normal 0.4 0.1 -0.9
outer loop
vertex 17.3 58.4 42.9
vertex 17.6 55.5 42.8
vertex 16.4 58.1 42.5
endloop
endfacet
facet normal 0.2 0.5 -0.8
outer loop
vertex 17.3 58.4 42.9
vertex 16.4 58.1 42.5
vertex 16.3 59.4 43.2
endloop
endfacet
facet normal -0.7 -0.3 -0.7
outer loop
vertex -18.5 35.8 45.8
vertex -23.4 46.9 46.6
vertex -22.5 47.7 45.3
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 16.6 54.8 48.9
vertex 18.1 55.7 48.8
vertex 15.6 58.8 48.7
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -17.5 54.3 54.1
vertex -16.6 52.7 54.1
vertex -15.5 52.7 54.1
endloop
endfacet
facet normal 0.7 0.5 -0.5
outer loop
vertex 20 59.7 46.5
vertex 23.7 54.1 45.9
vertex 21.2 54 42.6
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -16.6 52.7 54.1
vertex -16.5 -34.2 54.1
vertex -15.5 -34.2 54.1
endloop
endfacet
facet normal -1 0.3 0
outer loop
vertex 16 -17 53.4
vertex 16 -17 48.7
vertex 15.7 -18 48.7
endloop
endfacet
facet normal -0.6 0 -0.8
outer loop
vertex -23.8 54.1 45.9
vertex -22.5 47.7 45.3
vertex -24.4 51.1 46.6
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex 17.5 -8 46.7
vertex 4.3 -14 47.4
vertex 16.6 8.3 46.4
endloop
endfacet
facet normal 1 -0.1 0
outer loop
vertex 24.1 49 51.1
vertex 24.8 53.7 46.6
vertex 24.8 54 48.6
endloop
endfacet
facet normal -0.6 0.6 -0.5
outer loop
vertex -17.3 58.9 43.2
vertex -21.3 54.1 42.9
vertex -23.8 54.1 45.9
endloop
endfacet
facet normal -1 0 0
outer loop
vertex -17.5 -22.7 46.6
vertex -17.5 -41 46.6
vertex -17.5 -34.2 48.7
endloop
endfacet
facet normal -1 0 0
outer loop
vertex 15.5 2.8 50.6
vertex 15.5 -16.5 50.6
vertex 15.5 -16.5 53.4
endloop
endfacet
facet normal 0.9 -0.5 0
outer loop
vertex 16.6 53 54.1
vertex 16.5 52.6 51.1
vertex 17.5 54.3 51.1
endloop
endfacet
facet normal 0.9 0.5 0
outer loop
vertex -16.5 54.7 54.1
vertex -15.6 52.9 48.9
vertex -16.6 54.9 48.9
endloop
endfacet
facet normal -0.2 0 -1
outer loop
vertex -17 22.3 46.1
vertex -16.1 15.8 46.1
vertex -17.4 7.3 46.6
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 15.6 58.8 48.7
vertex -15.6 58.8 48.7
vertex -15.6 52.9 48.9
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex 16.7 -32.8 46.4
vertex 16.5 -41 46.1
vertex -16.7 -41 46.2
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -19.8 55.3 54.1
vertex -17.5 54.3 54.1
vertex -18.1 55.7 54.1
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 13.8 2.8 49.6
vertex 15.6 52.8 48.9
vertex -15.6 52.9 48.9
endloop
endfacet
facet normal -0.2 -0.2 -1
outer loop
vertex 17.6 55.5 42.8
vertex 20.3 54 42.4
vertex 18 52.3 43.2
endloop
endfacet
facet normal 0 1 0
outer loop
vertex -24.7 54 51.1
vertex -22.1 54 51.1
vertex -22.3 54 50.7
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex -17.4 7.3 46.6
vertex -16.1 15.8 46.1
vertex 4.3 -14 47.4
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 13.8 -34.2 48.7
vertex 16 -41 48.6
vertex 17.4 -39.9 48.6
endloop
endfacet
facet normal 0 -0.1 -1
outer loop
vertex -17.5 57 42.6
vertex 16.4 58.1 42.5
vertex 17.6 55.5 42.8
endloop
endfacet
facet normal 0.8 0.6 0
outer loop
vertex 17.9 62.4 48.6
vertex 24.8 54 48.6
vertex 20 59.7 46.5
endloop
endfacet
facet normal 0 -0.1 -1
outer loop
vertex 11.6 38.3 44.7
vertex 19.7 47.7 43.4
vertex 16.2 34.9 44.8
endloop
endfacet
facet normal 1 0 0.1
outer loop
vertex 17.4 -39.9 48.6
vertex 17.5 -41 46.6
vertex 17.5 -34.2 48.7
endloop
endfacet
facet normal 0.2 0 -1
outer loop
vertex 16.7 27.2 45.8
vertex 16.6 8.3 46.4
vertex 15.8 22.5 45.8
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 13.8 -34.2 48.7
vertex -13.8 -34.2 48.7
vertex -16 -41 48.6
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -16.6 53.1 51.1
vertex -17.8 54.5 51.1
vertex -17.5 52 51.1
endloop
endfacet
facet normal 0.9 -0.4 0.1
outer loop
vertex 22.2 43.7 48.6
vertex 24.1 49 51.1
vertex 21.8 42.6 48.6
endloop
endfacet
facet normal 0.4 -0.2 -0.9
outer loop
vertex 21 47 44.2
vertex 16.2 34.9 44.8
vertex 19.7 47.7 43.4
endloop
endfacet
facet normal -1 0 0
outer loop
vertex 15.5 50.4 51.8
vertex 15.6 52.8 54.1
vertex 15.6 52.8 48.9
endloop
endfacet
facet normal -1 0 0
outer loop
vertex 15.5 2.8 49.1
vertex 15.5 2.8 50.6
vertex 15.5 47.4 51.8
endloop
endfacet
facet normal 0 1 0
outer loop
vertex 16.5 47.4 54.1
vertex 16.5 47.4 51.8
vertex 15.5 47.4 51.8
endloop
endfacet
facet normal -1 0 0.1
outer loop
vertex -17.5 -41 46.6
vertex -17.4 -39.9 48.6
vertex -17.5 -34.2 48.7
endloop
endfacet
facet normal 0.8 0.6 0
outer loop
vertex 19.8 55.3 54.1
vertex 19.8 55.3 51.1
vertex 16.1 59.8 51.1
endloop
endfacet
facet normal -1 0 0
outer loop
vertex 15.5 -16.5 53.4
vertex 15.5 47.4 54.1
vertex 15.5 2.8 50.6
endloop
endfacet
facet normal 1 0 0.1
outer loop
vertex 16.5 52.6 51.1
vertex 16.5 50.4 51.8
vertex 16.5 47.4 51.8
endloop
endfacet
facet normal -0.2 0 1
outer loop
vertex 15.5 -16.5 48.7
vertex 15.5 2.8 49.1
vertex 13.8 2.8 48.7
endloop
endfacet
facet normal -0.3 0 -1
outer loop
vertex 16.6 8.3 46.4
vertex 16.7 27.2 45.8
vertex 17.5 -8 46.7
endloop
endfacet
facet normal -0.1 -0.2 -1
outer loop
vertex -20.4 54.1 42.4
vertex -18.3 44.3 43.9
vertex -20.9 52 42.8
endloop
endfacet
facet normal 0.8 0 -0.6
outer loop
vertex 21.7 52.2 43.4
vertex 21.2 54 42.6
vertex 23.3 51.3 45.5
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex -13.8 2.8 48.7
vertex -13.8 2.8 49.6
vertex -15.5 2.8 49.1
endloop
endfacet
facet normal 1 0 0
outer loop
vertex -15.5 2.8 50.6
vertex -15.6 52.9 48.9
vertex -15.5 52.7 54.1
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -16.5 54.7 54.1
vertex -18.1 55.7 54.1
vertex -17.5 54.3 54.1
endloop
endfacet
facet normal 0.1 -0.1 -1
outer loop
vertex -16.1 15.8 46.1
vertex -16.4 34.9 44.9
vertex -13.1 23.4 46
endloop
endfacet
facet normal 0.7 0.6 0.4
outer loop
vertex 22.1 54 51.1
vertex 22.3 54 50.7
vertex 16.5 60.9 50.6
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 19.8 55.3 51.1
vertex 17.5 54.3 51.1
vertex 22.1 54 51.1
endloop
endfacet
facet normal -1 -0.2 0
outer loop
vertex -17.5 29.5 46.5
vertex -17.6 30.1 48.6
vertex -18.7 34.9 48.6
endloop
endfacet
facet normal 0.7 0.7 0
outer loop
vertex -15.9 -17.8 48.7
vertex -15.6 -18.1 53.4
vertex -15.5 -18.1 50.6
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex 16 -41 48.6
vertex 16.5 -41 46.1
vertex 17.5 -41 48.6
endloop
endfacet
facet normal 0.1 -0.1 -1
outer loop
vertex -16.4 34.9 44.9
vertex -18.3 44.3 43.9
vertex -18.1 51.9 43.3
endloop
endfacet
facet normal 1 0 0
outer loop
vertex 17.5 -34.2 51.1
vertex 17.5 -34.2 48.7
vertex 17.5 -8 46.7
endloop
endfacet
facet normal -0.8 -0.6 0
outer loop
vertex 15.6 58.8 54.1
vertex 15.6 58.8 48.7
vertex 18.1 55.7 48.8
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 16.5 54.7 54.1
vertex 15.6 52.8 54.1
vertex 16.6 53 54.1
endloop
endfacet
facet normal 1 -0.1 0
outer loop
vertex 24.8 54 48.6
vertex 24.7 54 51.1
vertex 24.1 49 51.1
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -16.1 59.8 54.1
vertex -19.8 55.3 54.1
vertex -18.1 55.7 54.1
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -16 -41 48.6
vertex 16 -41 48.6
vertex 13.8 -34.2 48.7
endloop
endfacet
facet normal -0.1 0 -1
outer loop
vertex 4.3 -14 47.4
vertex 17.5 -8 46.7
vertex 16.7 -32.8 46.4
endloop
endfacet
facet normal -0.2 0 1
outer loop
vertex -15.6 52.9 48.9
vertex -15.5 2.8 49.1
vertex -13.8 2.8 49.6
endloop
endfacet
facet normal 1 0 0
outer loop
vertex 13.8 -34.2 48.7
vertex 13.8 2.8 48.7
vertex 13.8 2.8 49.6
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -24.2 49.5 51.1
vertex -17.5 52 51.1
vertex -22.1 54 51.1
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex -16 -41 48.6
vertex -17.4 -39.9 48.6
vertex -17.5 -41 48.6
endloop
endfacet
facet normal 1 -0.2 0
outer loop
vertex 17.5 30.1 51.1
vertex 17.6 30.1 48.6
vertex 18.5 34.4 51.1
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex -15.6 58.8 54.1
vertex 15.6 58.8 48.7
vertex 15.6 58.8 54.1
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 22.1 54 51.1
vertex 16.6 60.8 51.1
vertex 19.8 55.3 51.1
endloop
endfacet
facet normal 0 1 0.1
outer loop
vertex -16.4 62.8 46.6
vertex -17.4 62.6 49.6
vertex 16.7 62.8 46.6
endloop
endfacet
facet normal 0.3 -0.2 -0.9
outer loop
vertex 20.3 54 42.4
vertex 21.2 54 42.6
vertex 19.7 47.7 43.4
endloop
endfacet
facet normal 0.6 -0.1 -0.8
outer loop
vertex 16.7 27.2 45.8
vertex 15.8 22.5 45.8
vertex 17.2 35.8 44.9
endloop
endfacet
facet normal 1 0 0
outer loop
vertex 17.5 30.1 51.1
vertex 17.5 -34.2 51.1
vertex 17.5 -8 46.7
endloop
endfacet
facet normal 1 -0.1 0
outer loop
vertex 17.5 27.6 47.5
vertex 17.6 30.1 48.6
vertex 17.5 30.1 51.1
endloop
endfacet
facet normal -1 -0.1 0
outer loop
vertex -17.5 30.1 51.1
vertex -17.6 30.1 48.6
vertex -17.5 27.7 47.5
endloop
endfacet
facet normal 0 0.7 -0.7
outer loop
vertex -16.6 62.1 45.9
vertex -16.4 62.8 46.6
vertex -16.2 60.9 44.7
endloop
endfacet
facet normal -0.6 -0.2 -0.8
outer loop
vertex -18.5 35.8 45.8
vertex -22.5 47.7 45.3
vertex -17.9 36.6 45
endloop
endfacet
facet normal -0.8 -0.7 0
outer loop
vertex 16 -17 53.4
vertex 15.5 -16.5 53.4
vertex 15.5 -16.5 50.6
endloop
endfacet
facet normal 0.7 -0.1 -0.7
outer loop
vertex 23.3 46.6 46.6
vertex 21 47 44.2
vertex 23.3 51.3 45.5
endloop
endfacet
facet normal -0.9 -0.4 0
outer loop
vertex -23.4 46.9 46.6
vertex -18.8 35.3 46.6
vertex -18.7 34.9 48.6
endloop
endfacet
facet normal -0.8 0.6 0
outer loop
vertex -17.4 62.6 49.6
vertex -17.8 62.3 46.6
vertex -24.8 54 48.6
endloop
endfacet
facet normal -0.6 -0.2 -0.8
outer loop
vertex -20.9 52 42.8
vertex -17.9 36.6 45
vertex -22.5 47.7 45.3
endloop
endfacet
facet normal -1 0 0
outer loop
vertex 15.5 -34.2 54.1
vertex 15.5 47.4 54.1
vertex 15.5 -16.5 53.4
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex -16 -41 48.6
vertex -16.7 -41 46.2
vertex 16.5 -41 46.1
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -16.1 59.8 54.1
vertex -18.1 55.7 54.1
vertex -15.6 58.8 54.1
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -16.1 59.8 54.1
vertex -15.6 58.8 54.1
vertex 16.1 59.8 54.1
endloop
endfacet
facet normal 1 0 0
outer loop
vertex -15.5 2.8 50.6
vertex -15.5 2.8 49.1
vertex -15.6 52.9 48.9
endloop
endfacet
facet normal 0.7 -0.2 -0.6
outer loop
vertex 23.3 51.3 45.5
vertex 21 47 44.2
vertex 21.7 52.2 43.4
endloop
endfacet
facet normal 0.4 -0.2 -0.9
outer loop
vertex 21 47 44.2
vertex 19.7 47.7 43.4
vertex 21.7 52.2 43.4
endloop
endfacet
facet normal 0.4 -0.9 0
outer loop
vertex 17.8 54.5 54.1
vertex 17.5 54.3 51.1
vertex 19.8 55.3 51.1
endloop
endfacet
facet normal 1 0.1 0
outer loop
vertex 17.5 -41 46.6
vertex 17.4 -39.9 48.6
vertex 17.5 -41 48.6
endloop
endfacet
facet normal 0.2 -0.1 -1
outer loop
vertex 16.2 34.9 44.8
vertex 21 47 44.2
vertex 17.2 35.8 44.9
endloop
endfacet
facet normal 0.9 -0.3 0
outer loop
vertex 18.4 33.8 48.6
vertex 18.4 34.1 46.4
vertex 19.7 37.6 48.6
endloop
endfacet
facet normal -1 -0.2 0
outer loop
vertex -17.6 30.1 51.1
vertex -18.7 34.8 51.1
vertex -18.7 34.9 48.6
endloop
endfacet
facet normal -0.2 0.7 -0.7
outer loop
vertex -17.3 58.9 43.2
vertex -17.6 60.6 44.9
vertex -16.2 60.9 44.7
endloop
endfacet
facet normal -0.2 0.6 -0.7
outer loop
vertex -16.2 60.9 44.7
vertex -17.6 60.6 44.9
vertex -16.6 62.1 45.9
endloop
endfacet
facet normal 1 0 0
outer loop
vertex 17.5 -8 46.7
vertex 17.5 27.6 47.5
vertex 17.5 30.1 51.1
endloop
endfacet
facet normal -0.9 -0.4 0
outer loop
vertex -18.7 34.8 51.1
vertex -24.2 49.5 51.1
vertex -18.7 34.9 48.6
endloop
endfacet
facet normal 0 0.8 0.6
outer loop
vertex 17.2 62.7 49.7
vertex -17.4 62.6 49.6
vertex -17.1 62 50.4
endloop
endfacet
facet normal 0.8 0 -0.6
outer loop
vertex 21.2 54 42.6
vertex 23.7 54.1 45.9
vertex 23.3 51.3 45.5
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -15.6 52.9 48.9
vertex -13.8 2.8 49.6
vertex 13.8 2.8 49.6
endloop
endfacet
facet normal 0.2 0.7 -0.7
outer loop
vertex 16.7 62.8 46.6
vertex 17.6 60.7 44.8
vertex 17.4 59.5 43.7
endloop
endfacet
facet normal -0.4 0.7 -0.6
outer loop
vertex -16.5 59.5 43.3
vertex -17.3 58.9 43.2
vertex -16.2 60.9 44.7
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -13.8 -34.2 48.7
vertex -13.8 2.8 48.7
vertex -15.7 -16.6 48.7
endloop
endfacet
facet normal -0.9 0.4 0
outer loop
vertex 16 -17 53.4
vertex 15.7 -18 48.7
vertex 15.6 -18.1 53.4
endloop
endfacet
facet normal -1 -0.2 0.2
outer loop
vertex 15.5 50.4 51.8
vertex 16 50.4 54.1
vertex 15.6 52.8 54.1
endloop
endfacet
facet normal -1 0 0
outer loop
vertex 15.6 52.8 48.9
vertex 15.5 2.8 49.1
vertex 15.5 47.4 51.8
endloop
endfacet
facet normal 1 0 0.1
outer loop
vertex 17.5 -8 46.7
vertex 17.5 29.4 46.5
vertex 17.5 27.6 47.5
endloop
endfacet
facet normal -1 0 0
outer loop
vertex -17.5 -34.2 51.1
vertex -17.5 52 51.1
vertex -17.5 30.1 51.1
endloop
endfacet
facet normal 0.5 -0.2 -0.8
outer loop
vertex 21.2 54 42.6
vertex 21.7 52.2 43.4
vertex 19.7 47.7 43.4
endloop
endfacet
facet normal -0.6 0.5 -0.6
outer loop
vertex -17.6 60.6 44.9
vertex -17.3 58.9 43.2
vertex -23.8 54.1 45.9
endloop
endfacet
facet normal 0.6 0.5 -0.6
outer loop
vertex 21.2 54 42.6
vertex 17.4 59.5 43.7
vertex 20 59.7 46.5
endloop
endfacet
facet normal 0.8 -0.6 0
outer loop
vertex -18.1 55.7 48.8
vertex -15.6 58.8 48.7
vertex -15.6 58.8 54.1
endloop
endfacet
facet normal 0 1 0
outer loop
vertex 16.1 59.8 54.1
vertex -16.1 59.8 51.1
vertex -16.1 59.8 54.1
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 18.1 55.7 54.1
vertex 17.8 54.5 54.1
vertex 19.8 55.3 54.1
endloop
endfacet
facet normal 0.4 0.9 0
outer loop
vertex 17.9 62.4 48.6
vertex 16.7 62.8 46.6
vertex 17.2 62.7 49.7
endloop
endfacet
facet normal 0.5 0.9 -0.1
outer loop
vertex 17.9 62.4 48.6
vertex 18 62.1 46.6
vertex 16.7 62.8 46.6
endloop
endfacet
facet normal -0.3 0.9 0
outer loop
vertex -17.8 62.3 46.6
vertex -17.4 62.6 49.6
vertex -16.4 62.8 46.6
endloop
endfacet
facet normal -0.5 0.8 0
outer loop
vertex 16.6 54.8 48.9
vertex 16.5 54.7 54.1
vertex 18.1 55.7 54.1
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex 16.5 50.4 51.8
vertex 16 50.4 54.1
vertex 15.5 50.4 51.8
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 15.6 58.8 54.1
vertex 18.1 55.7 54.1
vertex 16.1 59.8 54.1
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 16.5 47.4 51.8
vertex 15.5 50.4 51.8
vertex 15.5 47.4 51.8
endloop
endfacet
facet normal 0.8 -0.6 0
outer loop
vertex -18.1 55.7 48.8
vertex -15.6 58.8 54.1
vertex -18.1 55.7 54.1
endloop
endfacet
facet normal 0 0.2 1
outer loop
vertex 17.1 61.9 50.4
vertex -16.6 60.8 50.6
vertex 16.5 60.9 50.6
endloop
endfacet
facet normal -0.5 0.9 0
outer loop
vertex 16.6 54.8 48.9
vertex 18.1 55.7 54.1
vertex 18.1 55.7 48.8
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -17.5 52 51.1
vertex -17.5 -34.2 51.1
vertex -16.5 -34.2 51.1
endloop
endfacet
facet normal -0.8 -0.6 0
outer loop
vertex 15.6 58.8 54.1
vertex 18.1 55.7 48.8
vertex 18.1 55.7 54.1
endloop
endfacet
facet normal 0 1 0.2
outer loop
vertex -16.6 60.8 50.6
vertex 16.6 60.8 51.1
vertex 16.5 60.9 50.6
endloop
endfacet
facet normal 0.8 0.6 0.1
outer loop
vertex 22.1 54 51.1
vertex 16.5 60.9 50.6
vertex 16.6 60.8 51.1
endloop
endfacet
facet normal 1 0 -0.1
outer loop
vertex -15.5 2.8 49.1
vertex -15.5 -16.5 50.6
vertex -15.7 -16.6 48.7
endloop
endfacet
facet normal -0.4 -0.9 0
outer loop
vertex -19.8 55.3 54.1
vertex -17.8 54.5 51.1
vertex -17.5 54.3 54.1
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex -16.7 -41 46.2
vertex 4.3 -14 47.4
vertex 16.7 -32.8 46.4
endloop
endfacet
facet normal 0.8 0.6 0
outer loop
vertex 19.8 55.3 54.1
vertex 16.1 59.8 51.1
vertex 16.1 59.8 54.1
endloop
endfacet
facet normal 0 0.7 0.7
outer loop
vertex 17.2 62.7 49.7
vertex -17.1 62 50.4
vertex 17.1 61.9 50.4
endloop
endfacet
facet normal -1 0 0
outer loop
vertex -16.6 52.7 54.1
vertex -16.5 -34.2 51.1
vertex -16.5 -34.2 54.1
endloop
endfacet
facet normal 0.6 -0.8 -0.1
outer loop
vertex 7.2 7.6 67.7
vertex 7.2 8 62.1
vertex 12.3 11.8 62.3
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 0.4 3.8 71.5
vertex 9.5 6.2 71.6
vertex 1.9 4.7 71.5
endloop
endfacet
facet normal -0.2 -0.5 0.9
outer loop
vertex 7.9 33.5 69
vertex 2 34.6 68.4
vertex 7.8 32.2 68.2
endloop
endfacet
facet normal 0.9 -0.1 0.4
outer loop
vertex -16.5 21.5 70.4
vertex -16.7 28 72.8
vertex -17.6 20.3 72.4
endloop
endfacet
facet normal -0.5 -0.5 0.7
outer loop
vertex 6.4 34.6 66.6
vertex 6.7 33 65.6
vertex 12 29 66
endloop
endfacet
facet normal -0.9 -0.2 0.3
outer loop
vertex 13.2 19.8 70.3
vertex 11.6 29 70.9
vertex 12.2 24.3 69.8
endloop
endfacet
facet normal 0.1 0.6 -0.8
outer loop
vertex -3.5 10.8 68.2
vertex -0.3 10.3 68.3
vertex -4.4 9.8 67.3
endloop
endfacet
facet normal 0.8 -0.5 0.4
outer loop
vertex -15.3 28.7 70.8
vertex -12.7 34.5 73.2
vertex -16.7 28 72.8
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex -13 32.8 69.1
vertex -12.6 36.1 69.3
vertex -4.6 38.6 69.4
endloop
endfacet
facet normal -0.5 -0.2 -0.8
outer loop
vertex 12.2 24.3 69.8
vertex 10 29.5 70.2
vertex 13.3 24.8 69
endloop
endfacet
facet normal 0.7 0.7 -0.1
outer loop
vertex 11.8 34.3 69.1
vertex 14 31.6 63.4
vertex 8.8 36.8 63.7
endloop
endfacet
facet normal 0.3 0.7 0.6
outer loop
vertex -2.7 6.1 69.6
vertex -9.7 9 69.7
vertex -9.8 7.6 71.7
endloop
endfacet
facet normal 0.4 0.3 0.9
outer loop
vertex -7.9 13.4 63.2
vertex -11 17.3 63.3
vertex -10.7 14.4 64
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 0 40.9 73.5
vertex -3.9 39.8 73.5
vertex 7.6 38.7 73.5
endloop
endfacet
facet normal -0.7 0.6 0.4
outer loop
vertex 11.1 10.2 69.8
vertex 9.8 7.6 71.7
vertex 15.1 13.1 72
endloop
endfacet
facet normal 0.1 -0.8 0.6
outer loop
vertex -3.9 39.8 73.5
vertex -4.8 38.2 71.4
vertex 2.7 38.7 71.4
endloop
endfacet
facet normal -1 0 0
outer loop
vertex -16.2 18.8 68.3
vertex -16 26.4 68.7
vertex -16.1 26.8 63.2
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex -15.8 12.4 71.9
vertex -8.6 5.8 71.6
vertex -9.8 7.6 71.7
endloop
endfacet
facet normal -0.3 0.2 -0.9
outer loop
vertex 12.8 18.6 63.4
vertex 10.1 15.5 63.8
vertex 12.4 22.4 64.4
endloop
endfacet
facet normal 0.2 -1 0
outer loop
vertex 0 6 67.6
vertex 0 6.2 62
vertex 7.2 7.6 67.7
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex 14.7 33.8 73.1
vertex 12.8 34.5 73.2
vertex 16.8 28 72.8
endloop
endfacet
facet normal 0.5 -0.4 -0.7
outer loop
vertex -8.5 33.2 65.2
vertex -9.5 30.5 66
vertex -11.8 28.9 65.2
endloop
endfacet
facet normal 0.3 0.5 -0.8
outer loop
vertex -4.4 9.8 67.3
vertex -7.9 13.1 68.2
vertex -3.5 10.8 68.2
endloop
endfacet
facet normal 0.1 0.7 0.7
outer loop
vertex -5.3 10.2 66.5
vertex 2 9.2 66.7
vertex -2.3 10.7 65.8
endloop
endfacet
facet normal -0.5 -0.1 -0.8
outer loop
vertex 10 29.5 70.2
vertex 11.2 29.8 69.4
vertex 13.3 24.8 69
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex 14.7 33.8 73.1
vertex 7.6 38.7 73.5
vertex 12.8 34.5 73.2
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex -12.7 12.1 67.9
vertex -16.3 13.5 68
vertex -16.2 18.8 68.3
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex -15.1 13.1 72
vertex -15.8 12.4 71.9
vertex -9.8 7.6 71.7
endloop
endfacet
facet normal -0.6 -0.8 0
outer loop
vertex -12.7 12.1 67.9
vertex -9.4 9 62.2
vertex -7.2 7.6 67.7
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex 18.6 23.8 72.6
vertex 14.7 33.8 73.1
vertex 16.8 28 72.8
endloop
endfacet
facet normal 0.5 0 0.9
outer loop
vertex -12.9 18.5 66.6
vertex -12.1 25.5 66.2
vertex -13.2 25.4 66.8
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex 9.5 6.2 71.6
vertex 9.8 7.6 71.7
vertex 1.9 4.7 71.5
endloop
endfacet
facet normal -0.3 -0.9 -0.1
outer loop
vertex -7.2 7.6 67.7
vertex -9.4 9 62.2
vertex 0 6.2 62
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex 12.9 12.2 67.9
vertex 9.5 6.5 67.6
vertex 7.2 7.6 67.7
endloop
endfacet
facet normal -0.9 -0.5 0
outer loop
vertex -16.2 18.8 68.3
vertex -15.7 17.3 62.6
vertex -12.7 12.1 67.9
endloop
endfacet
facet normal 0 0.7 0.7
outer loop
vertex -4.2 9.9 64
vertex 3.7 9.7 64.2
vertex -2.6 10.7 63.2
endloop
endfacet
facet normal 0.9 -0.3 0.3
outer loop
vertex -10.7 28.9 63.4
vertex -12.4 24 63.6
vertex -12.3 23.5 63.1
endloop
endfacet
facet normal 1 0.2 -0.2
outer loop
vertex -12.3 23.5 63.1
vertex -12.4 24 63.6
vertex -11 17.3 63.3
endloop
endfacet
facet normal -0.4 0.5 0.8
outer loop
vertex 4.2 11.2 63.5
vertex 9 14.2 64.1
vertex 10.1 15.5 63.8
endloop
endfacet
facet normal -0.7 0.4 -0.6
outer loop
vertex 10.1 15.5 63.8
vertex 9 14.2 64.1
vertex 12.3 20.7 64.7
endloop
endfacet
facet normal -0.7 0.2 0.7
outer loop
vertex 10.1 15.5 63.8
vertex 12.3 20.7 64.7
vertex 12.4 22.4 64.4
endloop
endfacet
facet normal -0.7 -0.1 -0.7
outer loop
vertex 12.4 22.4 64.4
vertex 12.3 20.7 64.7
vertex 11.2 27.9 65.1
endloop
endfacet
facet normal 0.6 -0.3 0.7
outer loop
vertex -9.5 30.5 66
vertex -12.1 25.5 66.2
vertex -12.4 23.8 65.7
endloop
endfacet
facet normal 0.7 0.1 -0.7
outer loop
vertex -12.4 23.8 65.7
vertex -12.1 25.5 66.2
vertex -11.6 18.3 66
endloop
endfacet
facet normal 0.7 0.1 0.7
outer loop
vertex -12.4 23.8 65.7
vertex -11.6 18.3 66
vertex -10.9 16.6 65.5
endloop
endfacet
facet normal 0.5 0.5 -0.7
outer loop
vertex -10.9 16.6 65.5
vertex -11.6 18.3 66
vertex -7 12.5 65.7
endloop
endfacet
facet normal -0.7 -0.1 0.7
outer loop
vertex 12.1 20.6 66.9
vertex 11.9 26.2 67.7
vertex 11.3 27.8 67.4
endloop
endfacet
facet normal -0.6 -0.4 -0.7
outer loop
vertex 11.3 27.8 67.4
vertex 11.9 26.2 67.7
vertex 7.8 32.2 68.2
endloop
endfacet
facet normal -0.5 -0.6 0.6
outer loop
vertex 11.3 27.8 67.4
vertex 7.8 32.2 68.2
vertex 6.4 33.2 67.9
endloop
endfacet
facet normal -0.3 -0.6 -0.7
outer loop
vertex 6.4 33.2 67.9
vertex 7.8 32.2 68.2
vertex 2 34.6 68.4
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex 0 6.2 62
vertex -3.3 9.8 62.3
vertex 0.5 9.4 62.3
endloop
endfacet
facet normal -0.8 0.1 0.6
outer loop
vertex 15.3 16.1 70.1
vertex 17.6 20.3 72.4
vertex 16.5 23.3 70.5
endloop
endfacet
facet normal -0.6 -0.7 -0.3
outer loop
vertex 5.2 33.7 70.5
vertex 10 29.5 70.2
vertex 4.6 34 71
endloop
endfacet
facet normal -0.1 -0.9 0.3
outer loop
vertex 5.2 33.7 70.5
vertex 4.6 34 71
vertex -1.4 34.6 71
endloop
endfacet
facet normal 0.6 0.3 0.7
outer loop
vertex -13.1 19.8 64.2
vertex -10.7 14.4 64
vertex -11 17.3 63.3
endloop
endfacet
facet normal -0.2 0.5 -0.8
outer loop
vertex 3.1 10.7 65.9
vertex 9.2 14.4 66.4
vertex 9.3 12.9 65.4
endloop
endfacet
facet normal 0.4 0.3 -0.9
outer loop
vertex -11 17.3 63.3
vertex -7.9 13.4 63.2
vertex -11 15.4 62.5
endloop
endfacet
facet normal 0.5 0.4 -0.8
outer loop
vertex -10.9 16.6 65.5
vertex -7 12.5 65.7
vertex -8.1 12 64.8
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex -15.1 13.1 72
vertex -17.6 20.3 72.4
vertex -15.8 12.4 71.9
endloop
endfacet
facet normal 0.4 0.6 0.7
outer loop
vertex -9.4 12.8 66.9
vertex -5.3 10.2 66.5
vertex -7 12.5 65.7
endloop
endfacet
facet normal -0.4 -0.4 0.8
outer loop
vertex 12.7 27.2 68.4
vertex 7.9 33.5 69
vertex 7.8 32.2 68.2
endloop
endfacet
facet normal -1 0.1 0
outer loop
vertex 13.2 25.6 64
vertex 13.3 25.1 63.1
vertex 12.8 18.3 62.7
endloop
endfacet
facet normal 0.2 -1 -0.1
outer loop
vertex 7.2 7.6 67.7
vertex 0 6.2 62
vertex 7.2 8 62.1
endloop
endfacet
facet normal -0.1 0.1 -1
outer loop
vertex 9.8 13.5 62.7
vertex 12.8 18.3 62.7
vertex 12.3 11.8 62.3
endloop
endfacet
facet normal -0.6 0.3 -0.7
outer loop
vertex 11.7 18.6 69.3
vertex 13.1 19.4 68.5
vertex 10.8 14.4 68.1
endloop
endfacet
facet normal -0.5 0.1 0.9
outer loop
vertex 12.1 20.6 66.9
vertex 9.2 14.4 66.4
vertex 13.2 19.4 67.7
endloop
endfacet
facet normal -0.5 0.2 0.8
outer loop
vertex 12 16.3 70.1
vertex 11.7 18.6 69.3
vertex 8.7 13.8 68.8
endloop
endfacet
facet normal -0.8 0.5 -0.2
outer loop
vertex 12.8 18.3 62.7
vertex 9.8 13.5 62.7
vertex 12.8 18.6 63.4
endloop
endfacet
facet normal 0.5 -0.4 -0.7
outer loop
vertex -8.1 31.7 68.5
vertex -12 28.6 67.7
vertex -7.5 33.9 67.7
endloop
endfacet
facet normal 0 -0.4 0.9
outer loop
vertex 5.7 34.8 63.8
vertex 1.9 36.1 64.3
vertex -3 34.8 63.7
endloop
endfacet
facet normal 0.5 -0.2 -0.8
outer loop
vertex -13.5 23.5 70
vertex -11.1 30 70.2
vertex -12.7 23.6 70.5
endloop
endfacet
facet normal -0.2 -0.5 -0.8
outer loop
vertex 6.4 33.2 67.9
vertex 0.1 36.1 67.6
vertex 7.7 33.8 67.3
endloop
endfacet
facet normal -0.3 0.4 0.8
outer loop
vertex 3.7 9.7 64.2
vertex 10.4 14 64.7
vertex 9 14.2 64.1
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex -3.3 9.8 62.3
vertex 0 6.2 62
vertex -9.4 9 62.2
endloop
endfacet
facet normal 0.1 0.7 -0.7
outer loop
vertex 0.5 9.4 62.3
vertex -3.3 9.8 62.3
vertex -2.6 10.7 63.2
endloop
endfacet
facet normal 0.3 -0.4 -0.9
outer loop
vertex -6.8 34.1 70.2
vertex -5.5 33.3 71
vertex -9.2 30.7 70.9
endloop
endfacet
facet normal 0.8 0.5 0.3
outer loop
vertex -12.3 17 67.4
vertex -9.4 12.8 66.9
vertex -12.9 18.5 66.6
endloop
endfacet
facet normal 0.2 -0.6 -0.8
outer loop
vertex -1.4 34.6 71
vertex -5.5 33.3 71
vertex -6.8 34.1 70.2
endloop
endfacet
facet normal -0.6 0 -0.8
outer loop
vertex 12.6 27.6 66.7
vertex 13.2 19.7 66
vertex 12.1 20.6 66.9
endloop
endfacet
facet normal 0.5 0.9 0.1
outer loop
vertex 11.8 34.3 69.1
vertex 8.8 36.8 63.7
vertex 4.6 38.4 69.4
endloop
endfacet
facet normal 0.5 0.7 0.6
outer loop
vertex -8.1 12 64.8
vertex -4.2 9.9 64
vertex -10.7 14.4 64
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex 18.6 23.8 72.6
vertex 16.8 28 72.8
vertex 17.6 20.3 72.4
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex 9.5 6.2 71.6
vertex 15.1 13.1 72
vertex 9.8 7.6 71.7
endloop
endfacet
facet normal -0.4 0.3 -0.8
outer loop
vertex 8.7 13.8 68.8
vertex 11.7 18.6 69.3
vertex 10.8 14.4 68.1
endloop
endfacet
facet normal -0.6 0.4 -0.7
outer loop
vertex 13.2 19.7 66
vertex 9.3 12.9 65.4
vertex 9.2 14.4 66.4
endloop
endfacet
facet normal 0.5 -0.1 0.9
outer loop
vertex -12.2 21.2 68.3
vertex -11.5 26.8 68.5
vertex -13.2 25.5 69.3
endloop
endfacet
facet normal -0.3 0.7 -0.7
outer loop
vertex 9.3 12.9 65.4
vertex 2.3 9.3 65
vertex 3.1 10.7 65.9
endloop
endfacet
facet normal 0.6 0.6 0.5
outer loop
vertex -9.7 9 69.7
vertex -15.1 13.1 72
vertex -9.8 7.6 71.7
endloop
endfacet
facet normal -0.9 -0.1 0.3
outer loop
vertex 16.5 23.3 70.5
vertex 17.6 20.3 72.4
vertex 16.8 28 72.8
endloop
endfacet
facet normal -0.5 0.7 0.5
outer loop
vertex 9.3 12.9 65.4
vertex 10.4 14 64.7
vertex 3.7 9.7 64.2
endloop
endfacet
facet normal 0.1 -0.5 -0.9
outer loop
vertex -0.2 35 65.9
vertex -5.4 33.6 66
vertex -3.6 35.6 65.2
endloop
endfacet
facet normal 0.2 -0.6 0.8
outer loop
vertex -5.4 33.6 66
vertex -0.2 35 65.9
vertex -1.4 36.1 66.9
endloop
endfacet
facet normal 0.5 -0.8 0.4
outer loop
vertex -8.5 33.2 65.2
vertex -10 31.9 64.4
vertex -4 35.6 64.4
endloop
endfacet
facet normal 0.5 0.1 -0.9
outer loop
vertex -11.9 16.5 64.9
vertex -13.5 23.2 65
vertex -10.9 16.6 65.5
endloop
endfacet
facet normal -0.1 -0.4 -0.9
outer loop
vertex 5.2 33.7 70.5
vertex -1.4 34.6 71
vertex 0.4 36 70.1
endloop
endfacet
facet normal 0.5 -0.1 -0.8
outer loop
vertex -13.5 23.2 65
vertex -11.8 28.9 65.2
vertex -12.4 23.8 65.7
endloop
endfacet
facet normal 0.4 0.6 -0.7
outer loop
vertex -7.9 13.1 68.2
vertex -4.4 9.8 67.3
vertex -9.4 12.8 66.9
endloop
endfacet
facet normal 0.3 -0.6 -0.8
outer loop
vertex -5.4 33.6 66
vertex -8.5 33.2 65.2
vertex -3.6 35.6 65.2
endloop
endfacet
facet normal 0.5 -0.1 0.9
outer loop
vertex -10.7 28.9 63.4
vertex -13.2 25.3 64.3
vertex -12.4 24 63.6
endloop
endfacet
facet normal 0 -0.7 -0.7
outer loop
vertex -0.2 35 65.9
vertex -3.6 35.6 65.2
vertex 2.3 36.1 65.1
endloop
endfacet
facet normal 0.9 0.4 0.4
outer loop
vertex -11.9 16.5 64.9
vertex -10.7 14.4 64
vertex -13.1 19.8 64.2
endloop
endfacet
facet normal 0.4 -0.6 0.6
outer loop
vertex -10 31.9 64.4
vertex -6.7 33.2 63.7
vertex -4 35.6 64.4
endloop
endfacet
facet normal -0.4 -0.7 -0.7
outer loop
vertex 6.7 33 65.6
vertex 2.3 36.1 65.1
vertex 9.4 32.5 64.6
endloop
endfacet
facet normal -0.4 0.7 0.6
outer loop
vertex 4.8 6.6 69.6
vertex 9.8 7.6 71.7
vertex 11.1 10.2 69.8
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex 16.6 24.4 63
vertex 12.8 18.3 62.7
vertex 13.3 25.1 63.1
endloop
endfacet
facet normal -0.7 -0.3 -0.6
outer loop
vertex 11.2 27.9 65.1
vertex 9.4 32.5 64.6
vertex 13.2 25.6 64
endloop
endfacet
facet normal -0.8 0.3 0.4
outer loop
vertex 13.2 19.7 66
vertex 13.5 21.2 65.4
vertex 10.4 14 64.7
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex 10.8 30.7 63.5
vertex 5.7 34.8 63.8
vertex 8.8 36.8 63.7
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex -12.7 33.3 63.5
vertex -8 37.2 63.8
vertex -6.7 33.2 63.7
endloop
endfacet
facet normal -0.4 -0.2 -0.9
outer loop
vertex 11.2 27.9 65.1
vertex 6.7 33 65.6
vertex 9.4 32.5 64.6
endloop
endfacet
facet normal -0.2 -1 0
outer loop
vertex 0 6 67.6
vertex -7.2 7.6 67.7
vertex 0 6.2 62
endloop
endfacet
facet normal -0.7 0.1 -0.7
outer loop
vertex 12.4 22.4 64.4
vertex 13.2 25.6 64
vertex 12.8 18.6 63.4
endloop
endfacet
facet normal 0.9 0.2 -0.4
outer loop
vertex -11 15.4 62.5
vertex -12.3 23.5 63.1
vertex -11 17.3 63.3
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex 15.5 17.2 62.6
vertex 12.3 11.8 62.3
vertex 12.8 18.3 62.7
endloop
endfacet
facet normal 0 -0.4 -0.9
outer loop
vertex 0.1 36.1 67.6
vertex 2 34.6 68.4
vertex -3.6 34.3 68.5
endloop
endfacet
facet normal -0.3 -0.9 -0.2
outer loop
vertex 0.4 36 70.1
vertex 1.4 35.9 69.3
vertex 7.9 33.5 69
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex 14 31.6 63.4
vertex 16.6 24.4 63
vertex 10.8 30.7 63.5
endloop
endfacet
facet normal 0.4 0.5 0.7
outer loop
vertex -7.9 13.1 68.2
vertex -10 13.5 69
vertex -4.8 9.8 69
endloop
endfacet
facet normal -0.2 -0.6 0.7
outer loop
vertex 7.9 33.5 69
vertex 1.4 35.9 69.3
vertex 2 34.6 68.4
endloop
endfacet
facet normal -0.6 -0.1 0.8
outer loop
vertex 13.2 19.4 67.7
vertex 12.7 27.2 68.4
vertex 11.9 26.2 67.7
endloop
endfacet
facet normal 0.3 -0.9 0
outer loop
vertex -7.5 33.9 67.7
vertex -7 34 67
vertex -1.4 36.1 66.9
endloop
endfacet
facet normal 0.5 0.2 -0.8
outer loop
vertex -12.2 21.2 68.3
vertex -10.8 16.8 68.3
vertex -12.3 17 67.4
endloop
endfacet
facet normal -0.6 0.4 0.7
outer loop
vertex 8.7 13.8 68.8
vertex 8.4 11.8 69.7
vertex 12 16.3 70.1
endloop
endfacet
facet normal -0.4 0.6 -0.7
outer loop
vertex 8.7 13.8 68.8
vertex 10.8 14.4 68.1
vertex 5.8 10.3 67.6
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex 7.2 8 62.1
vertex 6 10.7 62.5
vertex 9.8 13.5 62.7
endloop
endfacet
facet normal 0.5 0.1 0.9
outer loop
vertex -12.2 21.2 68.3
vertex -12.7 18.1 69.1
vertex -10.8 16.8 68.3
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex 16.6 24.4 63
vertex 15.5 17.2 62.6
vertex 12.8 18.3 62.7
endloop
endfacet
facet normal -0.3 0.5 -0.8
outer loop
vertex 4.6 11.1 68.5
vertex 8.7 13.8 68.8
vertex 5.8 10.3 67.6
endloop
endfacet
facet normal -0.5 -0.7 0.4
outer loop
vertex 9.4 32.5 64.6
vertex 5.7 34.8 63.8
vertex 10.8 30.7 63.5
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex -9.4 9 62.2
vertex -15.7 17.3 62.6
vertex -11 15.4 62.5
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex -3 34.8 63.7
vertex 0 39.4 63.9
vertex 5.7 34.8 63.8
endloop
endfacet
facet normal -0.4 -0.3 0.9
outer loop
vertex 11.6 29 70.9
vertex 10 29.5 70.2
vertex 12.2 24.3 69.8
endloop
endfacet
facet normal 0 0.7 0.7
outer loop
vertex -1.4 8.9 69.7
vertex 3.2 9.2 69.5
vertex -4.8 9.8 69
endloop
endfacet
facet normal -0.6 0.3 0.7
outer loop
vertex 9.1 12.6 67.1
vertex 13.2 19.4 67.7
vertex 9.2 14.4 66.4
endloop
endfacet
facet normal 0.5 0.1 -0.8
outer loop
vertex -12.7 23.6 70.5
vertex -11.8 16 70
vertex -13.5 23.5 70
endloop
endfacet
facet normal -0.1 0.6 -0.8
outer loop
vertex -0.3 10.3 68.3
vertex 4.6 11.1 68.5
vertex 0.5 9.2 67.4
endloop
endfacet
facet normal 0 0.6 -0.8
outer loop
vertex -2.6 10.7 63.2
vertex 4.2 11.2 63.5
vertex 0.5 9.4 62.3
endloop
endfacet
facet normal -0.4 -0.8 -0.3
outer loop
vertex 2.3 36.1 65.1
vertex 5.7 34.8 63.8
vertex 9.4 32.5 64.6
endloop
endfacet
facet normal 0.4 0.9 -0.2
outer loop
vertex -3.7 9.8 64.8
vertex -4.2 9.9 64
vertex -8.1 12 64.8
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex -1.4 34.6 71
vertex 4.6 34 71
vertex 2.7 38.7 71.4
endloop
endfacet
facet normal -1 0.1 0
outer loop
vertex 13.2 25.6 64
vertex 12.8 18.3 62.7
vertex 12.8 18.6 63.4
endloop
endfacet
facet normal 0.4 -0.9 -0.2
outer loop
vertex -8.5 33.2 65.2
vertex -4 35.6 64.4
vertex -3.6 35.6 65.2
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex -11.1 34.6 71.2
vertex -15.3 28.7 70.8
vertex -9.2 30.7 70.9
endloop
endfacet
facet normal 0 1 0.2
outer loop
vertex -4.6 38.6 69.4
vertex 4.6 38.4 69.4
vertex 0 39.4 63.9
endloop
endfacet
facet normal 0.7 -0.6 -0.5
outer loop
vertex -12 28.6 67.7
vertex -10.7 30.8 66.9
vertex -7.5 33.9 67.7
endloop
endfacet
facet normal 0 0.5 0.9
outer loop
vertex 3.1 10.7 65.9
vertex -2.3 10.7 65.8
vertex 2 9.2 66.7
endloop
endfacet
facet normal 0.7 -0.6 -0.4
outer loop
vertex -11.8 28.9 65.2
vertex -10 31.9 64.4
vertex -8.5 33.2 65.2
endloop
endfacet
facet normal -0.1 0 1
outer loop
vertex 11.1 10.2 69.8
vertex 12 16.3 70.1
vertex 8.4 11.8 69.7
endloop
endfacet
facet normal -1 0 -0.1
outer loop
vertex 13.3 24.8 69
vertex 13.2 19.4 67.7
vertex 13.1 19.4 68.5
endloop
endfacet
facet normal -0.8 0.5 -0.4
outer loop
vertex 13.2 19.7 66
vertex 10.4 14 64.7
vertex 9.3 12.9 65.4
endloop
endfacet
facet normal 0.5 -0.3 0.8
outer loop
vertex -9.5 30.5 66
vertex -10.7 30.8 66.9
vertex -12.1 25.5 66.2
endloop
endfacet
facet normal 0.5 0.3 0.8
outer loop
vertex -9.4 12.8 66.9
vertex -11.6 18.3 66
vertex -12.9 18.5 66.6
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex 9.7 35.8 71.2
vertex 2.7 38.7 71.4
vertex 4.6 34 71
endloop
endfacet
facet normal -0.6 0.8 0
outer loop
vertex -13 32.8 69.1
vertex -8 37.2 63.8
vertex -12.7 33.3 63.5
endloop
endfacet
facet normal -0.8 -0.4 -0.4
outer loop
vertex 9.4 32.5 64.6
vertex 10.8 30.7 63.5
vertex 13.2 25.6 64
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex -4.8 38.2 71.4
vertex -5.5 33.3 71
vertex -1.4 34.6 71
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex -12.3 23.5 63.1
vertex -16.1 26.8 63.2
vertex -10.7 28.9 63.4
endloop
endfacet
facet normal 0.1 1 0
outer loop
vertex 2.3 9.3 65
vertex -4.2 9.9 64
vertex -3.7 9.8 64.8
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 11.1 10.2 69.8
vertex 15.3 16.1 70.1
vertex 12 16.3 70.1
endloop
endfacet
facet normal 0 0.8 0.6
outer loop
vertex -4.8 9.8 69
vertex 3.2 9.2 69.5
vertex -0.3 10.3 68.3
endloop
endfacet
facet normal -0.9 0 -0.4
outer loop
vertex 12.6 27.6 66.7
vertex 13.5 21.2 65.4
vertex 13.2 19.7 66
endloop
endfacet
facet normal 0.4 -0.5 0.8
outer loop
vertex -9.5 30.5 66
vertex -5.4 33.6 66
vertex -7 34 67
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 4.8 6.6 69.6
vertex 11.1 10.2 69.8
vertex 3.2 9.2 69.5
endloop
endfacet
facet normal -0.7 -0.5 -0.4
outer loop
vertex 7.7 33.8 67.3
vertex 12 29 66
vertex 12.6 27.6 66.7
endloop
endfacet
facet normal 0.1 0.5 0.8
outer loop
vertex -3.5 10.8 68.2
vertex -4.8 9.8 69
vertex -0.3 10.3 68.3
endloop
endfacet
facet normal 0.7 0.6 -0.3
outer loop
vertex -7.7 11.4 69.8
vertex -10 13.5 69
vertex -11.8 16 70
endloop
endfacet
facet normal 0.3 1 0
outer loop
vertex 4.6 38.4 69.4
vertex 8.8 36.8 63.7
vertex 0 39.4 63.9
endloop
endfacet
facet normal 0.4 -0.5 -0.8
outer loop
vertex -11.1 30 70.2
vertex -6.8 34.1 70.2
vertex -9.2 30.7 70.9
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex -9.4 9 62.2
vertex -11 15.4 62.5
vertex -3.3 9.8 62.3
endloop
endfacet
facet normal 0.9 0.2 -0.4
outer loop
vertex -12.3 17 67.4
vertex -12.9 18.5 66.6
vertex -13.4 22.9 67.5
endloop
endfacet
facet normal 0.9 0.5 0.1
outer loop
vertex 11.8 34.3 69.1
vertex 15.9 27.1 68.7
vertex 14 31.6 63.4
endloop
endfacet
facet normal -0.8 -0.3 -0.4
outer loop
vertex 11.2 29.8 69.4
vertex 12.7 27.2 68.4
vertex 13.3 24.8 69
endloop
endfacet
facet normal -0.5 0.7 -0.5
outer loop
vertex 10.8 14.4 68.1
vertex 9.1 12.6 67.1
vertex 5.8 10.3 67.6
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 13.2 19.8 70.3
vertex 12 16.3 70.1
vertex 15.3 16.1 70.1
endloop
endfacet
facet normal -0.5 0 0.8
outer loop
vertex 13.2 19.8 70.3
vertex 12.2 24.3 69.8
vertex 11.7 18.6 69.3
endloop
endfacet
facet normal 0.9 -0.2 -0.4
outer loop
vertex -13.4 22.9 67.5
vertex -13.2 25.4 66.8
vertex -12 28.6 67.7
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex -16.5 21.5 70.4
vertex -11.8 16 70
vertex -12.7 23.6 70.5
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 11.1 10.2 69.8
vertex 8.4 11.8 69.7
vertex 3.2 9.2 69.5
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex -5.5 33.3 71
vertex -11.1 34.6 71.2
vertex -9.2 30.7 70.9
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex -15.3 28.7 70.8
vertex -12.7 23.6 70.5
vertex -9.2 30.7 70.9
endloop
endfacet
facet normal 0.2 -0.9 -0.5
outer loop
vertex -7.5 33.9 67.7
vertex -1.4 36.1 66.9
vertex 0.1 36.1 67.6
endloop
endfacet
facet normal -0.2 0.9 -0.3
outer loop
vertex 5.8 10.3 67.6
vertex 2 9.2 66.7
vertex 0.5 9.2 67.4
endloop
endfacet
facet normal -0.6 0.1 -0.8
outer loop
vertex 13.3 24.8 69
vertex 11.7 18.6 69.3
vertex 12.2 24.3 69.8
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex 16.5 23.3 70.5
vertex 14.5 30.3 70.9
vertex 11.6 29 70.9
endloop
endfacet
facet normal -0.3 -0.9 0
outer loop
vertex 0.4 36 70.1
vertex 7.9 33.5 69
vertex 7.4 33.7 69.8
endloop
endfacet
facet normal -0.7 -0.7 -0.3
outer loop
vertex 7.4 33.7 69.8
vertex 7.9 33.5 69
vertex 11.2 29.8 69.4
endloop
endfacet
facet normal -0.9 0.4 0
outer loop
vertex -16 26.4 68.7
vertex -13 32.8 69.1
vertex -16.1 26.8 63.2
endloop
endfacet
facet normal 0.4 -0.5 0.7
outer loop
vertex -10.7 30.8 66.9
vertex -9.5 30.5 66
vertex -7 34 67
endloop
endfacet
facet normal 0.1 -1 0
outer loop
vertex -3.6 35.6 65.2
vertex -4 35.6 64.4
vertex 2.3 36.1 65.1
endloop
endfacet
facet normal -0.3 -0.3 -0.9
outer loop
vertex 7.4 33.7 69.8
vertex 10 29.5 70.2
vertex 5.2 33.7 70.5
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex 14.5 30.3 70.9
vertex 9.7 35.8 71.2
vertex 11.6 29 70.9
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex -4.8 38.2 71.4
vertex -11.1 34.6 71.2
vertex -5.5 33.3 71
endloop
endfacet
facet normal 0.5 0.8 -0.2
outer loop
vertex -4.4 9.8 67.3
vertex -5.3 10.2 66.5
vertex -9.4 12.8 66.9
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex 13.2 19.8 70.3
vertex 16.5 23.3 70.5
vertex 11.6 29 70.9
endloop
endfacet
facet normal 0.1 0.9 0.3
outer loop
vertex 0.5 9.2 67.4
vertex 2 9.2 66.7
vertex -4.4 9.8 67.3
endloop
endfacet
facet normal -0.9 0.4 -0.1
outer loop
vertex 13.1 19.4 68.5
vertex 13.2 19.4 67.7
vertex 10.8 14.4 68.1
endloop
endfacet
facet normal -0.3 -0.8 -0.5
outer loop
vertex 0.1 36.1 67.6
vertex 6.4 34.6 66.6
vertex 7.7 33.8 67.3
endloop
endfacet
facet normal 0.2 -0.8 -0.5
outer loop
vertex -6.8 34.1 70.2
vertex -4.5 35.2 69.4
vertex 0.4 36 70.1
endloop
endfacet
facet normal 0.8 -0.3 -0.5
outer loop
vertex -13.5 23.5 70
vertex -13.2 25.5 69.3
vertex -11.1 30 70.2
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex -15.7 17.3 62.6
vertex -12.3 23.5 63.1
vertex -11 15.4 62.5
endloop
endfacet
facet normal -0.5 -0.7 0.6
outer loop
vertex 10 29.5 70.2
vertex 11.6 29 70.9
vertex 4.6 34 71
endloop
endfacet
facet normal 0.9 -0.3 -0.4
outer loop
vertex -13.5 23.2 65
vertex -13.2 25.3 64.3
vertex -11.8 28.9 65.2
endloop
endfacet
facet normal 0.6 -0.8 0
outer loop
vertex 12.9 12.2 67.9
vertex 7.2 7.6 67.7
vertex 12.3 11.8 62.3
endloop
endfacet
facet normal -0.9 0.5 0
outer loop
vertex -13 32.8 69.1
vertex -12.7 33.3 63.5
vertex -16.1 26.8 63.2
endloop
endfacet
facet normal 0.4 0.6 0.7
outer loop
vertex -10.7 14.4 64
vertex -4.2 9.9 64
vertex -7.9 13.4 63.2
endloop
endfacet
facet normal 0.6 -0.7 -0.4
outer loop
vertex -11.1 30 70.2
vertex -9.5 32 69.4
vertex -6.8 34.1 70.2
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex 11.6 29 70.9
vertex 9.7 35.8 71.2
vertex 4.6 34 71
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex -15.3 28.7 70.8
vertex -16.5 21.5 70.4
vertex -12.7 23.6 70.5
endloop
endfacet
facet normal -0.4 0.5 0.8
outer loop
vertex 3.7 9.7 64.2
vertex 9 14.2 64.1
vertex 4.2 11.2 63.5
endloop
endfacet
facet normal 0.3 0.8 -0.5
outer loop
vertex -1.4 8.9 69.7
vertex -4.8 9.8 69
vertex -7.7 11.4 69.8
endloop
endfacet
facet normal 0.2 -0.5 0.8
outer loop
vertex -3 34.8 63.7
vertex -4 35.6 64.4
vertex -6.7 33.2 63.7
endloop
endfacet
facet normal 0.2 0.4 0.9
outer loop
vertex -2.3 10.7 65.8
vertex -7 12.5 65.7
vertex -5.3 10.2 66.5
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex 2.7 38.7 71.4
vertex -4.8 38.2 71.4
vertex -1.4 34.6 71
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex 15.3 16.1 70.1
vertex 16.5 23.3 70.5
vertex 13.2 19.8 70.3
endloop
endfacet
facet normal 0.7 0.6 -0.4
outer loop
vertex -8.1 12 64.8
vertex -10.7 14.4 64
vertex -11.9 16.5 64.9
endloop
endfacet
facet normal 0.9 0.2 -0.4
outer loop
vertex -11.8 16 70
vertex -12.7 18.1 69.1
vertex -13.5 23.5 70
endloop
endfacet
facet normal 0.5 -0.3 0.8
outer loop
vertex -10.7 30.8 66.9
vertex -13.2 25.4 66.8
vertex -12.1 25.5 66.2
endloop
endfacet
facet normal -0.4 0.8 -0.4
outer loop
vertex 9.3 12.9 65.4
vertex 3.7 9.7 64.2
vertex 2.3 9.3 65
endloop
endfacet
facet normal -0.3 0.6 0.7
outer loop
vertex 3.2 9.2 69.5
vertex 8.4 11.8 69.7
vertex 4.6 11.1 68.5
endloop
endfacet
facet normal 0.9 0.2 -0.4
outer loop
vertex -11.9 16.5 64.9
vertex -13.1 19.8 64.2
vertex -13.5 23.2 65
endloop
endfacet
facet normal 0.4 0.4 -0.8
outer loop
vertex -8.1 12 64.8
vertex -11.9 16.5 64.9
vertex -10.9 16.6 65.5
endloop
endfacet
facet normal 0.4 -0.3 -0.9
outer loop
vertex -12 28.6 67.7
vertex -8.1 31.7 68.5
vertex -11.5 26.8 68.5
endloop
endfacet
facet normal 0.5 0.4 -0.7
outer loop
vertex -7.9 13.1 68.2
vertex -9.4 12.8 66.9
vertex -12.3 17 67.4
endloop
endfacet
facet normal 0.1 -0.7 0.7
outer loop
vertex -3.6 34.3 68.5
vertex 1.4 35.9 69.3
vertex -4.5 35.2 69.4
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex 8.8 36.8 63.7
vertex 14 31.6 63.4
vertex 10.8 30.7 63.5
endloop
endfacet
facet normal 0.3 0.6 -0.8
outer loop
vertex -7.9 13.4 63.2
vertex -2.6 10.7 63.2
vertex -3.3 9.8 62.3
endloop
endfacet
facet normal 0.7 -0.1 -0.7
outer loop
vertex -13.4 22.9 67.5
vertex -12 28.6 67.7
vertex -11.5 26.8 68.5
endloop
endfacet
facet normal 0.7 -0.4 0.6
outer loop
vertex -13.2 25.3 64.3
vertex -10.7 28.9 63.4
vertex -10 31.9 64.4
endloop
endfacet
facet normal -0.3 0.5 -0.8
outer loop
vertex 9.8 13.5 62.7
vertex 6 10.7 62.5
vertex 10.1 15.5 63.8
endloop
endfacet
facet normal 0.7 0 0.7
outer loop
vertex -12.2 21.2 68.3
vertex -13.2 25.5 69.3
vertex -12.7 18.1 69.1
endloop
endfacet
facet normal -0.8 0.4 0.5
outer loop
vertex 10.8 14.4 68.1
vertex 13.2 19.4 67.7
vertex 9.1 12.6 67.1
endloop
endfacet
facet normal 0.2 -0.4 -0.9
outer loop
vertex -3.6 34.3 68.5
vertex -8.1 31.7 68.5
vertex -7.5 33.9 67.7
endloop
endfacet
facet normal -0.5 0.3 -0.8
outer loop
vertex 9.2 14.4 66.4
vertex 12.1 20.6 66.9
vertex 13.2 19.7 66
endloop
endfacet
facet normal 0.1 -0.9 0.3
outer loop
vertex 0.4 36 70.1
vertex -4.5 35.2 69.4
vertex 1.4 35.9 69.3
endloop
endfacet
facet normal -0.9 -0.2 0.4
outer loop
vertex 12.6 27.6 66.7
vertex 12 29 66
vertex 13.5 21.2 65.4
endloop
endfacet
facet normal 0.6 0.5 0.6
outer loop
vertex -9.7 9 69.7
vertex -14.5 14.5 70
vertex -15.1 13.1 72
endloop
endfacet
facet normal 0.9 0 0.5
outer loop
vertex -13.5 23.5 70
vertex -12.7 18.1 69.1
vertex -13.2 25.5 69.3
endloop
endfacet
facet normal 0.7 0.2 -0.7
outer loop
vertex -12.2 21.2 68.3
vertex -12.3 17 67.4
vertex -13.4 22.9 67.5
endloop
endfacet
facet normal -0.3 0.4 0.9
outer loop
vertex 9.2 14.4 66.4
vertex 3.1 10.7 65.9
vertex 9.1 12.6 67.1
endloop
endfacet
facet normal -0.3 -0.7 0.7
outer loop
vertex 2.7 38.7 71.4
vertex 9.7 35.8 71.2
vertex 7.6 38.7 73.5
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex -6.7 33.2 63.7
vertex -10.7 28.9 63.4
vertex -12.7 33.3 63.5
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex 10.8 30.7 63.5
vertex 16.6 24.4 63
vertex 13.3 25.1 63.1
endloop
endfacet
facet normal -0.2 -0.4 -0.9
outer loop
vertex 6.7 33 65.6
vertex -0.2 35 65.9
vertex 2.3 36.1 65.1
endloop
endfacet
facet normal -0.6 0.5 -0.7
outer loop
vertex 12.8 18.6 63.4
vertex 9.8 13.5 62.7
vertex 10.1 15.5 63.8
endloop
endfacet
facet normal 0.4 0 0.9
outer loop
vertex -12.1 25.5 66.2
vertex -12.9 18.5 66.6
vertex -11.6 18.3 66
endloop
endfacet
facet normal -0.2 0.7 -0.6
outer loop
vertex 6 10.7 62.5
vertex 0.5 9.4 62.3
vertex 4.2 11.2 63.5
endloop
endfacet
facet normal 0.3 -0.4 -0.9
outer loop
vertex -5.4 33.6 66
vertex -9.5 30.5 66
vertex -8.5 33.2 65.2
endloop
endfacet
facet normal -0.6 0.2 0.7
outer loop
vertex 13.2 19.8 70.3
vertex 11.7 18.6 69.3
vertex 12 16.3 70.1
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex 7.2 8 62.1
vertex 0 6.2 62
vertex 6 10.7 62.5
endloop
endfacet
facet normal 0.4 -0.8 0.4
outer loop
vertex -4.8 38.2 71.4
vertex -3.9 39.8 73.5
vertex -11.1 34.6 71.2
endloop
endfacet
facet normal -0.9 -0.1 0.5
outer loop
vertex 13.3 24.8 69
vertex 12.7 27.2 68.4
vertex 13.2 19.4 67.7
endloop
endfacet
facet normal 0.6 -0.7 0.2
outer loop
vertex -7.5 33.9 67.7
vertex -10.7 30.8 66.9
vertex -7 34 67
endloop
endfacet
facet normal -0.5 -0.4 -0.8
outer loop
vertex 10 29.5 70.2
vertex 7.4 33.7 69.8
vertex 11.2 29.8 69.4
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex 12.3 11.8 62.3
vertex 7.2 8 62.1
vertex 9.8 13.5 62.7
endloop
endfacet
facet normal 0.8 -0.5 0.4
outer loop
vertex -11.1 30 70.2
vertex -13.2 25.5 69.3
vertex -9.5 32 69.4
endloop
endfacet
facet normal -0.5 0.2 0.8
outer loop
vertex 10.4 14 64.7
vertex 13.5 21.2 65.4
vertex 12.3 20.7 64.7
endloop
endfacet
facet normal -0.5 -0.3 -0.8
outer loop
vertex 11.3 27.8 67.4
vertex 7.7 33.8 67.3
vertex 12.6 27.6 66.7
endloop
endfacet
facet normal -0.4 -0.3 0.9
outer loop
vertex 12.7 27.2 68.4
vertex 7.8 32.2 68.2
vertex 11.9 26.2 67.7
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex -1 3.8 67.4
vertex 0 6 67.6
vertex 7.2 7.6 67.7
endloop
endfacet
facet normal -0.4 0.7 0.6
outer loop
vertex 5.8 10.3 67.6
vertex 9.1 12.6 67.1
vertex 2 9.2 66.7
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex -15.7 17.3 62.6
vertex -16.1 26.8 63.2
vertex -12.3 23.5 63.1
endloop
endfacet
facet normal -0.9 -0.4 0.2
outer loop
vertex 13.2 25.6 64
vertex 10.8 30.7 63.5
vertex 13.3 25.1 63.1
endloop
endfacet
facet normal 0.8 0.5 0.3
outer loop
vertex -11.8 16 70
vertex -10 13.5 69
vertex -12.7 18.1 69.1
endloop
endfacet
facet normal -0.2 -0.9 0.4
outer loop
vertex 0.1 36.1 67.6
vertex -1.4 36.1 66.9
vertex 6.4 34.6 66.6
endloop
endfacet
facet normal -0.4 -0.1 0.9
outer loop
vertex 11.2 27.9 65.1
vertex 12.3 20.7 64.7
vertex 13.5 21.2 65.4
endloop
endfacet
facet normal -0.6 -0.7 0.4
outer loop
vertex 7.7 33.8 67.3
vertex 6.4 34.6 66.6
vertex 12 29 66
endloop
endfacet
facet normal 0.3 0.6 -0.7
outer loop
vertex -3.7 9.8 64.8
vertex -8.1 12 64.8
vertex -7 12.5 65.7
endloop
endfacet
facet normal 1 -0.1 -0.1
outer loop
vertex 16.3 19.1 68.3
vertex 15.5 17.2 62.6
vertex 16.6 24.4 63
endloop
endfacet
facet normal -0.3 -0.9 0.1
outer loop
vertex 2.3 36.1 65.1
vertex 1.9 36.1 64.3
vertex 5.7 34.8 63.8
endloop
endfacet
facet normal -0.4 -0.2 -0.9
outer loop
vertex 7.7 33.8 67.3
vertex 11.3 27.8 67.4
vertex 6.4 33.2 67.9
endloop
endfacet
facet normal 0.1 -0.6 0.8
outer loop
vertex 1.9 36.1 64.3
vertex -4 35.6 64.4
vertex -3 34.8 63.7
endloop
endfacet
facet normal -1 0 -0.1
outer loop
vertex -16.2 18.8 68.3
vertex -16.1 26.8 63.2
vertex -15.7 17.3 62.6
endloop
endfacet
facet normal 0.3 -0.4 0.9
outer loop
vertex -10.7 28.9 63.4
vertex -6.7 33.2 63.7
vertex -10 31.9 64.4
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex 6 10.7 62.5
vertex 0 6.2 62
vertex 0.5 9.4 62.3
endloop
endfacet
facet normal 0.1 -1 -0.1
outer loop
vertex 2.3 36.1 65.1
vertex -4 35.6 64.4
vertex 1.9 36.1 64.3
endloop
endfacet
facet normal 0.9 0 0.4
outer loop
vertex -13.4 22.9 67.5
vertex -12.9 18.5 66.6
vertex -13.2 25.4 66.8
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex -10.7 28.9 63.4
vertex -16.1 26.8 63.2
vertex -12.7 33.3 63.5
endloop
endfacet
facet normal -0.6 -0.2 0.8
outer loop
vertex 12 29 66
vertex 11.2 27.9 65.1
vertex 13.5 21.2 65.4
endloop
endfacet
facet normal 0.1 0.9 0.3
outer loop
vertex -4.4 9.8 67.3
vertex 2 9.2 66.7
vertex -5.3 10.2 66.5
endloop
endfacet
facet normal -0.3 1 -0.1
outer loop
vertex -4.6 38.6 69.4
vertex 0 39.4 63.9
vertex -8 37.2 63.8
endloop
endfacet
facet normal -0.1 0.5 0.8
outer loop
vertex 3.2 9.2 69.5
vertex 4.6 11.1 68.5
vertex -0.3 10.3 68.3
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex 0 39.4 63.9
vertex 8.8 36.8 63.7
vertex 5.7 34.8 63.8
endloop
endfacet
facet normal 0.4 -0.6 0.7
outer loop
vertex -9.5 32 69.4
vertex -8.1 31.7 68.5
vertex -3.6 34.3 68.5
endloop
endfacet
facet normal 0.8 -0.4 0.4
outer loop
vertex -12 28.6 67.7
vertex -13.2 25.4 66.8
vertex -10.7 30.8 66.9
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex -6.7 33.2 63.7
vertex -8 37.2 63.8
vertex -3 34.8 63.7
endloop
endfacet
facet normal 0.9 0 0.4
outer loop
vertex -13.5 23.2 65
vertex -13.1 19.8 64.2
vertex -13.2 25.3 64.3
endloop
endfacet
facet normal 0.1 -0.6 0.8
outer loop
vertex -3.6 34.3 68.5
vertex 2 34.6 68.4
vertex 1.4 35.9 69.3
endloop
endfacet
facet normal -0.7 -0.6 0.5
outer loop
vertex 11.2 29.8 69.4
vertex 7.9 33.5 69
vertex 12.7 27.2 68.4
endloop
endfacet
facet normal 0.2 -0.6 0.7
outer loop
vertex -7 34 67
vertex -5.4 33.6 66
vertex -1.4 36.1 66.9
endloop
endfacet
facet normal 0.8 -0.4 0.4
outer loop
vertex -11.8 28.9 65.2
vertex -13.2 25.3 64.3
vertex -10 31.9 64.4
endloop
endfacet
facet normal 0.2 0.4 0.9
outer loop
vertex -4.8 9.8 69
vertex -3.5 10.8 68.2
vertex -7.9 13.1 68.2
endloop
endfacet
facet normal 0.1 0.7 -0.7
outer loop
vertex -0.3 10.3 68.3
vertex 0.5 9.2 67.4
vertex -4.4 9.8 67.3
endloop
endfacet
facet normal -0.6 -0.6 0.6
outer loop
vertex 9.7 35.8 71.2
vertex 14.5 30.3 70.9
vertex 12.8 34.5 73.2
endloop
endfacet
facet normal 0.5 -0.8 0.3
outer loop
vertex -6.8 34.1 70.2
vertex -9.5 32 69.4
vertex -4.5 35.2 69.4
endloop
endfacet
facet normal 0.6 0.8 -0.3
outer loop
vertex -3.3 9.8 62.3
vertex -11 15.4 62.5
vertex -7.9 13.4 63.2
endloop
endfacet
facet normal -0.2 -0.6 -0.7
outer loop
vertex 5.2 33.7 70.5
vertex 0.4 36 70.1
vertex 7.4 33.7 69.8
endloop
endfacet
facet normal 0.5 0 -0.9
outer loop
vertex -11.5 26.8 68.5
vertex -12.2 21.2 68.3
vertex -13.4 22.9 67.5
endloop
endfacet
facet normal -0.5 0 -0.9
outer loop
vertex 12.1 20.6 66.9
vertex 11.3 27.8 67.4
vertex 12.6 27.6 66.7
endloop
endfacet
facet normal 0.4 0 0.9
outer loop
vertex -11 17.3 63.3
vertex -12.4 24 63.6
vertex -13.1 19.8 64.2
endloop
endfacet
facet normal 0 0.9 0.5
outer loop
vertex 2.3 9.3 65
vertex 3.7 9.7 64.2
vertex -4.2 9.9 64
endloop
endfacet
facet normal -0.6 -0.7 0.4
outer loop
vertex 9.7 35.8 71.2
vertex 12.8 34.5 73.2
vertex 7.6 38.7 73.5
endloop
endfacet
facet normal -0.6 0.8 0.1
outer loop
vertex -4.6 38.6 69.4
vertex -8 37.2 63.8
vertex -13 32.8 69.1
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex -17.1 29.7 68.9
vertex -12.6 36.1 69.3
vertex -13 32.8 69.1
endloop
endfacet
facet normal 0 0.6 -0.8
outer loop
vertex -2.3 10.7 65.8
vertex 3.1 10.7 65.9
vertex 2.3 9.3 65
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex 15.9 27.1 68.7
vertex 17.9 27.9 68.8
vertex 16.3 19.1 68.3
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex -18.5 20.8 72.4
vertex -15.8 12.4 71.9
vertex -17.6 20.3 72.4
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex -18.5 20.8 72.4
vertex -17.6 20.3 72.4
vertex -16.7 28 72.8
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex -16 26.4 68.7
vertex -17.1 29.7 68.9
vertex -13 32.8 69.1
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex 17.9 27.9 68.8
vertex 18 18.1 68.2
vertex 16.3 19.1 68.3
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex 5.8 40.1 69.5
vertex 12.6 36.1 69.3
vertex 11.8 34.3 69.1
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex -10.2 7.1 67.6
vertex -12.7 12.1 67.9
vertex -7.2 7.6 67.7
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex -9.4 38.3 73.4
vertex -16.8 30.5 72.9
vertex -12.7 34.5 73.2
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex 0.4 3.8 71.5
vertex -9.8 7.6 71.7
vertex -8.6 5.8 71.6
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex 0 40.9 73.5
vertex -9.4 38.3 73.4
vertex -3.9 39.8 73.5
endloop
endfacet
facet normal -0.7 -0.1 0.7
outer loop
vertex 13.2 19.4 67.7
vertex 11.9 26.2 67.7
vertex 12.1 20.6 66.9
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex -3.9 40.8 69.5
vertex 5.8 40.1 69.5
vertex 4.6 38.4 69.4
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex -16.3 13.5 68
vertex -18.5 22 68.5
vertex -16.2 18.8 68.3
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex -18.5 22 68.5
vertex -17.1 29.7 68.9
vertex -16 26.4 68.7
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex 11.8 34.3 69.1
vertex 17.9 27.9 68.8
vertex 15.9 27.1 68.7
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex -16.2 18.8 68.3
vertex -18.5 22 68.5
vertex -16 26.4 68.7
endloop
endfacet
facet normal 0.4 0.1 -0.9
outer loop
vertex -12.4 23.8 65.7
vertex -10.9 16.6 65.5
vertex -13.5 23.2 65
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex 4.6 38.4 69.4
vertex -4.6 38.6 69.4
vertex -3.9 40.8 69.5
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex -9.7 9 69.7
vertex -2.7 6.1 69.6
vertex -1.4 8.9 69.7
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex 15.1 11.9 67.9
vertex 12.9 12.2 67.9
vertex 16.3 19.1 68.3
endloop
endfacet
facet normal 0.2 0.5 -0.8
outer loop
vertex -7 12.5 65.7
vertex -2.3 10.7 65.8
vertex -3.7 9.8 64.8
endloop
endfacet
facet normal -0.8 -0.3 0.6
outer loop
vertex 14.5 30.3 70.9
vertex 16.5 23.3 70.5
vertex 16.8 28 72.8
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex 15.1 11.9 67.9
vertex 9.5 6.5 67.6
vertex 12.9 12.2 67.9
endloop
endfacet
facet normal 0.6 0.3 0.8
outer loop
vertex -10.8 16.8 68.3
vertex -12.7 18.1 69.1
vertex -10 13.5 69
endloop
endfacet
facet normal -0.3 0.9 0.4
outer loop
vertex 4.8 6.6 69.6
vertex 1.9 4.7 71.5
vertex 9.8 7.6 71.7
endloop
endfacet
facet normal 0.6 0 0.8
outer loop
vertex -13.2 25.3 64.3
vertex -13.1 19.8 64.2
vertex -12.4 24 63.6
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex -1 3.8 67.4
vertex -10.2 7.1 67.6
vertex -7.2 7.6 67.7
endloop
endfacet
facet normal 0.9 -0.5 -0.1
outer loop
vertex 12.9 12.2 67.9
vertex 12.3 11.8 62.3
vertex 15.5 17.2 62.6
endloop
endfacet
facet normal -0.3 -0.7 -0.7
outer loop
vertex 0.1 36.1 67.6
vertex 6.4 33.2 67.9
vertex 2 34.6 68.4
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex 9.5 6.5 67.6
vertex -1 3.8 67.4
vertex 7.2 7.6 67.7
endloop
endfacet
facet normal -0.4 -0.4 0.8
outer loop
vertex 6.7 33 65.6
vertex 11.2 27.9 65.1
vertex 12 29 66
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex -2.7 6.1 69.6
vertex 4.8 6.6 69.6
vertex -1.4 8.9 69.7
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex 16.8 14.1 72
vertex 18.6 23.8 72.6
vertex 17.6 20.3 72.4
endloop
endfacet
facet normal 0.1 0.1 1
outer loop
vertex 4.8 6.6 69.6
vertex 3.2 9.2 69.5
vertex -1.4 8.9 69.7
endloop
endfacet
facet normal 0.5 -0.8 0.4
outer loop
vertex -11.1 34.6 71.2
vertex -3.9 39.8 73.5
vertex -12.7 34.5 73.2
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex 18 18.1 68.2
vertex 15.1 11.9 67.9
vertex 16.3 19.1 68.3
endloop
endfacet
facet normal 1 0 0.1
outer loop
vertex 16.3 19.1 68.3
vertex 16.6 24.4 63
vertex 15.9 27.1 68.7
endloop
endfacet
facet normal 0.2 0.4 0.9
outer loop
vertex -2.6 10.7 63.2
vertex -7.9 13.4 63.2
vertex -4.2 9.9 64
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex 0 6 67.6
vertex -1 3.8 67.4
vertex -7.2 7.6 67.7
endloop
endfacet
facet normal -0.4 0 -0.9
outer loop
vertex 13.2 25.6 64
vertex 12.4 22.4 64.4
vertex 11.2 27.9 65.1
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex 12.6 36.1 69.3
vertex 17.9 27.9 68.8
vertex 11.8 34.3 69.1
endloop
endfacet
facet normal -0.8 -0.6 -0.1
outer loop
vertex -12.7 12.1 67.9
vertex -15.7 17.3 62.6
vertex -9.4 9 62.2
endloop
endfacet
facet normal -0.3 0.9 0.2
outer loop
vertex 0 40.9 73.5
vertex -3.9 40.8 69.5
vertex -9.4 38.3 73.4
endloop
endfacet
facet normal -0.5 0.9 -0.1
outer loop
vertex -9.4 38.3 73.4
vertex -3.9 40.8 69.5
vertex -12.6 36.1 69.3
endloop
endfacet
facet normal -0.7 0.7 0.2
outer loop
vertex -9.4 38.3 73.4
vertex -12.6 36.1 69.3
vertex -16.8 30.5 72.9
endloop
endfacet
facet normal -0.8 0.6 -0.1
outer loop
vertex -16.8 30.5 72.9
vertex -12.6 36.1 69.3
vertex -17.1 29.7 68.9
endloop
endfacet
facet normal -1 0.2 0
outer loop
vertex -16.8 30.5 72.9
vertex -17.1 29.7 68.9
vertex -18.5 22 68.5
endloop
endfacet
facet normal -1 0.2 0.1
outer loop
vertex -16.8 30.5 72.9
vertex -18.5 22 68.5
vertex -18.5 20.8 72.4
endloop
endfacet
facet normal -1 -0.3 -0.1
outer loop
vertex -18.5 20.8 72.4
vertex -18.5 22 68.5
vertex -16.3 13.5 68
endloop
endfacet
facet normal -1 -0.3 0
outer loop
vertex -18.5 20.8 72.4
vertex -16.3 13.5 68
vertex -15.8 12.4 71.9
endloop
endfacet
facet normal -0.7 -0.7 -0.1
outer loop
vertex -15.8 12.4 71.9
vertex -16.3 13.5 68
vertex -10.2 7.1 67.6
endloop
endfacet
facet normal -0.7 -0.7 0
outer loop
vertex -15.8 12.4 71.9
vertex -10.2 7.1 67.6
vertex -8.6 5.8 71.6
endloop
endfacet
facet normal -0.3 -0.9 -0.2
outer loop
vertex -8.6 5.8 71.6
vertex -10.2 7.1 67.6
vertex -1 3.8 67.4
endloop
endfacet
facet normal -0.2 -1 0.1
outer loop
vertex -8.6 5.8 71.6
vertex -1 3.8 67.4
vertex 0.4 3.8 71.5
endloop
endfacet
facet normal 0.2 -1 -0.1
outer loop
vertex 0.4 3.8 71.5
vertex -1 3.8 67.4
vertex 9.5 6.2 71.6
endloop
endfacet
facet normal 0.2 -1 -0.1
outer loop
vertex 9.5 6.2 71.6
vertex -1 3.8 67.4
vertex 9.5 6.5 67.6
endloop
endfacet
facet normal 0.7 -0.7 -0.1
outer loop
vertex 9.5 6.2 71.6
vertex 9.5 6.5 67.6
vertex 15.1 11.9 67.9
endloop
endfacet
facet normal 0.7 -0.7 0.1
outer loop
vertex 9.5 6.2 71.6
vertex 15.1 11.9 67.9
vertex 16.8 14.1 72
endloop
endfacet
facet normal 0.9 -0.4 -0.1
outer loop
vertex 16.8 14.1 72
vertex 15.1 11.9 67.9
vertex 18 18.1 68.2
endloop
endfacet
facet normal 1 -0.2 0.1
outer loop
vertex 16.8 14.1 72
vertex 18 18.1 68.2
vertex 18.6 23.8 72.6
endloop
endfacet
facet normal 1 0 -0.1
outer loop
vertex 18.6 23.8 72.6
vertex 18 18.1 68.2
vertex 17.9 27.9 68.8
endloop
endfacet
facet normal 0.9 0.3 0.2
outer loop
vertex 18.6 23.8 72.6
vertex 17.9 27.9 68.8
vertex 14.7 33.8 73.1
endloop
endfacet
facet normal 0.8 0.5 -0.1
outer loop
vertex 14.7 33.8 73.1
vertex 17.9 27.9 68.8
vertex 12.6 36.1 69.3
endloop
endfacet
facet normal 0.6 0.8 0.2
outer loop
vertex 14.7 33.8 73.1
vertex 12.6 36.1 69.3
vertex 7.6 38.7 73.5
endloop
endfacet
facet normal 0.5 0.9 0.1
outer loop
vertex 7.6 38.7 73.5
vertex 12.6 36.1 69.3
vertex 5.8 40.1 69.5
endloop
endfacet
facet normal 0.3 0.9 0.2
outer loop
vertex 7.6 38.7 73.5
vertex 5.8 40.1 69.5
vertex 0 40.9 73.5
endloop
endfacet
facet normal 0.1 1 -0.1
outer loop
vertex 0 40.9 73.5
vertex 5.8 40.1 69.5
vertex -3.9 40.8 69.5
endloop
endfacet
facet normal 0.6 -0.4 0.7
outer loop
vertex -9.5 32 69.4
vertex -13.2 25.5 69.3
vertex -11.5 26.8 68.5
endloop
endfacet
facet normal 0.3 0.8 0.5
outer loop
vertex -2.7 6.1 69.6
vertex -9.8 7.6 71.7
vertex 0.4 3.8 71.5
endloop
endfacet
facet normal 0.5 0.4 -0.7
outer loop
vertex -10.8 16.8 68.3
vertex -7.9 13.1 68.2
vertex -12.3 17 67.4
endloop
endfacet
facet normal -0.7 0.4 0.6
outer loop
vertex 11.1 10.2 69.8
vertex 15.1 13.1 72
vertex 15.3 16.1 70.1
endloop
endfacet
facet normal 0.8 0.3 0.5
outer loop
vertex -14.5 14.5 70
vertex -17.6 20.3 72.4
vertex -15.1 13.1 72
endloop
endfacet
facet normal 0.2 -0.6 -0.7
outer loop
vertex -6.8 34.1 70.2
vertex 0.4 36 70.1
vertex -1.4 34.6 71
endloop
endfacet
facet normal 0.2 -0.7 -0.6
outer loop
vertex -3.6 34.3 68.5
vertex -7.5 33.9 67.7
vertex 0.1 36.1 67.6
endloop
endfacet
facet normal -0.1 0.5 0.9
outer loop
vertex 4.2 11.2 63.5
vertex -2.6 10.7 63.2
vertex 3.7 9.7 64.2
endloop
endfacet
facet normal -0.2 0.4 0.9
outer loop
vertex -2.7 6.1 69.6
vertex 0.4 3.8 71.5
vertex 1.9 4.7 71.5
endloop
endfacet
facet normal -0.1 0.7 0.7
outer loop
vertex -2.7 6.1 69.6
vertex 1.9 4.7 71.5
vertex 4.8 6.6 69.6
endloop
endfacet
facet normal -0.1 -1 0.2
outer loop
vertex 2.7 38.7 71.4
vertex 7.6 38.7 73.5
vertex -3.9 39.8 73.5
endloop
endfacet
facet normal 0.5 0.7 0.4
outer loop
vertex -7.7 11.4 69.8
vertex -4.8 9.8 69
vertex -10 13.5 69
endloop
endfacet
facet normal 0.7 -0.5 0.5
outer loop
vertex -11.1 34.6 71.2
vertex -12.7 34.5 73.2
vertex -15.3 28.7 70.8
endloop
endfacet
facet normal -0.8 -0.5 0.3
outer loop
vertex 14.5 30.3 70.9
vertex 16.8 28 72.8
vertex 12.8 34.5 73.2
endloop
endfacet
facet normal 0.8 -0.2 0.5
outer loop
vertex -15.3 28.7 70.8
vertex -16.7 28 72.8
vertex -16.5 21.5 70.4
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex -8 37.2 63.8
vertex 0 39.4 63.9
vertex -3 34.8 63.7
endloop
endfacet
facet normal 0.5 0.3 0.8
outer loop
vertex -11.6 18.3 66
vertex -9.4 12.8 66.9
vertex -7 12.5 65.7
endloop
endfacet
facet normal 0.1 0.7 -0.7
outer loop
vertex 2.3 9.3 65
vertex -3.7 9.8 64.8
vertex -2.3 10.7 65.8
endloop
endfacet
facet normal 0.4 -0.1 -0.9
outer loop
vertex -9.2 30.7 70.9
vertex -12.7 23.6 70.5
vertex -11.1 30 70.2
endloop
endfacet
facet normal -0.1 0.7 -0.7
outer loop
vertex 5.8 10.3 67.6
vertex 0.5 9.2 67.4
vertex 4.6 11.1 68.5
endloop
endfacet
facet normal 0.4 -0.1 -0.9
outer loop
vertex -9.5 30.5 66
vertex -12.4 23.8 65.7
vertex -11.8 28.9 65.2
endloop
endfacet
facet normal 0.4 0.3 0.9
outer loop
vertex -7.9 13.1 68.2
vertex -10.8 16.8 68.3
vertex -10 13.5 69
endloop
endfacet
facet normal -0.3 0.5 -0.8
outer loop
vertex 6 10.7 62.5
vertex 4.2 11.2 63.5
vertex 10.1 15.5 63.8
endloop
endfacet
facet normal -0.3 0.6 0.7
outer loop
vertex 2 9.2 66.7
vertex 9.1 12.6 67.1
vertex 3.1 10.7 65.9
endloop
endfacet
facet normal 0.5 -0.3 0.8
outer loop
vertex -8.1 31.7 68.5
vertex -9.5 32 69.4
vertex -11.5 26.8 68.5
endloop
endfacet
facet normal -0.4 0.1 0.9
outer loop
vertex 10.4 14 64.7
vertex 12.3 20.7 64.7
vertex 9 14.2 64.1
endloop
endfacet
facet normal 0.3 -0.5 0.8
outer loop
vertex -9.5 32 69.4
vertex -3.6 34.3 68.5
vertex -4.5 35.2 69.4
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex -16.8 30.5 72.9
vertex -16.7 28 72.8
vertex -12.7 34.5 73.2
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex 9.5 6.2 71.6
vertex 16.8 14.1 72
vertex 15.1 13.1 72
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -9.7 9 69.7
vertex -1.4 8.9 69.7
vertex -7.7 11.4 69.8
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex -12.6 36.1 69.3
vertex -3.9 40.8 69.5
vertex -4.6 38.6 69.4
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex -9.4 38.3 73.4
vertex -12.7 34.5 73.2
vertex -3.9 39.8 73.5
endloop
endfacet
facet normal -0.5 0.1 -0.8
outer loop
vertex 11.7 18.6 69.3
vertex 13.3 24.8 69
vertex 13.1 19.4 68.5
endloop
endfacet
facet normal -0.3 0.4 0.9
outer loop
vertex 8.7 13.8 68.8
vertex 4.6 11.1 68.5
vertex 8.4 11.8 69.7
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -14.5 14.5 70
vertex -9.7 9 69.7
vertex -11.8 16 70
endloop
endfacet
facet normal -0.1 -0.7 0.7
outer loop
vertex -1.4 36.1 66.9
vertex -0.2 35 65.9
vertex 6.4 34.6 66.6
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex -16.8 30.5 72.9
vertex -18.5 20.8 72.4
vertex -16.7 28 72.8
endloop
endfacet
facet normal 0.9 0.3 0
outer loop
vertex 15.9 27.1 68.7
vertex 16.6 24.4 63
vertex 14 31.6 63.4
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex 15.1 13.1 72
vertex 16.8 14.1 72
vertex 17.6 20.3 72.4
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex -10.2 7.1 67.6
vertex -16.3 13.5 68
vertex -12.7 12.1 67.9
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -11.8 16 70
vertex -9.7 9 69.7
vertex -7.7 11.4 69.8
endloop
endfacet
facet normal -0.1 -0.6 0.8
outer loop
vertex -0.2 35 65.9
vertex 6.7 33 65.6
vertex 6.4 34.6 66.6
endloop
endfacet
facet normal -0.9 0.3 0.4
outer loop
vertex 15.3 16.1 70.1
vertex 15.1 13.1 72
vertex 17.6 20.3 72.4
endloop
endfacet
facet normal 0.9 -0.4 0
outer loop
vertex 12.9 12.2 67.9
vertex 15.5 17.2 62.6
vertex 16.3 19.1 68.3
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -11.8 16 70
vertex -16.5 21.5 70.4
vertex -14.5 14.5 70
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex 4.6 38.4 69.4
vertex 5.8 40.1 69.5
vertex 11.8 34.3 69.1
endloop
endfacet
facet normal 0.8 0.2 0.6
outer loop
vertex -14.5 14.5 70
vertex -16.5 21.5 70.4
vertex -17.6 20.3 72.4
endloop
endfacet
facet normal 1 0 0
outer loop
vertex 15.6 -39.8 53
vertex 15.6 -39.8 48.7
vertex 15.6 -38.6 48.7
endloop
endfacet
facet normal 0 1 0.1
outer loop
vertex -15.5 -60.2 57.2
vertex 15.5 -61 55.8
vertex -15.5 -60.1 55.9
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex -15.3 -56.5 48.7
vertex -15.5 -56.6 48.7
vertex -15.3 -56.4 48.7
endloop
endfacet
facet normal 1 0 0
outer loop
vertex -14 -59.8 53
vertex -14 -56.4 48.7
vertex -14 -21 52.2
endloop
endfacet
facet normal 0 1 0
outer loop
vertex 15.5 -56.6 48.7
vertex 15.3 -56.6 48.7
vertex 15.5 -56.6 53
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 15.9 -60.6 59.1
vertex 17.1 -56.4 59.1
vertex -16.5 -56.4 59.4
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -14 -56.4 48.7
vertex -14 -56.5 48.7
vertex 13.9 -56.5 48.7
endloop
endfacet
facet normal -0.2 0 1
outer loop
vertex 15.3 -19.8 53
vertex 13.9 -19.8 52.7
vertex 15.6 -38.6 53
endloop
endfacet
facet normal 0 1 0
outer loop
vertex -16.5 -56.4 59.4
vertex 17.1 -56.4 59.1
vertex 15.5 -56.4 57.6
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex -16 -62.8 56.9
vertex 17 -62.6 48.7
vertex 16 -62.8 56.8
endloop
endfacet
facet normal -1 0 0
outer loop
vertex 13.9 -56.4 48.7
vertex 13.9 -56.5 48.7
vertex 13.9 -59.8 53
endloop
endfacet
facet normal -0.8 0 0.6
outer loop
vertex -17.5 -56.4 58
vertex -16.9 -60.5 58.6
vertex -16.5 -56.4 59.4
endloop
endfacet
facet normal -0.1 0 -1
outer loop
vertex 13.9 -56.4 48.7
vertex 13.9 -19.8 49
vertex 15.6 -38.6 48.7
endloop
endfacet
facet normal 0.5 -0.1 0.9
outer loop
vertex 17.1 -56.4 59.1
vertex 15.9 -60.6 59.1
vertex 16.9 -60.5 58.6
endloop
endfacet
facet normal -1 0 0
outer loop
vertex -14 -56.4 48.7
vertex -14 -59.8 48.7
vertex -14 -56.4 48.7
endloop
endfacet
facet normal -1 0 0
outer loop
vertex 15.5 -60.2 57.2
vertex 15.5 -56.4 57.6
vertex 15.5 -59.8 55.8
endloop
endfacet
facet normal 0 1 0.1
outer loop
vertex -14 -59.8 53
vertex -15.5 -60.1 55.9
vertex 13.9 -59.8 53
endloop
endfacet
facet normal -0.7 -0.5 0.5
outer loop
vertex -17.5 -61 57.3
vertex -16.9 -62.3 56.6
vertex -16.9 -60.5 58.6
endloop
endfacet
facet normal -1 0 0
outer loop
vertex 13.9 -19.8 49
vertex 13.9 -56.4 48.7
vertex 13.9 -21 49.7
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex 13.9 -56.5 48.7
vertex -14 -56.5 48.7
vertex -14 -56.4 48.7
endloop
endfacet
facet normal 0.1 0 -1
outer loop
vertex -13.9 -19.8 49.2
vertex -14 -56.4 48.7
vertex -15.6 -38.6 48.7
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex -14 -56.4 48.7
vertex -15.3 -56.4 48.7
vertex -15.7 -39.7 48.7
endloop
endfacet
facet normal -1 0 0
outer loop
vertex 13.9 -59.8 53
vertex 13.9 -19.8 52.7
vertex 13.9 -21 52.2
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex -14 -56.4 48.7
vertex 13.9 -56.4 48.7
vertex 13.9 -56.5 48.7
endloop
endfacet
facet normal 1 -0.1 0
outer loop
vertex 17.5 -61 57.3
vertex 17 -62.6 48.7
vertex 17.5 -56.4 48.7
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 15.3 -56.4 48.7
vertex 15.3 -56.5 48.7
vertex 15.5 -56.6 48.7
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex 15.6 -39.8 48.7
vertex 15.3 -56.4 48.7
vertex 13.9 -56.4 48.7
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex 13.9 -59.8 48.7
vertex -17.1 -62.6 48.7
vertex -14 -59.8 48.7
endloop
endfacet
facet normal 0 1 0
outer loop
vertex 15.5 -56.4 48.7
vertex 15.5 -56.4 57.6
vertex 17.1 -56.4 59.1
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex 15.5 -56.6 48.7
vertex 17 -62.6 48.7
vertex 13.9 -59.8 48.7
endloop
endfacet
facet normal -1 0 0
outer loop
vertex 15.3 -56.4 48.7
vertex 15.3 -56.6 48.7
vertex 15.3 -56.4 48.7
endloop
endfacet
facet normal -0.1 0 1
outer loop
vertex 13.9 -19.8 52.7
vertex 13.9 -59.8 53
vertex 15.6 -39.8 53
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -15.5 -56.6 48.7
vertex -15.3 -56.5 48.7
vertex -15.3 -56.4 48.7
endloop
endfacet
facet normal 0.9 -0.1 0.4
outer loop
vertex 17.1 -56.4 59.1
vertex 16.9 -60.5 58.6
vertex 17.5 -61 57.3
endloop
endfacet
facet normal -1 0 0
outer loop
vertex -15.5 -39 53
vertex -15.3 -19.8 48.7
vertex -15.6 -38.6 48.7
endloop
endfacet
facet normal 0.5 -0.9 0
outer loop
vertex 16 -62.8 56.8
vertex 17 -62.6 48.7
vertex 17 -62.3 56.6
endloop
endfacet
facet normal -1 0 0
outer loop
vertex 13.9 -59.8 53
vertex 13.9 -21 52.2
vertex 13.9 -56.4 48.7
endloop
endfacet
facet normal 0 1 0
outer loop
vertex -15.3 -56.6 48.7
vertex -15.5 -56.6 48.7
vertex -15.5 -56.6 53
endloop
endfacet
facet normal -1 0.1 -0.1
outer loop
vertex -15.9 -39.3 53
vertex -15.6 -38.6 48.7
vertex -15.7 -39.7 48.7
endloop
endfacet
facet normal 0.3 0 -0.9
outer loop
vertex -15.3 -19.8 48.7
vertex -13.9 -19.8 49.2
vertex -15.6 -38.6 48.7
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 13.9 -59.8 53
vertex 15.5 -59.8 53
vertex 15.5 -56.6 53
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 15.3 -56.4 48.7
vertex 15.3 -56.4 48.7
vertex 15.5 -56.4 48.7
endloop
endfacet
facet normal 1 0 0
outer loop
vertex 15.6 -38.6 48.7
vertex 15.3 -19.8 53
vertex 15.6 -38.6 53
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 15.3 -56.4 48.7
vertex 15.5 -56.6 48.7
vertex 15.5 -56.4 48.7
endloop
endfacet
facet normal 0 -0.4 0.9
outer loop
vertex -14 -21 52.2
vertex 13.9 -19.8 52.7
vertex -14 -19.8 52.8
endloop
endfacet
facet normal 0.5 -0.6 0.6
outer loop
vertex 16.9 -60.5 58.6
vertex 16 -62.8 56.8
vertex 17 -62.3 56.6
endloop
endfacet
facet normal 1 0 0
outer loop
vertex -14 -59.8 53
vertex -14 -59.8 48.7
vertex -14 -56.4 48.7
endloop
endfacet
facet normal -1 0 0
outer loop
vertex -15.3 -56.4 48.7
vertex -15.3 -56.6 48.7
vertex -15.5 -56.6 53
endloop
endfacet
facet normal 1 0 0
outer loop
vertex -15.3 -56.6 48.7
vertex -15.3 -56.4 48.7
vertex -15.3 -56.4 48.7
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex -14 -21 49.7
vertex 13.9 -21 49.7
vertex 13.9 -21 52.2
endloop
endfacet
facet normal -1 0 0
outer loop
vertex -15.5 -56.6 53
vertex -15.5 -39 53
vertex -15.3 -56.4 48.7
endloop
endfacet
facet normal 1 0 0
outer loop
vertex -14 -59.8 48.7
vertex -14 -56.5 48.7
vertex -14 -56.4 48.7
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -14 -56.4 48.7
vertex 13.9 -56.5 48.7
vertex 13.9 -56.4 48.7
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex 15.3 -56.6 48.7
vertex 15.5 -56.6 48.7
vertex 13.9 -59.8 48.7
endloop
endfacet
facet normal -0.5 -0.6 0.6
outer loop
vertex -16.9 -60.5 58.6
vertex -16.9 -62.3 56.6
vertex -16 -62.8 56.9
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -14 -56.4 48.7
vertex -14 -56.4 48.7
vertex 13.9 -56.4 48.7
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -15.5 -56.6 48.7
vertex -15.3 -56.4 48.7
vertex -15.5 -56.4 48.7
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -15.5 -56.4 48.7
vertex -15.3 -56.4 48.7
vertex -15.3 -56.4 48.7
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex -17.1 -62.6 48.7
vertex -17.5 -56.4 48.7
vertex -15.5 -56.6 48.7
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex 13.9 -56.5 48.7
vertex 15.3 -56.5 48.7
vertex 15.3 -56.6 48.7
endloop
endfacet
facet normal 0 -0.7 0.7
outer loop
vertex 15.9 -60.6 59.1
vertex -16 -60.6 59.1
vertex -16 -62.8 56.9
endloop
endfacet
facet normal -0.5 -0.9 0
outer loop
vertex -16.9 -62.3 56.6
vertex -17.1 -62.6 48.7
vertex -16 -62.8 56.9
endloop
endfacet
facet normal 0 -0.1 1
outer loop
vertex 15.9 -60.6 59.1
vertex -16.5 -56.4 59.4
vertex -16 -60.6 59.1
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex 13.9 -59.8 48.7
vertex 13.9 -56.5 48.7
vertex 15.3 -56.6 48.7
endloop
endfacet
facet normal -0.5 -0.6 0.6
outer loop
vertex -16.9 -60.5 58.6
vertex -16 -62.8 56.9
vertex -16 -60.6 59.1
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex 15.3 -56.5 48.7
vertex 13.9 -56.5 48.7
vertex 13.9 -56.4 48.7
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 15.5 -59.8 55.8
vertex -15.5 -60.1 55.9
vertex 15.5 -61 55.8
endloop
endfacet
facet normal 0 -0.5 -0.9
outer loop
vertex -13.9 -19.8 49.2
vertex 13.9 -19.8 49
vertex 13.9 -21 49.7
endloop
endfacet
facet normal 0 1 0
outer loop
vertex 17.5 -56.4 48.7
vertex 15.5 -56.4 48.7
vertex 17.1 -56.4 59.1
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex 15.6 -39.8 48.7
vertex 13.9 -56.4 48.7
vertex 15.6 -38.6 48.7
endloop
endfacet
facet normal 0 1 0
outer loop
vertex -15.5 -56.4 48.7
vertex -17.5 -56.4 58
vertex -15.5 -56.4 57.6
endloop
endfacet
facet normal 0.1 0 1
outer loop
vertex -14 -19.8 52.8
vertex -15.3 -19.8 53
vertex -15.5 -39 53
endloop
endfacet
facet normal -1 0 0
outer loop
vertex -15.5 -39 53
vertex -15.7 -39.7 48.7
vertex -15.3 -56.4 48.7
endloop
endfacet
facet normal 1 0 0
outer loop
vertex 15.3 -56.6 48.7
vertex 15.3 -56.5 48.7
vertex 15.3 -56.4 48.7
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex -14 -21 49.7
vertex 13.9 -21 52.2
vertex -14 -21 52.2
endloop
endfacet
facet normal -1 0 0
outer loop
vertex 15.5 -56.4 57.6
vertex 15.5 -56.6 53
vertex 15.5 -59.8 55.8
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex -14 -56.5 48.7
vertex -15.3 -56.5 48.7
vertex -14 -56.4 48.7
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex -15.5 -56.6 48.7
vertex -17.5 -56.4 48.7
vertex -15.3 -56.4 48.7
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex -14 -56.4 48.7
vertex -15.3 -56.5 48.7
vertex -15.3 -56.4 48.7
endloop
endfacet
facet normal 1 0 0
outer loop
vertex -15.5 -56.4 57.6
vertex -15.5 -60.1 55.9
vertex -15.5 -56.6 53
endloop
endfacet
facet normal -1 0 0
outer loop
vertex -15.5 -39 53
vertex -15.3 -19.8 53
vertex -15.3 -19.8 48.7
endloop
endfacet
facet normal 1 0 0
outer loop
vertex -14 -56.4 48.7
vertex -14 -21 49.7
vertex -14 -21 52.2
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -15.5 -39 53
vertex -15.5 -56.6 53
vertex -14 -59.8 53
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -15.5 -56.6 53
vertex -15.5 -59.8 53
vertex -14 -59.8 53
endloop
endfacet
facet normal 0.7 -0.5 0.5
outer loop
vertex 17.5 -61 57.3
vertex 16.9 -60.5 58.6
vertex 17 -62.3 56.6
endloop
endfacet
facet normal -1 0 0
outer loop
vertex 13.9 -56.5 48.7
vertex 13.9 -59.8 48.7
vertex 13.9 -59.8 53
endloop
endfacet
facet normal 0.9 -0.4 0
outer loop
vertex 17 -62.3 56.6
vertex 17 -62.6 48.7
vertex 17.5 -61 57.3
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex -15.5 -60.2 57.2
vertex 15.5 -56.4 57.6
vertex 15.5 -60.2 57.2
endloop
endfacet
facet normal 0.1 0 1
outer loop
vertex -14 -59.8 53
vertex -14 -19.8 52.8
vertex -15.5 -39 53
endloop
endfacet
facet normal -0.9 -0.1 0.4
outer loop
vertex -17.5 -56.4 58
vertex -17.5 -61 57.3
vertex -16.9 -60.5 58.6
endloop
endfacet
facet normal 0 1 0
outer loop
vertex -14 -19.8 52.8
vertex 13.9 -19.8 49
vertex -13.9 -19.8 49.2
endloop
endfacet
facet normal -0.9 -0.4 0
outer loop
vertex -17.5 -61 57.3
vertex -17.1 -62.6 48.7
vertex -16.9 -62.3 56.6
endloop
endfacet
facet normal 0 1 0
outer loop
vertex 15.3 -19.8 53
vertex 15.3 -19.8 48.7
vertex 13.9 -19.8 49
endloop
endfacet
facet normal 0 1 0
outer loop
vertex -14 -19.8 52.8
vertex 13.9 -19.8 52.7
vertex 13.9 -19.8 49
endloop
endfacet
facet normal 0 1 0
outer loop
vertex 13.9 -59.8 53
vertex 13.9 -59.8 48.7
vertex -14 -59.8 53
endloop
endfacet
facet normal 0.6 -0.8 0.1
outer loop
vertex -15.9 -39.3 53
vertex -15.7 -39.7 48.7
vertex -15.5 -39 53
endloop
endfacet
facet normal 0 1 0
outer loop
vertex 13.9 -19.8 52.7
vertex 15.3 -19.8 53
vertex 13.9 -19.8 49
endloop
endfacet
facet normal 0 1 0
outer loop
vertex -15.3 -19.8 48.7
vertex -15.3 -19.8 53
vertex -13.9 -19.8 49.2
endloop
endfacet
facet normal 0 -0.4 0.9
outer loop
vertex -14 -21 52.2
vertex 13.9 -21 52.2
vertex 13.9 -19.8 52.7
endloop
endfacet
facet normal 0.4 -0.6 0.6
outer loop
vertex 16.9 -60.5 58.6
vertex 15.9 -60.6 59.1
vertex 16 -62.8 56.8
endloop
endfacet
facet normal -0.5 -0.1 0.9
outer loop
vertex -16.5 -56.4 59.4
vertex -16.9 -60.5 58.6
vertex -16 -60.6 59.1
endloop
endfacet
facet normal 0 0.1 -1
outer loop
vertex -15.5 -60.2 57.2
vertex -15.5 -56.4 57.6
vertex 15.5 -56.4 57.6
endloop
endfacet
facet normal 1 0 0
outer loop
vertex 15.6 -38.6 48.7
vertex 15.3 -19.8 48.7
vertex 15.3 -19.8 53
endloop
endfacet
facet normal 1 0 0
outer loop
vertex -14 -19.8 52.8
vertex -14 -59.8 53
vertex -14 -21 52.2
endloop
endfacet
facet normal 1 0 0
outer loop
vertex -14 -56.4 48.7
vertex -13.9 -19.8 49.2
vertex -14 -21 49.7
endloop
endfacet
facet normal -0.2 0 1
outer loop
vertex 15.6 -38.6 53
vertex 13.9 -19.8 52.7
vertex 15.6 -39.8 53
endloop
endfacet
facet normal 1 0 0
outer loop
vertex -15.5 -56.6 48.7
vertex -15.5 -56.4 48.7
vertex -15.5 -56.6 53
endloop
endfacet
facet normal -1 0.2 0
outer loop
vertex 15.5 -56.4 57.6
vertex 15.5 -56.4 48.7
vertex 15.5 -56.6 53
endloop
endfacet
facet normal 1 0 0
outer loop
vertex -15.5 -56.4 57.6
vertex -15.5 -60.2 57.2
vertex -15.5 -60.1 55.9
endloop
endfacet
facet normal 1 0 0
outer loop
vertex -15.5 -60.1 55.9
vertex -15.5 -59.8 53
vertex -15.5 -56.6 53
endloop
endfacet
facet normal -1 0 0
outer loop
vertex 15.5 -56.4 48.7
vertex 15.5 -56.6 48.7
vertex 15.5 -56.6 53
endloop
endfacet
facet normal -1 0 0
outer loop
vertex -15.3 -56.4 48.7
vertex -15.3 -56.5 48.7
vertex -15.3 -56.6 48.7
endloop
endfacet
facet normal -1 0 0
outer loop
vertex 13.9 -21 52.2
vertex 13.9 -21 49.7
vertex 13.9 -56.4 48.7
endloop
endfacet
facet normal -1 0 0
outer loop
vertex 15.5 -56.6 53
vertex 15.5 -59.8 53
vertex 15.5 -59.8 55.8
endloop
endfacet
facet normal -1 -0.1 0
outer loop
vertex -17.1 -62.6 48.7
vertex -17.5 -61 57.3
vertex -17.5 -56.4 48.7
endloop
endfacet
facet normal -1 0 0
outer loop
vertex -17.5 -56.4 48.7
vertex -17.5 -61 57.3
vertex -17.5 -56.4 58
endloop
endfacet
facet normal -1 0 0
outer loop
vertex 15.5 -59.8 55.8
vertex 15.5 -61 55.8
vertex 15.5 -60.2 57.2
endloop
endfacet
facet normal 1 0.2 0
outer loop
vertex -15.5 -56.6 53
vertex -15.5 -56.4 48.7
vertex -15.5 -56.4 57.6
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex -15.6 -38.6 48.7
vertex -14 -56.4 48.7
vertex -15.7 -39.7 48.7
endloop
endfacet
facet normal 0 0.9 -0.5
outer loop
vertex -15.5 -60.2 57.2
vertex 15.5 -60.2 57.2
vertex 15.5 -61 55.8
endloop
endfacet
facet normal 0 1 0
outer loop
vertex 15.5 -59.8 55.8
vertex 15.5 -59.8 53
vertex 13.9 -59.8 53
endloop
endfacet
facet normal 0 1 0
outer loop
vertex 13.9 -59.8 48.7
vertex -14 -59.8 48.7
vertex -14 -59.8 53
endloop
endfacet
facet normal 0 1 0
outer loop
vertex -15.5 -60.1 55.9
vertex 15.5 -59.8 55.8
vertex 13.9 -59.8 53
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex -17.1 -62.6 48.7
vertex -15.5 -56.6 48.7
vertex -14 -59.8 48.7
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex -15.3 -56.6 48.7
vertex -15.3 -56.5 48.7
vertex -14 -56.5 48.7
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex -16 -62.8 56.9
vertex -17.1 -62.6 48.7
vertex 17 -62.6 48.7
endloop
endfacet
facet normal -0.6 0.8 0.1
outer loop
vertex -15.5 -39 53
vertex -15.6 -38.6 48.7
vertex -15.9 -39.3 53
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex -15.3 -56.6 48.7
vertex -14 -56.5 48.7
vertex -14 -59.8 48.7
endloop
endfacet
facet normal 0 -0.4 -0.9
outer loop
vertex -13.9 -19.8 49.2
vertex 13.9 -21 49.7
vertex -14 -21 49.7
endloop
endfacet
facet normal 0 1 0
outer loop
vertex 15.5 -56.4 57.6
vertex -15.5 -56.4 57.6
vertex -16.5 -56.4 59.4
endloop
endfacet
facet normal 1 0 0
outer loop
vertex 15.6 -39.8 53
vertex 15.5 -56.6 53
vertex 15.3 -56.4 48.7
endloop
endfacet
facet normal 0 1 0
outer loop
vertex -13.9 -19.8 49.2
vertex -15.3 -19.8 53
vertex -14 -19.8 52.8
endloop
endfacet
facet normal 1 0 0
outer loop
vertex 15.5 -56.6 53
vertex 15.3 -56.6 48.7
vertex 15.3 -56.4 48.7
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex -15.5 -56.6 48.7
vertex -15.3 -56.6 48.7
vertex -14 -59.8 48.7
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex 15.3 -56.5 48.7
vertex 13.9 -56.4 48.7
vertex 15.3 -56.4 48.7
endloop
endfacet
facet normal 1 0 0
outer loop
vertex 15.6 -39.8 53
vertex 15.6 -38.6 48.7
vertex 15.6 -38.6 53
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex 15.5 -56.6 48.7
vertex 15.3 -56.5 48.7
vertex 15.3 -56.4 48.7
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex 15.3 -56.4 48.7
vertex 17.5 -56.4 48.7
vertex 15.5 -56.6 48.7
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex 17.5 -56.4 48.7
vertex 17 -62.6 48.7
vertex 15.5 -56.6 48.7
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 13.9 -59.8 53
vertex 15.5 -56.6 53
vertex 15.6 -39.8 53
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex 17 -62.6 48.7
vertex -17.1 -62.6 48.7
vertex 13.9 -59.8 48.7
endloop
endfacet
facet normal 1 0.1 0
outer loop
vertex 17.5 -56.4 48.7
vertex 17.1 -56.4 59.1
vertex 17.5 -61 57.3
endloop
endfacet
facet normal 0 1 0.1
outer loop
vertex -14 -59.8 53
vertex -15.5 -59.8 53
vertex -15.5 -60.1 55.9
endloop
endfacet
facet normal 0 1 0
outer loop
vertex -15.5 -56.4 48.7
vertex -15.3 -56.4 48.7
vertex -17.5 -56.4 48.7
endloop
endfacet
facet normal -0.2 0 -1
outer loop
vertex 13.9 -19.8 49
vertex 15.3 -19.8 48.7
vertex 15.6 -38.6 48.7
endloop
endfacet
facet normal 0 1 0
outer loop
vertex 17.5 -56.4 48.7
vertex 15.3 -56.4 48.7
vertex 15.5 -56.4 48.7
endloop
endfacet
facet normal 1 0 0
outer loop
vertex 15.3 -56.4 48.7
vertex 15.6 -39.8 48.7
vertex 15.6 -39.8 53
endloop
endfacet
facet normal 0 1 0
outer loop
vertex -17.5 -56.4 48.7
vertex -17.5 -56.4 58
vertex -15.5 -56.4 48.7
endloop
endfacet
facet normal 0 1 0
outer loop
vertex -17.5 -56.4 58
vertex -16.5 -56.4 59.4
vertex -15.5 -56.4 57.6
endloop
endfacet
facet normal 0 -0.7 0.7
outer loop
vertex 15.9 -60.6 59.1
vertex -16 -62.8 56.9
vertex 16 -62.8 56.8
endloop
endfacet
facet normal 0.7 0.6 -0.2
outer loop
vertex -26.7 -5.7 27.3
vertex -25.1 -9 23.7
vertex -28 -5.7 23.5
endloop
endfacet
facet normal -0.9 0 -0.4
outer loop
vertex -21.4 -25.6 4.5
vertex -22.1 -24.8 6.2
vertex -21.4 -21.7 5
endloop
endfacet
facet normal 0.2 1 0
outer loop
vertex -19.6 -18.8 47.9
vertex -21.2 -18.6 48
vertex -20.3 -18.9 52.1
endloop
endfacet
facet normal 0.9 0.4 0.1
outer loop
vertex -22.1 -17.2 52.1
vertex -21.2 -18.6 48
vertex -21.9 -17.2 50.1
endloop
endfacet
facet normal 0.9 -0.5 0.1
outer loop
vertex -22.1 -17.2 52.1
vertex -21.9 -17.2 50.1
vertex -20.9 -15.6 47.9
endloop
endfacet
facet normal -0.9 0.4 0.1
outer loop
vertex -18.6 -17.6 52.1
vertex -18.6 -16.6 47.9
vertex -19.6 -18.8 47.9
endloop
endfacet
facet normal -0.6 0.8 -0.1
outer loop
vertex -18.6 -17.6 52.1
vertex -19.6 -18.8 47.9
vertex -20.3 -18.9 52.1
endloop
endfacet
facet normal 1 0 0
outer loop
vertex -17.5 -12.9 47
vertex -17.5 -32.5 52.1
vertex -17.5 -34.2 47.1
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -18.6 -28.8 52.1
vertex -18.6 -17.6 52.1
vertex -20.3 -18.9 52.1
endloop
endfacet
facet normal -0.6 -0.2 0.8
outer loop
vertex -24.9 -5.7 29.7
vertex -26.8 -5.7 28.3
vertex -26.2 -8.3 28.1
endloop
endfacet
facet normal -0.8 0.5 -0.2
outer loop
vertex -20.3 -20.1 6.4
vertex -20.2 -20.2 5.7
vertex -21.6 -22.4 5.8
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -19.8 -30.9 52.1
vertex -21.6 -30.1 52.1
vertex -22.9 -32.4 52.1
endloop
endfacet
facet normal -0.7 0.7 0
outer loop
vertex -28.9 -43.7 40.4
vertex -28.9 -43.7 42.1
vertex -26.4 -41.4 39.8
endloop
endfacet
facet normal 0 -0.7 -0.7
outer loop
vertex -28.6 -43.3 23.9
vertex -26.5 -41.2 21.6
vertex -26.6 -43.1 23.8
endloop
endfacet
facet normal -1 0.3 0.1
outer loop
vertex -25.1 -37.6 37.3
vertex -26.4 -38.1 23.1
vertex -26.6 -41.1 30.9
endloop
endfacet
facet normal -0.9 0.1 -0.3
outer loop
vertex -21.9 -29.5 49.6
vertex -21.5 -34.1 47.6
vertex -22.9 -32.4 52.1
endloop
endfacet
facet normal 1 0 0
outer loop
vertex -9 -29.2 0
vertex -9 -17.2 0
vertex -9 -17.2 1.8
endloop
endfacet
facet normal 0.7 0.1 0.7
outer loop
vertex -23.6 -13.7 23.5
vertex -23.2 -9 22.5
vertex -23.9 -11.3 23.6
endloop
endfacet
facet normal -0.9 0 -0.5
outer loop
vertex -22.1 -24.8 6.2
vertex -22.4 -25.6 6.8
vertex -22.8 -22.5 7.3
endloop
endfacet
facet normal -0.9 0 -0.4
outer loop
vertex -23 -14 52.1
vertex -20.9 -15.6 47.9
vertex -21.9 -17.2 50.1
endloop
endfacet
facet normal -1 0 -0.1
outer loop
vertex -24.9 -9.1 22.2
vertex -25 -5.7 22.6
vertex -23.5 -17.1 9.1
endloop
endfacet
facet normal 0 -1 0.3
outer loop
vertex -22.9 -32.4 52.1
vertex -17.5 -34.2 47.1
vertex -17.5 -32.5 52.1
endloop
endfacet
facet normal -0.9 0.1 -0.5
outer loop
vertex -22.8 -22.5 7.3
vertex -23.5 -17.1 9.1
vertex -22.5 -17.2 7.5
endloop
endfacet
facet normal 0.8 0.5 0.2
outer loop
vertex -18.7 -27.7 6
vertex -18.5 -27.6 5.1
vertex -19.5 -25.7 4.6
endloop
endfacet
facet normal 0.9 0.4 -0.1
outer loop
vertex -23.9 -11.3 23.6
vertex -24.2 -8.9 28
vertex -23 -11.3 29.6
endloop
endfacet
facet normal 0 0.8 -0.6
outer loop
vertex -25 -5.7 22.6
vertex -21.7 -17.2 9
vertex -23.5 -17.1 9.1
endloop
endfacet
facet normal 0.6 0 0.8
outer loop
vertex -20.8 -22.7 7.1
vertex -21.5 -29.2 7.3
vertex -20.4 -25.3 6.6
endloop
endfacet
facet normal -0.4 -0.1 0.9
outer loop
vertex -26.2 -8.3 28.1
vertex -26.8 -5.7 28.3
vertex -28.6 -5.7 27.4
endloop
endfacet
facet normal 0.1 0.9 0.4
outer loop
vertex -28 -5.7 23.5
vertex -23.1 -5.8 22.4
vertex -25 -5.7 22.6
endloop
endfacet
facet normal 0.1 0.2 1
outer loop
vertex -26.3 -7.3 23.6
vertex -28 -5.7 23.5
vertex -25.1 -9 23.7
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex -27.2 -5.7 28.1
vertex -26.8 -5.7 28.3
vertex -26.7 -5.7 28.3
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -19.6 -18.8 47.9
vertex -20.9 -15.6 47.9
vertex -21.2 -18.6 48
endloop
endfacet
facet normal -1 0.1 0.1
outer loop
vertex -25.1 -37.6 37.3
vertex -24.2 -36.3 44.9
vertex -26.4 -38.1 23.1
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -18.9 -30.3 47.9
vertex -19.2 -27.8 47.9
vertex -21.4 -30.5 47.9
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -19.2 -27.8 47.9
vertex -21.3 -27.9 47.9
vertex -21.4 -30.5 47.9
endloop
endfacet
facet normal 0.6 0.1 -0.8
outer loop
vertex -19.3 -20.6 5
vertex -18.4 -17.2 6.2
vertex -18.3 -20.1 5.7
endloop
endfacet
facet normal -1 0.2 0
outer loop
vertex -25.1 -37.6 37.3
vertex -26 -41.8 38.5
vertex -25.4 -39.3 39.6
endloop
endfacet
facet normal -0.7 -0.6 0.5
outer loop
vertex -26.5 -9.2 26.1
vertex -28.6 -5.7 27.4
vertex -29.1 -5.7 26.7
endloop
endfacet
facet normal -0.8 -0.1 0.6
outer loop
vertex -20.2 -20.2 5.7
vertex -20.3 -17.2 6.1
vertex -21.2 -17.2 5
endloop
endfacet
facet normal -1 0 0.1
outer loop
vertex -24.2 -36.3 44.9
vertex -23.3 -15 44.7
vertex -26.4 -38.1 23.1
endloop
endfacet
facet normal -1 0 -0.3
outer loop
vertex -21.5 -34.1 47.6
vertex -21.9 -29.5 49.6
vertex -21.4 -30.5 47.9
endloop
endfacet
facet normal 1 0 0
outer loop
vertex -17.5 -12.9 47
vertex -17.5 -14 52.1
vertex -17.5 -32.5 52.1
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex -26.7 -43.7 31.5
vertex -24.2 -43.7 38.3
vertex -26 -43.7 38.2
endloop
endfacet
facet normal 0 -1 -0.1
outer loop
vertex -28.6 -43.3 23.9
vertex -26.9 -43.7 30.5
vertex -28.8 -43.7 30.4
endloop
endfacet
facet normal 0.5 -0.1 0.9
outer loop
vertex -18.4 -17.2 6.2
vertex -20.8 -17.2 7.6
vertex -20.8 -22.7 7.1
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex -9 -29.2 0
vertex -17.6 -17.2 0
vertex -9 -17.2 0
endloop
endfacet
facet normal -0.7 -0.6 0.3
outer loop
vertex -26.2 -8.3 28.1
vertex -28.6 -5.7 27.4
vertex -26.5 -9.2 26.1
endloop
endfacet
facet normal -0.7 0 -0.7
outer loop
vertex -18.1 -29.2 0
vertex -21.5 -29.2 3.8
vertex -20.9 -17.2 3.7
endloop
endfacet
facet normal 1 0.1 -0.1
outer loop
vertex -21.9 -29.5 49.6
vertex -21.7 -28.3 52.1
vertex -21.6 -30.1 52.1
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -22.9 -32.4 52.1
vertex -17.5 -32.5 52.1
vertex -19.8 -30.9 52.1
endloop
endfacet
facet normal -0.4 0.3 0.8
outer loop
vertex -27.4 -42.2 30.6
vertex -28.8 -43.7 30.4
vertex -26.7 -43.7 31.5
endloop
endfacet
facet normal 0.4 0 -0.9
outer loop
vertex -19.1 -12.6 45.8
vertex -18.9 -34.7 46.5
vertex -22.4 -36.3 44.9
endloop
endfacet
facet normal 0.5 0 -0.9
outer loop
vertex -18.4 -12.8 46.6
vertex -17.5 -12.9 47
vertex -17.5 -34.2 47.1
endloop
endfacet
facet normal -0.7 -0.7 0.1
outer loop
vertex -29.1 -5.7 26.7
vertex -29.7 -5.7 23.6
vertex -27 -8.7 23.6
endloop
endfacet
facet normal 1 -0.2 -0.1
outer loop
vertex -22.4 -36.3 44.9
vertex -23.3 -39.3 43.1
vertex -23.6 -39.5 39.9
endloop
endfacet
facet normal 0.8 0 -0.6
outer loop
vertex -23 -11.3 29.6
vertex -24.2 -8.9 28
vertex -23.2 -5.8 29.9
endloop
endfacet
facet normal -0.9 0 -0.4
outer loop
vertex -21.2 -18.6 48
vertex -21.3 -27.9 47.9
vertex -23 -23.2 52.1
endloop
endfacet
facet normal 1 0 0.1
outer loop
vertex -21.7 -17.2 9
vertex -23.2 -9 22.5
vertex -23.6 -13.7 23.5
endloop
endfacet
facet normal 1 0 -0.1
outer loop
vertex -21.5 -14.8 44.7
vertex -23.6 -13.7 23.5
vertex -23 -11.3 29.6
endloop
endfacet
facet normal 0.8 0.5 0.2
outer loop
vertex -20.4 -25.3 6.6
vertex -18.7 -27.7 6
vertex -19.5 -25.7 4.6
endloop
endfacet
facet normal 1 -0.2 -0.1
outer loop
vertex -24.8 -41.2 31
vertex -25.2 -40.7 22.7
vertex -24.7 -38.4 22.9
endloop
endfacet
facet normal -0.8 -0.1 -0.6
outer loop
vertex -25.6 -11.6 23.6
vertex -25.4 -9.7 23
vertex -24.9 -9.1 22.2
endloop
endfacet
facet normal -0.8 0.1 0.6
outer loop
vertex -25.4 -7.6 29.2
vertex -26.2 -8.3 28.1
vertex -24.7 -9.5 30.2
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -18.6 -28.8 52.1
vertex -20.3 -18.9 52.1
vertex -20 -27.6 52.1
endloop
endfacet
facet normal -0.8 0 0.6
outer loop
vertex -24.7 -9.5 30.2
vertex -24.9 -5.7 29.7
vertex -25.4 -7.6 29.2
endloop
endfacet
facet normal 0 1 0
outer loop
vertex -22.5 -17.2 7.5
vertex -23.5 -17.1 9.1
vertex -21.7 -17.2 9
endloop
endfacet
facet normal -0.9 0 -0.4
outer loop
vertex -22.9 -32.4 52.1
vertex -23 -23.2 52.1
vertex -21.9 -29.5 49.6
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex -23.4 -29.2 7.3
vertex -20.1 -29.2 5.3
vertex -21.5 -29.2 7.3
endloop
endfacet
facet normal 0.9 0 -0.3
outer loop
vertex -23 -11.3 29.6
vertex -23.2 -5.8 29.9
vertex -22.3 -5.7 32.1
endloop
endfacet
facet normal -0.8 0.5 0.1
outer loop
vertex -26.6 -41.1 30.9
vertex -27 -40.8 22.9
vertex -28.6 -43.3 23.9
endloop
endfacet
facet normal -1 -0.1 0.1
outer loop
vertex -25.4 -13.6 23.5
vertex -23.3 -15 44.7
vertex -25 -11.3 28.9
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex -26.9 -43.7 30.5
vertex -24.9 -43.7 31.5
vertex -26.7 -43.7 31.5
endloop
endfacet
facet normal -0.9 0 -0.4
outer loop
vertex -20.5 -12.9 46.9
vertex -21.5 -34.1 47.6
vertex -21.2 -18.6 48
endloop
endfacet
facet normal -0.4 0.1 0.9
outer loop
vertex -21.4 -25.6 4.5
vertex -20.1 -29.2 5.3
vertex -20.1 -27.7 5.2
endloop
endfacet
facet normal 0.8 -0.5 0.4
outer loop
vertex -18.3 -20.1 5.7
vertex -20.8 -22.7 7.1
vertex -19.7 -22.5 5.3
endloop
endfacet
facet normal 0 1 0
outer loop
vertex -20.8 -17.2 7.6
vertex -18.4 -17.2 6.2
vertex -20.7 -17.2 6.8
endloop
endfacet
facet normal -0.4 0.1 -0.9
outer loop
vertex -20.7 -17.2 6.8
vertex -20.3 -20.1 6.4
vertex -22.8 -22.5 7.3
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -20 -27.6 52.1
vertex -20.3 -18.9 52.1
vertex -23 -23.2 52.1
endloop
endfacet
facet normal 0 1 0.2
outer loop
vertex -17.5 -12.9 47
vertex -20.9 -13.4 48.5
vertex -17.5 -14 52.1
endloop
endfacet
facet normal -1 0 -0.3
outer loop
vertex -20.9 -15.6 47.9
vertex -20.9 -13.4 48.5
vertex -20.5 -12.9 46.9
endloop
endfacet
facet normal -1 0.3 0.1
outer loop
vertex -25 -39.1 43.2
vertex -25.1 -37.6 37.3
vertex -25.4 -39.3 39.6
endloop
endfacet
facet normal 0 -0.7 0.7
outer loop
vertex -21.9 -35 46.2
vertex -24.2 -36.3 44.9
vertex -22.4 -36.3 44.9
endloop
endfacet
facet normal 0 1 0
outer loop
vertex -27.2 -5.7 28.1
vertex -26.8 -5.7 28.3
vertex -26.7 -5.7 27.3
endloop
endfacet
facet normal 0 1 0
outer loop
vertex -26.8 -5.7 28.3
vertex -24.9 -5.7 29.7
vertex -26.7 -5.7 27.3
endloop
endfacet
facet normal -1 0 -0.2
outer loop
vertex -20.2 -20.2 5.7
vertex -20.3 -20.1 6.4
vertex -20.3 -17.2 6.1
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex -21.5 -29.2 3.8
vertex -18.1 -29.2 0
vertex -19.7 -29.2 4
endloop
endfacet
facet normal -0.8 0.5 0.2
outer loop
vertex -21.4 -21.7 5
vertex -21.6 -22.4 5.8
vertex -20.2 -20.2 5.7
endloop
endfacet
facet normal 0 -0.5 0.9
outer loop
vertex -24.2 -36.3 44.9
vertex -25 -39.1 43.2
vertex -23.3 -39.3 43.1
endloop
endfacet
facet normal -0.8 0.4 -0.4
outer loop
vertex -26.4 -41.4 39.8
vertex -25.4 -39.3 39.6
vertex -26 -41.8 38.5
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex -24.9 -43.7 31.5
vertex -24.2 -43.7 38.3
vertex -26.7 -43.7 31.5
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex -9 -29.2 0
vertex -18.1 -29.2 0
vertex -17.6 -17.2 0
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex -20.1 -29.2 5.3
vertex -19.7 -29.2 4
vertex -18.3 -29.2 5.2
endloop
endfacet
facet normal -1 0 0.3
outer loop
vertex -24.1 -5.7 32.1
vertex -24.9 -5.7 29.7
vertex -24.7 -9.5 30.2
endloop
endfacet
facet normal 0.6 -0.8 -0.1
outer loop
vertex -20.9 -15.6 47.9
vertex -19.9 -15.5 52.1
vertex -22.1 -17.2 52.1
endloop
endfacet
facet normal 0.6 0.3 -0.8
outer loop
vertex -23.2 -5.8 29.9
vertex -24.2 -8.9 28
vertex -26.7 -5.7 27.3
endloop
endfacet
facet normal 0.5 -0.3 0.8
outer loop
vertex -21.5 -29.2 7.3
vertex -18.3 -29.2 5.2
vertex -18.7 -27.7 6
endloop
endfacet
facet normal -0.9 0 -0.5
outer loop
vertex -20.3 -20.1 6.4
vertex -20.7 -17.2 6.8
vertex -20.3 -17.2 6.1
endloop
endfacet
facet normal 0.8 0 0.6
outer loop
vertex -19.4 -17.2 4.6
vertex -18.1 -29.2 1.8
vertex -17.6 -17.2 1.8
endloop
endfacet
facet normal -1 0.2 0.1
outer loop
vertex -25 -39.1 43.2
vertex -24.2 -36.3 44.9
vertex -25.1 -37.6 37.3
endloop
endfacet
facet normal -0.6 0.1 -0.8
outer loop
vertex -22.4 -25.6 6.8
vertex -23.4 -29.2 7.3
vertex -22.8 -22.5 7.3
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex -21.5 -29.2 3.8
vertex -19.7 -29.2 4
vertex -20.1 -29.2 5.3
endloop
endfacet
facet normal -0.9 0.5 0.1
outer loop
vertex -26.4 -41.4 39.8
vertex -25 -39.1 43.2
vertex -25.4 -39.3 39.6
endloop
endfacet
facet normal 0.8 0.6 -0.2
outer loop
vertex -26.7 -5.7 27.3
vertex -24.2 -8.9 28
vertex -25.1 -9 23.7
endloop
endfacet
facet normal -0.8 0.3 -0.4
outer loop
vertex -27 -40.8 22.9
vertex -26.5 -41.2 21.6
vertex -28.6 -43.3 23.9
endloop
endfacet
facet normal -1 0 0.1
outer loop
vertex -21.4 -30.5 47.9
vertex -21.3 -27.9 47.9
vertex -21.5 -34.1 47.6
endloop
endfacet
facet normal 0 1 0
outer loop
vertex -21.2 -17.2 5
vertex -19.4 -17.2 4.6
vertex -20.9 -17.2 3.7
endloop
endfacet
facet normal 0.2 0.1 1
outer loop
vertex -18.8 -20.2 6.6
vertex -18.4 -17.2 6.2
vertex -20.8 -22.7 7.1
endloop
endfacet
facet normal 0 -0.7 -0.7
outer loop
vertex -24 -40.4 20.7
vertex -26.6 -43.1 23.8
vertex -26.5 -41.2 21.6
endloop
endfacet
facet normal -1 0.1 0.3
outer loop
vertex -21.6 -26.2 46.2
vertex -20.5 -12.9 46.9
vertex -20.8 -12.6 45.7
endloop
endfacet
facet normal 0 -0.5 0.9
outer loop
vertex -22.4 -36.3 44.9
vertex -24.2 -36.3 44.9
vertex -23.3 -39.3 43.1
endloop
endfacet
facet normal 0 1 0
outer loop
vertex -20.3 -17.2 6.1
vertex -20.7 -17.2 6.8
vertex -18.4 -17.2 6.2
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex -28.9 -43.7 40.4
vertex -26 -43.7 38.2
vertex -27.1 -43.7 40.4
endloop
endfacet
facet normal -0.3 -0.1 -1
outer loop
vertex -19.7 -22.5 5.3
vertex -19.4 -17.2 4.6
vertex -19.3 -20.6 5
endloop
endfacet
facet normal 0.8 0 -0.6
outer loop
vertex -18.9 -34.7 46.5
vertex -19.1 -12.6 45.8
vertex -18.4 -12.8 46.6
endloop
endfacet
facet normal 0.7 0.7 -0.1
outer loop
vertex -21.2 -18.6 48
vertex -22.1 -17.2 52.1
vertex -20.3 -18.9 52.1
endloop
endfacet
facet normal 0 1 0
outer loop
vertex -24.1 -5.7 32.1
vertex -22.3 -5.7 32.1
vertex -23.2 -5.8 29.9
endloop
endfacet
facet normal 0.4 0.9 -0.1
outer loop
vertex -21.4 -30.5 47.9
vertex -21.6 -30.1 52.1
vertex -19.8 -30.9 52.1
endloop
endfacet
facet normal -0.7 0.5 -0.5
outer loop
vertex -21.6 -22.4 5.8
vertex -22.8 -22.5 7.3
vertex -20.3 -20.1 6.4
endloop
endfacet
facet normal 1 -0.2 -0.1
outer loop
vertex -25.2 -40.7 22.7
vertex -24.5 -37.4 22.3
vertex -24.7 -38.4 22.9
endloop
endfacet
facet normal 1 -0.1 -0.1
outer loop
vertex -21.3 -12.2 44.5
vertex -21.5 -14.8 44.7
vertex -23 -11.3 29.6
endloop
endfacet
facet normal -0.9 0.2 -0.3
outer loop
vertex -26.5 -41.2 21.6
vertex -26.4 -38.1 23.1
vertex -25.5 -39.6 19.7
endloop
endfacet
facet normal 0.9 0 0.5
outer loop
vertex -20.4 -25.3 6.6
vertex -19.7 -22.5 5.3
vertex -20.8 -22.7 7.1
endloop
endfacet
facet normal 0.6 0 0.8
outer loop
vertex -24.1 -8.2 23.1
vertex -23.2 -9 22.5
vertex -23.1 -5.8 22.4
endloop
endfacet
facet normal -0.8 -0.4 -0.4
outer loop
vertex -20.5 -27.8 6
vertex -22.1 -24.8 6.2
vertex -20.1 -27.7 5.2
endloop
endfacet
facet normal -0.1 1 0.2
outer loop
vertex -27.2 -5.7 28.1
vertex -28.6 -5.7 27.4
vertex -26.8 -5.7 28.3
endloop
endfacet
facet normal 0.9 0.4 0
outer loop
vertex -21.4 -30.5 47.9
vertex -21.9 -29.5 49.6
vertex -21.6 -30.1 52.1
endloop
endfacet
facet normal -1 -0.1 0.1
outer loop
vertex -25 -11.3 28.9
vertex -25.6 -11.6 23.6
vertex -25.4 -13.6 23.5
endloop
endfacet
facet normal -0.5 0 0.8
outer loop
vertex -23.3 -15 44.7
vertex -24.2 -36.3 44.9
vertex -21.6 -26.2 46.2
endloop
endfacet
facet normal 0.4 -0.9 0
outer loop
vertex -21.3 -27.9 47.9
vertex -20 -27.6 52.1
vertex -21.7 -28.3 52.1
endloop
endfacet
facet normal 1 0 0.2
outer loop
vertex -19.4 -17.2 4.6
vertex -19.7 -22.5 5.3
vertex -19.7 -29.2 4
endloop
endfacet
facet normal -1 0 0.1
outer loop
vertex -21.3 -27.9 47.9
vertex -21.2 -18.6 48
vertex -21.5 -34.1 47.6
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -22.1 -17.2 52.1
vertex -23 -23.2 52.1
vertex -20.3 -18.9 52.1
endloop
endfacet
facet normal 0.8 -0.6 -0.1
outer loop
vertex -25.2 -40.7 22.7
vertex -24.8 -41.2 31
vertex -26.9 -43.7 30.5
endloop
endfacet
facet normal -0.8 -0.6 0.1
outer loop
vertex -26.5 -9.2 26.1
vertex -29.1 -5.7 26.7
vertex -27 -8.7 23.6
endloop
endfacet
facet normal -1 0 0.1
outer loop
vertex -23.3 -15 44.7
vertex -25.4 -13.6 23.5
vertex -26.4 -38.1 23.1
endloop
endfacet
facet normal 1 0 -0.1
outer loop
vertex -23.6 -13.7 23.5
vertex -21.5 -14.8 44.7
vertex -22.4 -36.3 44.9
endloop
endfacet
facet normal 1 0 0
outer loop
vertex -9 -29.2 0
vertex -9 -17.2 1.8
vertex -9 -29.2 1.8
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex -18.1 -29.2 0
vertex -9 -29.2 1.8
vertex -18.1 -29.2 1.8
endloop
endfacet
facet normal 0.3 0.4 0.9
outer loop
vertex -24.1 -8.2 23.1
vertex -28 -5.7 23.5
vertex -26.3 -7.3 23.6
endloop
endfacet
facet normal 0 1 0
outer loop
vertex -19.4 -17.2 4.6
vertex -17.6 -17.2 1.8
vertex -20.9 -17.2 3.7
endloop
endfacet
facet normal -0.8 -0.5 -0.1
outer loop
vertex -20.1 -27.7 5.2
vertex -22.1 -24.8 6.2
vertex -21.4 -25.6 4.5
endloop
endfacet
facet normal 0 -0.8 0.5
outer loop
vertex -21.5 -34.1 47.6
vertex -21.9 -35 46.2
vertex -18.9 -34.7 46.5
endloop
endfacet
facet normal 0.6 0.2 0.7
outer loop
vertex -23.2 -9 22.5
vertex -24.1 -8.2 23.1
vertex -23.9 -11.3 23.6
endloop
endfacet
facet normal -0.9 0 -0.5
outer loop
vertex -23 -23.2 52.1
vertex -23 -14 52.1
vertex -21.9 -17.2 50.1
endloop
endfacet
facet normal 0.9 -0.4 -0.1
outer loop
vertex -24.5 -41.4 39.6
vertex -23.6 -39.5 39.9
vertex -23.3 -39.3 43.1
endloop
endfacet
facet normal 0.2 0.2 1
outer loop
vertex -23.1 -5.8 22.4
vertex -28 -5.7 23.5
vertex -24.1 -8.2 23.1
endloop
endfacet
facet normal 0.5 -0.1 -0.9
outer loop
vertex -21.5 -14.8 44.7
vertex -21.3 -12.2 44.5
vertex -19.1 -12.6 45.8
endloop
endfacet
facet normal 0 1 0
outer loop
vertex -20.3 -17.2 6.1
vertex -19.4 -17.2 4.6
vertex -21.2 -17.2 5
endloop
endfacet
facet normal -0.8 0.1 -0.6
outer loop
vertex -22.8 -22.5 7.3
vertex -21.6 -22.4 5.8
vertex -22.1 -24.8 6.2
endloop
endfacet
facet normal 0 -0.9 0.4
outer loop
vertex -17.5 -34.2 47.1
vertex -22.9 -32.4 52.1
vertex -21.5 -34.1 47.6
endloop
endfacet
facet normal -0.3 0.2 -0.9
outer loop
vertex -19.7 -22.5 5.3
vertex -19.5 -25.7 4.6
vertex -19.7 -29.2 4
endloop
endfacet
facet normal 0 1 0
outer loop
vertex -18.4 -17.2 6.2
vertex -19.4 -17.2 4.6
vertex -20.3 -17.2 6.1
endloop
endfacet
facet normal 0 1 0
outer loop
vertex -29.1 -5.7 26.7
vertex -28.6 -5.7 27.4
vertex -26.7 -5.7 27.3
endloop
endfacet
facet normal -0.8 -0.2 0.5
outer loop
vertex -26.2 -8.3 28.1
vertex -25 -11.3 28.9
vertex -24.7 -9.5 30.2
endloop
endfacet
facet normal -0.9 0.1 0.4
outer loop
vertex -21.5 -34.1 47.6
vertex -20.5 -12.9 46.9
vertex -21.6 -26.2 46.2
endloop
endfacet
facet normal 0.6 0.1 -0.8
outer loop
vertex -18.5 -27.6 5.1
vertex -19.7 -29.2 4
vertex -19.5 -25.7 4.6
endloop
endfacet
facet normal -0.4 -0.9 0.1
outer loop
vertex -18.6 -16.6 47.9
vertex -19.9 -15.5 52.1
vertex -20.9 -15.6 47.9
endloop
endfacet
facet normal -0.4 0.1 0.9
outer loop
vertex -21.6 -26.2 46.2
vertex -20.8 -12.6 45.7
vertex -23.3 -15 44.7
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -9 -29.2 1.8
vertex -17.6 -17.2 1.8
vertex -18.1 -29.2 1.8
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -23 -23.2 52.1
vertex -22.9 -32.4 52.1
vertex -21.7 -28.3 52.1
endloop
endfacet
facet normal -0.5 0.3 -0.8
outer loop
vertex -20.5 -27.8 6
vertex -20.1 -29.2 5.3
vertex -23.4 -29.2 7.3
endloop
endfacet
facet normal -1 0.1 -0.2
outer loop
vertex -21.2 -18.6 48
vertex -20.9 -15.6 47.9
vertex -20.5 -12.9 46.9
endloop
endfacet
facet normal -0.9 0.1 -0.4
outer loop
vertex -23 -23.2 52.1
vertex -21.9 -17.2 50.1
vertex -21.2 -18.6 48
endloop
endfacet
facet normal 0.8 -0.3 0.5
outer loop
vertex -24 -40.4 20.7
vertex -25.2 -40.7 22.7
vertex -26.6 -43.1 23.8
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex -27.2 -43.7 42.1
vertex -28.9 -43.7 42.1
vertex -28.9 -43.7 40.4
endloop
endfacet
facet normal -0.7 -0.1 0.7
outer loop
vertex -21.4 -25.6 4.5
vertex -21.5 -29.2 3.8
vertex -20.1 -29.2 5.3
endloop
endfacet
facet normal 1 0 0.1
outer loop
vertex -21.7 -17.2 9
vertex -23.1 -5.8 22.4
vertex -23.2 -9 22.5
endloop
endfacet
facet normal 0.4 0 -0.9
outer loop
vertex -21.5 -14.8 44.7
vertex -19.1 -12.6 45.8
vertex -22.4 -36.3 44.9
endloop
endfacet
facet normal -1 0.1 -0.1
outer loop
vertex -25.4 -13.6 23.5
vertex -24.9 -9.1 22.2
vertex -23.5 -17.1 9.1
endloop
endfacet
facet normal -0.7 0.7 0
outer loop
vertex -28.8 -43.7 30.4
vertex -27.4 -42.2 30.6
vertex -28.6 -43.3 23.9
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -17.5 -32.5 52.1
vertex -18.6 -28.8 52.1
vertex -19.8 -30.9 52.1
endloop
endfacet
facet normal 0 -0.8 -0.6
outer loop
vertex -25.5 -39.6 19.7
vertex -23.4 -29.2 7.3
vertex -24 -40.4 20.7
endloop
endfacet
facet normal 1 0 0.3
outer loop
vertex -24.2 -41.5 38.4
vertex -24.5 -41.4 39.6
vertex -24.2 -43.7 38.3
endloop
endfacet
facet normal -1 0 0.1
outer loop
vertex -26.7 -43.7 31.5
vertex -26 -43.7 38.2
vertex -26 -41.8 38.5
endloop
endfacet
facet normal -0.6 0.2 0.8
outer loop
vertex -27.4 -42.2 30.6
vertex -26.7 -43.7 31.5
vertex -26.6 -41.1 30.9
endloop
endfacet
facet normal 0.5 -0.2 -0.9
outer loop
vertex -24.8 -41.2 31
vertex -24.9 -43.7 31.5
vertex -26.9 -43.7 30.5
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -23 -14 52.1
vertex -23 -23.2 52.1
vertex -22.1 -17.2 52.1
endloop
endfacet
facet normal -0.1 1 0.1
outer loop
vertex -18.9 -30.3 47.9
vertex -21.4 -30.5 47.9
vertex -19.8 -30.9 52.1
endloop
endfacet
facet normal 0.7 0 -0.7
outer loop
vertex -18.5 -27.6 5.1
vertex -18.3 -29.2 5.2
vertex -19.7 -29.2 4
endloop
endfacet
facet normal 0 1 0
outer loop
vertex -17.6 -17.2 1.8
vertex -9 -17.2 1.8
vertex -17.6 -17.2 0
endloop
endfacet
facet normal -1 0.2 0.1
outer loop
vertex -27 -40.8 22.9
vertex -26.6 -41.1 30.9
vertex -26.4 -38.1 23.1
endloop
endfacet
facet normal 0 1 0.3
outer loop
vertex -20.5 -12.9 46.9
vertex -20.9 -13.4 48.5
vertex -18.4 -12.8 46.6
endloop
endfacet
facet normal 0.8 0 0.5
outer loop
vertex -20.8 -17.2 7.6
vertex -21.7 -17.2 9
vertex -20.8 -22.7 7.1
endloop
endfacet
facet normal -0.8 0.6 0
outer loop
vertex -28.6 -43.3 23.9
vertex -27.4 -42.2 30.6
vertex -26.6 -41.1 30.9
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -18.6 -17.6 52.1
vertex -18.6 -28.8 52.1
vertex -17.5 -14 52.1
endloop
endfacet
facet normal -1 -0.1 0.1
outer loop
vertex -19.2 -27.8 47.9
vertex -18.9 -30.3 47.9
vertex -18.6 -28.8 52.1
endloop
endfacet
facet normal 0.4 0.1 0.9
outer loop
vertex -20.4 -25.3 6.6
vertex -21.5 -29.2 7.3
vertex -18.7 -27.7 6
endloop
endfacet
facet normal -0.9 0.2 -0.4
outer loop
vertex -26.5 -41.2 21.6
vertex -27 -40.8 22.9
vertex -26.4 -38.1 23.1
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex -18.1 -29.2 0
vertex -9 -29.2 0
vertex -9 -29.2 1.8
endloop
endfacet
facet normal 1 0 0.2
outer loop
vertex -21.5 -29.2 7.3
vertex -21.7 -17.2 9
vertex -24.5 -37.4 22.3
endloop
endfacet
facet normal 1 -0.1 -0.1
outer loop
vertex -24.2 -43.7 38.3
vertex -24.9 -43.7 31.5
vertex -24.8 -41.2 31
endloop
endfacet
facet normal -0.9 0 -0.3
outer loop
vertex -21.9 -29.5 49.6
vertex -23 -23.2 52.1
vertex -21.3 -27.9 47.9
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex -24.2 -43.7 38.3
vertex -27.1 -43.7 40.4
vertex -26 -43.7 38.2
endloop
endfacet
facet normal 0.7 -0.7 0
outer loop
vertex -27.1 -43.7 40.4
vertex -24.5 -41.4 39.6
vertex -27.2 -43.7 42.1
endloop
endfacet
facet normal -1 0 -0.1
outer loop
vertex -20.9 -17.2 3.7
vertex -21.5 -29.2 3.8
vertex -21.4 -25.6 4.5
endloop
endfacet
facet normal -0.9 -0.1 -0.4
outer loop
vertex -20.1 -29.2 5.3
vertex -20.5 -27.8 6
vertex -20.1 -27.7 5.2
endloop
endfacet
facet normal -1 0 0.2
outer loop
vertex -21.6 -26.2 46.2
vertex -21.9 -35 46.2
vertex -21.5 -34.1 47.6
endloop
endfacet
facet normal 0.7 -0.7 0.1
outer loop
vertex -23.3 -39.3 43.1
vertex -27.2 -43.7 42.1
vertex -24.5 -41.4 39.6
endloop
endfacet
facet normal 0 1 0
outer loop
vertex -24.9 -5.7 29.7
vertex -24.1 -5.7 32.1
vertex -23.2 -5.8 29.9
endloop
endfacet
facet normal -1 0 -0.2
outer loop
vertex -26.4 -38.1 23.1
vertex -25.4 -13.6 23.5
vertex -23.4 -29.2 7.3
endloop
endfacet
facet normal 1 0 0.1
outer loop
vertex -21.7 -17.2 9
vertex -23.6 -13.7 23.5
vertex -24.5 -37.4 22.3
endloop
endfacet
facet normal 0.8 0 0.6
outer loop
vertex -19.4 -17.2 4.6
vertex -19.7 -29.2 4
vertex -18.1 -29.2 1.8
endloop
endfacet
facet normal 0.9 0.5 -0.2
outer loop
vertex -24.2 -8.9 28
vertex -23.9 -11.3 23.6
vertex -25.1 -9 23.7
endloop
endfacet
facet normal -0.7 0.7 -0.1
outer loop
vertex -28.9 -43.7 42.1
vertex -25 -39.1 43.2
vertex -26.4 -41.4 39.8
endloop
endfacet
facet normal 1 0 -0.1
outer loop
vertex -24.2 -43.7 38.3
vertex -24.8 -41.2 31
vertex -24.2 -41.5 38.4
endloop
endfacet
facet normal 0 1 0
outer loop
vertex -27.2 -5.7 28.1
vertex -26.7 -5.7 27.3
vertex -28.6 -5.7 27.4
endloop
endfacet
facet normal 1 0 0.2
outer loop
vertex -24 -40.4 20.7
vertex -21.5 -29.2 7.3
vertex -24.5 -37.4 22.3
endloop
endfacet
facet normal -1 0.1 0.1
outer loop
vertex -26 -41.8 38.5
vertex -26.6 -41.1 30.9
vertex -26.7 -43.7 31.5
endloop
endfacet
facet normal -1 -0.1 -0.2
outer loop
vertex -23.4 -29.2 7.3
vertex -25.5 -39.6 19.7
vertex -26.4 -38.1 23.1
endloop
endfacet
facet normal 0 1 0.3
outer loop
vertex -17.5 -12.9 47
vertex -18.4 -12.8 46.6
vertex -20.9 -13.4 48.5
endloop
endfacet
facet normal 0 -0.2 1
outer loop
vertex -25 -39.1 43.2
vertex -28.9 -43.7 42.1
vertex -27.2 -43.7 42.1
endloop
endfacet
facet normal 0 1 0
outer loop
vertex -28 -5.7 23.5
vertex -29.1 -5.7 26.7
vertex -26.7 -5.7 27.3
endloop
endfacet
facet normal 1 0.1 0.2
outer loop
vertex -18.7 -27.7 6
vertex -18.3 -29.2 5.2
vertex -18.5 -27.6 5.1
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -9 -29.2 1.8
vertex -9 -17.2 1.8
vertex -17.6 -17.2 1.8
endloop
endfacet
facet normal 1 0 -0.1
outer loop
vertex -24.5 -37.4 22.3
vertex -23.6 -13.7 23.5
vertex -22.4 -36.3 44.9
endloop
endfacet
facet normal 0.5 -0.4 0.8
outer loop
vertex -24.5 -41.4 39.6
vertex -27.1 -43.7 40.4
vertex -24.2 -43.7 38.3
endloop
endfacet
facet normal -0.6 -0.3 -0.7
outer loop
vertex -22.1 -24.8 6.2
vertex -20.5 -27.8 6
vertex -22.4 -25.6 6.8
endloop
endfacet
facet normal 0 1 0
outer loop
vertex -9 -17.2 1.8
vertex -9 -17.2 0
vertex -17.6 -17.2 0
endloop
endfacet
facet normal 0.8 -0.6 0.3
outer loop
vertex -18.3 -20.1 5.7
vertex -18.8 -20.2 6.6
vertex -20.8 -22.7 7.1
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex -18.3 -29.2 5.2
vertex -21.5 -29.2 7.3
vertex -20.1 -29.2 5.3
endloop
endfacet
facet normal 0.8 -0.5 0.3
outer loop
vertex -23.6 -39.5 39.9
vertex -24.5 -41.4 39.6
vertex -24.2 -41.5 38.4
endloop
endfacet
facet normal 0 0.8 -0.6
outer loop
vertex -23.1 -5.8 22.4
vertex -21.7 -17.2 9
vertex -25 -5.7 22.6
endloop
endfacet
facet normal 1 0.1 -0.1
outer loop
vertex -23.6 -13.7 23.5
vertex -23.9 -11.3 23.6
vertex -23 -11.3 29.6
endloop
endfacet
facet normal -1 0.1 0.1
outer loop
vertex -23.1 -12.2 44.6
vertex -24.1 -5.7 32.1
vertex -24.7 -9.5 30.2
endloop
endfacet
facet normal 0 0.9 0.4
outer loop
vertex -19.1 -12.6 45.8
vertex -21.3 -12.2 44.5
vertex -20.8 -12.6 45.7
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -21.7 -28.3 52.1
vertex -20 -27.6 52.1
vertex -23 -23.2 52.1
endloop
endfacet
facet normal 0 1 0
outer loop
vertex -25 -5.7 22.6
vertex -29.7 -5.7 23.6
vertex -28 -5.7 23.5
endloop
endfacet
facet normal 0.1 -1 0.1
outer loop
vertex -21.3 -27.9 47.9
vertex -19.2 -27.8 47.9
vertex -20 -27.6 52.1
endloop
endfacet
facet normal 1 -0.3 0.1
outer loop
vertex -21.9 -29.5 49.6
vertex -21.3 -27.9 47.9
vertex -21.7 -28.3 52.1
endloop
endfacet
facet normal -0.5 0.4 -0.7
outer loop
vertex -28.9 -43.7 40.4
vertex -26.4 -41.4 39.8
vertex -26 -43.7 38.2
endloop
endfacet
facet normal 0 0.9 0.5
outer loop
vertex -23.1 -12.2 44.6
vertex -22.3 -5.7 32.1
vertex -24.1 -5.7 32.1
endloop
endfacet
facet normal -0.9 0.5 -0.1
outer loop
vertex -18.9 -30.3 47.9
vertex -19.8 -30.9 52.1
vertex -18.6 -28.8 52.1
endloop
endfacet
facet normal 0 0.9 0.5
outer loop
vertex -23.1 -12.2 44.6
vertex -21.3 -12.2 44.5
vertex -22.3 -5.7 32.1
endloop
endfacet
facet normal 0 1 0
outer loop
vertex -23.2 -5.8 29.9
vertex -26.7 -5.7 27.3
vertex -24.9 -5.7 29.7
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex -27.1 -43.7 40.4
vertex -27.2 -43.7 42.1
vertex -28.9 -43.7 40.4
endloop
endfacet
facet normal 0.1 -0.8 0.6
outer loop
vertex -17.5 -34.2 47.1
vertex -21.5 -34.1 47.6
vertex -18.9 -34.7 46.5
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex -18.1 -29.2 0
vertex -18.1 -29.2 1.8
vertex -19.7 -29.2 4
endloop
endfacet
facet normal 0.8 -0.1 0.6
outer loop
vertex -21.7 -17.2 9
vertex -21.5 -29.2 7.3
vertex -20.8 -22.7 7.1
endloop
endfacet
facet normal 0.7 -0.3 -0.7
outer loop
vertex -19.7 -22.5 5.3
vertex -19.3 -20.6 5
vertex -18.3 -20.1 5.7
endloop
endfacet
facet normal 0 1 0.2
outer loop
vertex -20.5 -12.9 46.9
vertex -19.1 -12.6 45.8
vertex -20.8 -12.6 45.7
endloop
endfacet
facet normal 0 -0.2 1
outer loop
vertex -27.2 -43.7 42.1
vertex -23.3 -39.3 43.1
vertex -25 -39.1 43.2
endloop
endfacet
facet normal -0.9 -0.5 0.1
outer loop
vertex -25.6 -11.6 23.6
vertex -25 -11.3 28.9
vertex -26.5 -9.2 26.1
endloop
endfacet
facet normal 0 1 0
outer loop
vertex -20.7 -17.2 6.8
vertex -22.5 -17.2 7.5
vertex -20.8 -17.2 7.6
endloop
endfacet
facet normal -0.8 -0.5 -0.1
outer loop
vertex -18.6 -16.6 47.9
vertex -18.6 -17.6 52.1
vertex -19.9 -15.5 52.1
endloop
endfacet
facet normal -0.7 0 -0.7
outer loop
vertex -17.6 -17.2 0
vertex -18.1 -29.2 0
vertex -20.9 -17.2 3.7
endloop
endfacet
facet normal -1 0.2 0.1
outer loop
vertex -26.6 -41.1 30.9
vertex -26 -41.8 38.5
vertex -25.1 -37.6 37.3
endloop
endfacet
facet normal 0.3 0.3 0.9
outer loop
vertex -24.1 -8.2 23.1
vertex -26.3 -7.3 23.6
vertex -25.1 -9 23.7
endloop
endfacet
facet normal 0 1 0.2
outer loop
vertex -20.9 -13.4 48.5
vertex -23 -14 52.1
vertex -17.5 -14 52.1
endloop
endfacet
facet normal 1 -0.2 -0.1
outer loop
vertex -22.4 -36.3 44.9
vertex -24.7 -38.4 22.9
vertex -24.5 -37.4 22.3
endloop
endfacet
facet normal -0.8 0 -0.5
outer loop
vertex -25 -5.7 22.6
vertex -24.9 -9.1 22.2
vertex -25.4 -9.7 23
endloop
endfacet
facet normal 1 -0.1 -0.1
outer loop
vertex -23 -11.3 29.6
vertex -22.3 -5.7 32.1
vertex -21.3 -12.2 44.5
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -21.6 -30.1 52.1
vertex -21.7 -28.3 52.1
vertex -22.9 -32.4 52.1
endloop
endfacet
facet normal -1 0.1 0.1
outer loop
vertex -24.7 -9.5 30.2
vertex -25 -11.3 28.9
vertex -23.1 -12.2 44.6
endloop
endfacet
facet normal 0.9 0 0.4
outer loop
vertex -20.4 -25.3 6.6
vertex -19.5 -25.7 4.6
vertex -19.7 -22.5 5.3
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -17.5 -14 52.1
vertex -18.6 -28.8 52.1
vertex -17.5 -32.5 52.1
endloop
endfacet
facet normal -0.4 0 -0.9
outer loop
vertex -22.4 -25.6 6.8
vertex -20.5 -27.8 6
vertex -23.4 -29.2 7.3
endloop
endfacet
facet normal -0.8 -0.1 -0.6
outer loop
vertex -25.6 -11.6 23.6
vertex -24.9 -9.1 22.2
vertex -25.4 -13.6 23.5
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -17.5 -14 52.1
vertex -19.9 -15.5 52.1
vertex -18.6 -17.6 52.1
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex -26.7 -43.7 31.5
vertex -28.8 -43.7 30.4
vertex -26.9 -43.7 30.5
endloop
endfacet
facet normal -0.8 0 0.6
outer loop
vertex -25.4 -7.6 29.2
vertex -24.9 -5.7 29.7
vertex -26.2 -8.3 28.1
endloop
endfacet
facet normal 0.4 0.2 0.9
outer loop
vertex -25.1 -9 23.7
vertex -23.9 -11.3 23.6
vertex -24.1 -8.2 23.1
endloop
endfacet
facet normal -0.9 0.1 -0.5
outer loop
vertex -23 -14 52.1
vertex -20.9 -13.4 48.5
vertex -20.9 -15.6 47.9
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -19.6 -18.8 47.9
vertex -18.6 -16.6 47.9
vertex -20.9 -15.6 47.9
endloop
endfacet
facet normal -1 0 -0.3
outer loop
vertex -21.4 -21.7 5
vertex -20.9 -17.2 3.7
vertex -21.4 -25.6 4.5
endloop
endfacet
facet normal 0 -0.7 0.7
outer loop
vertex -22.4 -36.3 44.9
vertex -18.9 -34.7 46.5
vertex -21.9 -35 46.2
endloop
endfacet
facet normal -0.9 -0.4 0.1
outer loop
vertex -27 -8.7 23.6
vertex -25.6 -11.6 23.6
vertex -26.5 -9.2 26.1
endloop
endfacet
facet normal -0.8 0.1 -0.6
outer loop
vertex -23.4 -29.2 7.3
vertex -23.5 -17.1 9.1
vertex -22.8 -22.5 7.3
endloop
endfacet
facet normal -0.6 -0.8 -0.1
outer loop
vertex -19.2 -27.8 47.9
vertex -18.6 -28.8 52.1
vertex -20 -27.6 52.1
endloop
endfacet
facet normal -0.6 -0.5 -0.7
outer loop
vertex -25.4 -9.7 23
vertex -27 -8.7 23.6
vertex -29.7 -5.7 23.6
endloop
endfacet
facet normal 0.9 -0.5 0
outer loop
vertex -26.6 -43.1 23.8
vertex -25.2 -40.7 22.7
vertex -26.9 -43.7 30.5
endloop
endfacet
facet normal 0 -0.8 -0.6
outer loop
vertex -24 -40.4 20.7
vertex -26.5 -41.2 21.6
vertex -25.5 -39.6 19.7
endloop
endfacet
facet normal 0 1 0.2
outer loop
vertex -18.4 -12.8 46.6
vertex -19.1 -12.6 45.8
vertex -20.5 -12.9 46.9
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -17.5 -14 52.1
vertex -23 -14 52.1
vertex -19.9 -15.5 52.1
endloop
endfacet
facet normal 0.1 -1 -0.1
outer loop
vertex -28.6 -43.3 23.9
vertex -26.6 -43.1 23.8
vertex -26.9 -43.7 30.5
endloop
endfacet
facet normal 1 -0.2 -0.1
outer loop
vertex -24.8 -41.2 31
vertex -23.6 -39.5 39.9
vertex -24.2 -41.5 38.4
endloop
endfacet
facet normal 1 -0.2 -0.1
outer loop
vertex -22.4 -36.3 44.9
vertex -23.6 -39.5 39.9
vertex -24.8 -41.2 31
endloop
endfacet
facet normal -0.4 0.1 0.9
outer loop
vertex -23.3 -15 44.7
vertex -20.8 -12.6 45.7
vertex -23.1 -12.2 44.6
endloop
endfacet
facet normal -1 0 -0.2
outer loop
vertex -21.4 -21.7 5
vertex -21.2 -17.2 5
vertex -20.9 -17.2 3.7
endloop
endfacet
facet normal -1 0 -0.1
outer loop
vertex -25.4 -13.6 23.5
vertex -23.5 -17.1 9.1
vertex -23.4 -29.2 7.3
endloop
endfacet
facet normal 0 0 1
outer loop
vertex -22.1 -17.2 52.1
vertex -19.9 -15.5 52.1
vertex -23 -14 52.1
endloop
endfacet
facet normal -1 0.2 -0.1
outer loop
vertex -22.1 -24.8 6.2
vertex -21.6 -22.4 5.8
vertex -21.4 -21.7 5
endloop
endfacet
facet normal 0.9 -0.1 0.5
outer loop
vertex -18.8 -20.2 6.6
vertex -18.3 -20.1 5.7
vertex -18.4 -17.2 6.2
endloop
endfacet
facet normal -1 0.1 0.1
outer loop
vertex -23.3 -15 44.7
vertex -23.1 -12.2 44.6
vertex -25 -11.3 28.9
endloop
endfacet
facet normal -0.5 -0.2 -0.8
outer loop
vertex -27 -8.7 23.6
vertex -25.4 -9.7 23
vertex -25.6 -11.6 23.6
endloop
endfacet
facet normal 1 -0.3 -0.1
outer loop
vertex -24.7 -38.4 22.9
vertex -22.4 -36.3 44.9
vertex -24.8 -41.2 31
endloop
endfacet
facet normal -0.4 0.1 -0.9
outer loop
vertex -22.8 -22.5 7.3
vertex -22.5 -17.2 7.5
vertex -20.7 -17.2 6.8
endloop
endfacet
facet normal -0.5 0 0.9
outer loop
vertex -21.9 -35 46.2
vertex -21.6 -26.2 46.2
vertex -24.2 -36.3 44.9
endloop
endfacet
facet normal 0 0.9 0.3
outer loop
vertex -21.3 -12.2 44.5
vertex -23.1 -12.2 44.6
vertex -20.8 -12.6 45.7
endloop
endfacet
facet normal -0.9 -0.3 0.3
outer loop
vertex -26.2 -8.3 28.1
vertex -26.5 -9.2 26.1
vertex -25 -11.3 28.9
endloop
endfacet
facet normal 0.9 -0.1 0.5
outer loop
vertex -24.5 -37.4 22.3
vertex -25.2 -40.7 22.7
vertex -24 -40.4 20.7
endloop
endfacet
facet normal 0 1 0
outer loop
vertex -17.6 -17.2 0
vertex -20.9 -17.2 3.7
vertex -17.6 -17.2 1.8
endloop
endfacet
facet normal 0.8 0 -0.5
outer loop
vertex -18.4 -17.2 6.2
vertex -19.3 -20.6 5
vertex -19.4 -17.2 4.6
endloop
endfacet
facet normal -0.5 0 0.8
outer loop
vertex -21.2 -17.2 5
vertex -21.4 -21.7 5
vertex -20.2 -20.2 5.7
endloop
endfacet
facet normal 0 -0.8 -0.6
outer loop
vertex -23.4 -29.2 7.3
vertex -21.5 -29.2 7.3
vertex -24 -40.4 20.7
endloop
endfacet
facet normal 0 1 0
outer loop
vertex -21.7 -17.2 9
vertex -20.8 -17.2 7.6
vertex -22.5 -17.2 7.5
endloop
endfacet
facet normal -0.2 -0.1 -1
outer loop
vertex -29.7 -5.7 23.6
vertex -25 -5.7 22.6
vertex -25.4 -9.7 23
endloop
endfacet
facet normal 0 1 0
outer loop
vertex -29.7 -5.7 23.6
vertex -29.1 -5.7 26.7
vertex -28 -5.7 23.5
endloop
endfacet
facet normal -1 0 -0.3
outer loop
vertex -26 -41.8 38.5
vertex -26 -43.7 38.2
vertex -26.4 -41.4 39.8
endloop
endfacet
facet normal 0.4 0 -0.9
outer loop
vertex -18.4 -12.8 46.6
vertex -17.5 -34.2 47.1
vertex -18.9 -34.7 46.5
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 21.4 -30.5 47.9
vertex 21.4 -28 47.9
vertex 19.2 -27.8 47.9
endloop
endfacet
facet normal -0.9 -0.4 0
outer loop
vertex 22 -29.1 49.9
vertex 21.7 -28.3 52.1
vertex 21.4 -28 47.9
endloop
endfacet
facet normal 0.9 0.1 -0.3
outer loop
vertex 26.3 -35.8 22.8
vertex 25.3 -39.4 19.5
vertex 25.4 -13.2 23.7
endloop
endfacet
facet normal 0.7 0.1 -0.7
outer loop
vertex 19.5 -25.8 4.5
vertex 19.7 -22.4 5.3
vertex 19.7 -29.2 4
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 19.6 -18.8 47.9
vertex 20.9 -15.6 47.9
vertex 18.6 -16.6 47.9
endloop
endfacet
facet normal -0.2 1 0
outer loop
vertex 21.5 -18.3 52.1
vertex 21.1 -18.6 47.9
vertex 19.6 -18.8 47.9
endloop
endfacet
facet normal -0.2 1 -0.1
outer loop
vertex 21.5 -18.3 52.1
vertex 19.6 -18.8 47.9
vertex 19.3 -18.7 52.1
endloop
endfacet
facet normal 0.9 0.4 0.1
outer loop
vertex 19.3 -18.7 52.1
vertex 19.6 -18.8 47.9
vertex 18.6 -16.6 47.9
endloop
endfacet
facet normal 1 0.2 -0.1
outer loop
vertex 19.3 -18.7 52.1
vertex 18.6 -16.6 47.9
vertex 18.8 -16.3 52.1
endloop
endfacet
facet normal 0 -1 0.3
outer loop
vertex 17.5 -32.5 52.1
vertex 17.5 -34.2 47.1
vertex 22.9 -32.4 52.1
endloop
endfacet
facet normal -1 0 0
outer loop
vertex 17.5 -32.5 52.1
vertex 17.5 -14 52.1
vertex 17.5 -12.9 47
endloop
endfacet
facet normal -0.4 0.1 0.9
outer loop
vertex 23 -5.8 22.4
vertex 24 -9.6 23.2
vertex 25.5 -8.4 23.7
endloop
endfacet
facet normal 0 1 0
outer loop
vertex 28 -5.7 23.6
vertex 26.8 -5.7 27.3
vertex 29 -5.7 27.1
endloop
endfacet
facet normal -1 0 0
outer loop
vertex 17.5 -34.2 47.1
vertex 17.5 -32.5 52.1
vertex 17.5 -12.9 47
endloop
endfacet
facet normal -0.2 0 -1
outer loop
vertex 18.4 -12.9 46.9
vertex 17.5 -34.2 47.1
vertex 17.5 -12.9 47
endloop
endfacet
facet normal -1 -0.1 -0.1
outer loop
vertex 21.5 -14.8 44.6
vertex 21.3 -12.2 44.6
vertex 23.1 -11.5 29
endloop
endfacet
facet normal 0.9 0 -0.5
outer loop
vertex 23 -14 52.1
vertex 22.9 -32.4 52.1
vertex 22 -16.9 50.3
endloop
endfacet
facet normal -0.8 -0.3 0.5
outer loop
vertex 24.3 -42.2 38.8
vertex 24.8 -41.4 40
vertex 24 -40.2 39.3
endloop
endfacet
facet normal -0.6 -0.2 0.8
outer loop
vertex 24.3 -42.2 38.8
vertex 24.3 -43.7 38.4
vertex 27.1 -43.7 40.4
endloop
endfacet
facet normal -1 -0.1 -0.1
outer loop
vertex 24.3 -42.2 38.8
vertex 24 -40.2 39.3
vertex 24.6 -40.7 30.9
endloop
endfacet
facet normal 0.7 -0.1 -0.7
outer loop
vertex 25.6 -11.6 23.4
vertex 24.8 -8.6 22.2
vertex 25.5 -9 23
endloop
endfacet
facet normal 0.8 -0.6 0.2
outer loop
vertex 27.8 -6.8 27.4
vertex 26 -9 28.1
vertex 26.8 -9.3 23.8
endloop
endfacet
facet normal -0.9 -0.3 0.4
outer loop
vertex 23.8 -39.8 19.9
vertex 26 -42.3 23
vertex 24.6 -38 22.8
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex 27.1 -43.7 40.4
vertex 24.3 -43.7 38.4
vertex 26 -43.7 38.3
endloop
endfacet
facet normal 0.8 0.1 0.6
outer loop
vertex 20.2 -27.7 5.1
vertex 20.1 -29.2 5.4
vertex 21.5 -29.2 3.8
endloop
endfacet
facet normal -1 -0.1 -0.1
outer loop
vertex 21.3 -12.2 44.6
vertex 22.3 -5.7 32.1
vertex 22.9 -9.1 30.3
endloop
endfacet
facet normal 0 1 0
outer loop
vertex 26 -5.7 28.8
vertex 29 -5.7 27.1
vertex 26.8 -5.7 27.3
endloop
endfacet
facet normal -0.7 -0.6 0.4
outer loop
vertex 27.1 -43.7 40.4
vertex 28.1 -43.7 42.1
vertex 24.8 -41.4 40
endloop
endfacet
facet normal 1 0.1 0.1
outer loop
vertex 24.3 -36.6 44.6
vertex 26.5 -38.6 22.8
vertex 26.3 -35.8 22.8
endloop
endfacet
facet normal -0.9 0.4 0.1
outer loop
vertex 22 -16.9 50.3
vertex 21.1 -18.6 47.9
vertex 21.5 -18.3 52.1
endloop
endfacet
facet normal -0.3 0 -0.9
outer loop
vertex 18.4 -12.9 46.9
vertex 18.9 -34.6 46.6
vertex 17.5 -34.2 47.1
endloop
endfacet
facet normal 0.9 0.5 -0.1
outer loop
vertex 19.8 -30.9 52.1
vertex 18.9 -30.3 47.9
vertex 18.6 -28.8 52.1
endloop
endfacet
facet normal 0.9 0.1 -0.5
outer loop
vertex 22.2 -23 6.5
vertex 21.3 -25.8 4.5
vertex 21.5 -22.4 5.3
endloop
endfacet
facet normal 0.9 0.1 -0.3
outer loop
vertex 21.4 -30.5 47.9
vertex 22 -29.1 49.9
vertex 21.5 -34.6 46.6
endloop
endfacet
facet normal 1 0 -0.1
outer loop
vertex 23.5 -17.1 9.1
vertex 25.4 -13.2 23.7
vertex 23.1 -29.1 7.1
endloop
endfacet
facet normal 0.9 0.3 0.1
outer loop
vertex 26 -41.2 38.3
vertex 26.6 -41.1 31.1
vertex 26.5 -38.6 22.8
endloop
endfacet
facet normal -0.8 0.5 0.2
outer loop
vertex 20.3 -25.3 6.6
vertex 19.5 -25.8 4.5
vertex 18.7 -27.6 6
endloop
endfacet
facet normal 0.9 0.5 -0.2
outer loop
vertex 26.6 -42.1 39.5
vertex 26 -41.2 38.3
vertex 25.9 -40.4 40.1
endloop
endfacet
facet normal 1 0 -0.1
outer loop
vertex 24.7 -5.8 22.4
vertex 24.8 -8.6 22.2
vertex 23.5 -17.1 9.1
endloop
endfacet
facet normal -1 0 -0.1
outer loop
vertex 21.3 -12.2 44.6
vertex 22.9 -9.1 30.3
vertex 23.1 -11.5 29
endloop
endfacet
facet normal 0.9 0.1 -0.4
outer loop
vertex 22 -16.9 50.3
vertex 20.9 -15.6 47.9
vertex 21 -13.3 48.5
endloop
endfacet
facet normal -0.6 -0.1 0.8
outer loop
vertex 21.4 -29.2 7.1
vertex 20.7 -22.7 7
vertex 20.3 -25.3 6.6
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex 24.9 -43.7 31.5
vertex 27.1 -43.7 30.4
vertex 26.7 -43.7 31.5
endloop
endfacet
facet normal 0.1 1 0.1
outer loop
vertex 19.8 -30.9 52.1
vertex 21.4 -30.5 47.9
vertex 18.9 -30.3 47.9
endloop
endfacet
facet normal 0.5 0 0.9
outer loop
vertex 23.9 -27.7 44.9
vertex 23.3 -15 44.7
vertex 21.5 -26.8 46.3
endloop
endfacet
facet normal 0.9 0.3 0.1
outer loop
vertex 26.5 -38.6 22.8
vertex 24.3 -36.6 44.6
vertex 25.9 -40.4 40.1
endloop
endfacet
facet normal 0 1 0
outer loop
vertex 21.2 -17.2 4.3
vertex 19 -17.2 3.7
vertex 19.4 -17.2 4.8
endloop
endfacet
facet normal 0 1 0
outer loop
vertex 26.8 -5.7 27.3
vertex 23.3 -5.7 29.4
vertex 26 -5.7 28.8
endloop
endfacet
facet normal 0 1 0
outer loop
vertex 20.4 -17.2 5.8
vertex 21.2 -17.2 4.3
vertex 19.4 -17.2 4.8
endloop
endfacet
facet normal 0 1 0
outer loop
vertex 19.4 -17.2 4.8
vertex 20.4 -17.2 6.5
vertex 20.4 -17.2 5.8
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 17.5 -32.5 52.1
vertex 18.6 -28.8 52.1
vertex 17.5 -14 52.1
endloop
endfacet
facet normal -0.9 0.5 -0.1
outer loop
vertex 23.9 -11.2 23.4
vertex 23.1 -11.5 29
vertex 24.5 -9.6 26.1
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 18.8 -16.3 52.1
vertex 21.5 -15.9 52.1
vertex 17.5 -14 52.1
endloop
endfacet
facet normal -0.2 0.3 0.9
outer loop
vertex 23 -5.8 22.4
vertex 25.5 -8.4 23.7
vertex 28 -5.7 23.6
endloop
endfacet
facet normal 1 0 -0.2
outer loop
vertex 25.3 -39.4 19.5
vertex 23.1 -29.1 7.1
vertex 25.4 -13.2 23.7
endloop
endfacet
facet normal 0.1 -1 -0.1
outer loop
vertex 20.9 -15.6 47.9
vertex 21.5 -15.9 52.1
vertex 18.8 -16.3 52.1
endloop
endfacet
facet normal 0.3 -0.1 -1
outer loop
vertex 24.7 -5.8 22.4
vertex 28.4 -7.2 23.6
vertex 25.5 -9 23
endloop
endfacet
facet normal -0.7 -0.2 -0.6
outer loop
vertex 18.3 -28 5.2
vertex 19.7 -29.2 4
vertex 18.4 -29.2 5.5
endloop
endfacet
facet normal -0.5 0 -0.9
outer loop
vertex 18.9 -34.6 46.6
vertex 21.5 -14.8 44.6
vertex 22.4 -36.4 44.8
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex 21.5 -29.2 3.8
vertex 20.1 -29.2 5.4
vertex 19.7 -29.2 4
endloop
endfacet
facet normal -0.8 0 0.6
outer loop
vertex 18.1 -29.2 1.8
vertex 19.7 -29.2 4
vertex 17.7 -17.2 1.9
endloop
endfacet
facet normal -0.9 -0.1 0.5
outer loop
vertex 20.7 -17.2 7.5
vertex 21.1 -22.3 7.5
vertex 21.6 -17.1 9.1
endloop
endfacet
facet normal 0 0.9 0.5
outer loop
vertex 22.3 -5.7 32.1
vertex 21.3 -12.2 44.6
vertex 23.1 -12.2 44.6
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 19.6 -18.8 47.9
vertex 21.1 -18.6 47.9
vertex 20.9 -15.6 47.9
endloop
endfacet
facet normal 0 1 0
outer loop
vertex 19.4 -17.2 4.8
vertex 18.5 -17.2 6.4
vertex 20.4 -17.2 6.5
endloop
endfacet
facet normal 1 0 0.1
outer loop
vertex 25.4 -13.2 23.7
vertex 23.9 -27.7 44.9
vertex 24.3 -36.6 44.6
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 19.3 -18.7 52.1
vertex 18.6 -28.8 52.1
vertex 20 -27.6 52.1
endloop
endfacet
facet normal -0.7 -0.7 0
outer loop
vertex 27.1 -43.7 24.6
vertex 27.1 -43.7 30.4
vertex 25.4 -41.9 30.6
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex 28.8 -43.7 30.4
vertex 26.7 -43.7 31.5
vertex 27.1 -43.7 30.4
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex 24.6 -38 22.8
vertex 26 -42.3 23
vertex 25.1 -40.5 22.9
endloop
endfacet
facet normal -0.6 -0.5 0.6
outer loop
vertex 27.1 -43.7 40.4
vertex 24.8 -41.4 40
vertex 24.3 -42.2 38.8
endloop
endfacet
facet normal 0.8 0.5 -0.2
outer loop
vertex 21.5 -22.4 5.3
vertex 20.2 -20.1 5.7
vertex 20.3 -20 6.5
endloop
endfacet
facet normal -0.5 0.1 0.8
outer loop
vertex 23.9 -11.2 23.4
vertex 23 -5.8 22.4
vertex 23.5 -13.2 23.3
endloop
endfacet
facet normal 0 -0.7 0.7
outer loop
vertex 24.3 -36.6 44.6
vertex 21.5 -34.6 46.6
vertex 22.4 -36.4 44.8
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 18.6 -28.8 52.1
vertex 19.3 -18.7 52.1
vertex 17.5 -14 52.1
endloop
endfacet
facet normal 1 0 0.2
outer loop
vertex 21.2 -20.6 4.8
vertex 21.2 -17.2 4.7
vertex 21.1 -17.2 4.9
endloop
endfacet
facet normal -0.5 -0.1 -0.9
outer loop
vertex 21.3 -12.2 44.6
vertex 21.5 -14.8 44.6
vertex 18.6 -12.7 46.1
endloop
endfacet
facet normal 0 1 0
outer loop
vertex 21.2 -17.2 4.3
vertex 17.6 -17.2 0
vertex 17.7 -17.2 1.9
endloop
endfacet
facet normal 1 -0.1 -0.3
outer loop
vertex 20.2 -27.7 5.1
vertex 20.4 -27.6 6
vertex 20.1 -29.2 5.4
endloop
endfacet
facet normal -0.8 0 -0.5
outer loop
vertex 23.3 -5.7 29.4
vertex 24.1 -8.8 28.4
vertex 22.9 -9.1 30.3
endloop
endfacet
facet normal -0.1 -0.8 -0.6
outer loop
vertex 27.1 -43.7 24.6
vertex 26 -42.3 23
vertex 28.5 -43.1 23.7
endloop
endfacet
facet normal 0 0.8 -0.6
outer loop
vertex 24.7 -5.8 22.4
vertex 23.5 -17.1 9.1
vertex 23 -5.8 22.4
endloop
endfacet
facet normal 0 1 -0.1
outer loop
vertex 22.7 -17.2 7.6
vertex 20.7 -17.2 7.5
vertex 21.6 -17.1 9.1
endloop
endfacet
facet normal -0.7 0.7 -0.2
outer loop
vertex 28 -5.7 23.6
vertex 25.5 -8.4 23.7
vertex 26.8 -5.7 27.3
endloop
endfacet
facet normal 0.4 0.1 0.9
outer loop
vertex 20.9 -12.6 45.7
vertex 21.5 -26.8 46.3
vertex 23.3 -15 44.7
endloop
endfacet
facet normal -1 -0.2 -0.1
outer loop
vertex 22.4 -36.4 44.8
vertex 24.6 -38 22.8
vertex 23.2 -39.2 43.2
endloop
endfacet
facet normal 1 0 0.1
outer loop
vertex 20.4 -17.2 5.8
vertex 20.4 -17.2 6.5
vertex 20.3 -20 6.5
endloop
endfacet
facet normal -1 0 -0.3
outer loop
vertex 21.5 -18.3 52.1
vertex 21.5 -15.9 52.1
vertex 22 -16.9 50.3
endloop
endfacet
facet normal 0.8 -0.1 0.5
outer loop
vertex 26 -9 28.1
vertex 25.4 -7.5 29.2
vertex 24.8 -11.2 29.6
endloop
endfacet
facet normal 0 -0.8 -0.6
outer loop
vertex 26.6 -41.2 21.7
vertex 26 -42.3 23
vertex 25.3 -39.4 19.5
endloop
endfacet
facet normal 0.9 -0.5 -0.2
outer loop
vertex 20.2 -27.7 5.1
vertex 21.6 -25.4 5.7
vertex 20.4 -27.6 6
endloop
endfacet
facet normal -0.8 0.2 -0.5
outer loop
vertex 24.1 -8.8 28.4
vertex 23.1 -11.5 29
vertex 22.9 -9.1 30.3
endloop
endfacet
facet normal 1 0 0.1
outer loop
vertex 23.3 -15 44.7
vertex 25.4 -13.2 23.7
vertex 24.8 -11.2 29.6
endloop
endfacet
facet normal -0.3 0.1 1
outer loop
vertex 23 -5.8 22.4
vertex 23.9 -11.2 23.4
vertex 24 -9.6 23.2
endloop
endfacet
facet normal -1 -0.2 -0.1
outer loop
vertex 24.6 -40.7 30.9
vertex 23.2 -39.2 43.2
vertex 24.6 -38 22.8
endloop
endfacet
facet normal -1 -0.1 0.2
outer loop
vertex 23.5 -13.2 23.3
vertex 21.6 -17.1 9.1
vertex 23.8 -16.4 23
endloop
endfacet
facet normal 0 -0.5 0.9
outer loop
vertex 22.4 -36.4 44.8
vertex 23.2 -39.2 43.2
vertex 24.3 -36.6 44.6
endloop
endfacet
facet normal 0.7 0.7 0
outer loop
vertex 28.8 -43.7 30.4
vertex 28.5 -43.1 23.7
vertex 27.2 -41.9 30.6
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 21.5 -18.3 52.1
vertex 20 -27.6 52.1
vertex 21.7 -28.3 52.1
endloop
endfacet
facet normal -0.9 0.3 -0.3
outer loop
vertex 24.5 -9.6 26.1
vertex 23.1 -11.5 29
vertex 24.1 -8.8 28.4
endloop
endfacet
facet normal -0.9 0 0.4
outer loop
vertex 19.5 -25.8 4.5
vertex 20.3 -25.3 6.6
vertex 19.7 -22.4 5.3
endloop
endfacet
facet normal 0 -0.7 0.7
outer loop
vertex 21.5 -34.6 46.6
vertex 17.5 -34.2 47.1
vertex 18.9 -34.6 46.6
endloop
endfacet
facet normal 0.4 -0.9 0.1
outer loop
vertex 18.6 -16.6 47.9
vertex 20.9 -15.6 47.9
vertex 18.8 -16.3 52.1
endloop
endfacet
facet normal -0.4 0 0.9
outer loop
vertex 21.4 -29.2 7.1
vertex 20.3 -25.3 6.6
vertex 18.7 -27.6 6
endloop
endfacet
facet normal 0 1 0
outer loop
vertex 28 -5.7 23.6
vertex 29 -5.7 27.1
vertex 29.7 -5.7 23.5
endloop
endfacet
facet normal 0.5 0.2 -0.8
outer loop
vertex 23.1 -29.1 7.1
vertex 20.1 -29.2 5.4
vertex 20.4 -27.6 6
endloop
endfacet
facet normal 0.5 -0.1 -0.9
outer loop
vertex 26.8 -9.3 23.8
vertex 25.6 -11.6 23.4
vertex 25.5 -9 23
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 19.3 -18.7 52.1
vertex 18.8 -16.3 52.1
vertex 17.5 -14 52.1
endloop
endfacet
facet normal -0.9 0 0.4
outer loop
vertex 18.5 -17.2 6.4
vertex 18.3 -20.1 5.7
vertex 18.6 -20.3 6.5
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex 21.4 -29.2 7.1
vertex 18.4 -29.2 5.5
vertex 20.1 -29.2 5.4
endloop
endfacet
facet normal 0.8 0 -0.6
outer loop
vertex 17.6 -17.2 0
vertex 21.2 -17.2 4.3
vertex 21.5 -29.2 3.8
endloop
endfacet
facet normal -1 0 -0.1
outer loop
vertex 24.6 -38 22.8
vertex 22.4 -36.4 44.8
vertex 23.8 -16.4 23
endloop
endfacet
facet normal 0.2 -0.1 -1
outer loop
vertex 19.4 -17.2 4.8
vertex 19.7 -22.4 5.3
vertex 19.2 -20.8 5.1
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex 18.1 -29.2 0
vertex 21.5 -29.2 3.8
vertex 19.7 -29.2 4
endloop
endfacet
facet normal -0.6 0 -0.8
outer loop
vertex 19.4 -17.2 4.8
vertex 19.2 -20.8 5.1
vertex 18.3 -20.1 5.7
endloop
endfacet
facet normal -0.4 0 0.9
outer loop
vertex 21.1 -22.3 7.5
vertex 20.7 -17.2 7.5
vertex 18.5 -17.2 6.4
endloop
endfacet
facet normal 0.9 -0.5 0
outer loop
vertex 21.6 -25.4 5.7
vertex 20.2 -27.7 5.1
vertex 21.3 -25.8 4.5
endloop
endfacet
facet normal -0.1 -1 0.1
outer loop
vertex 20 -27.6 52.1
vertex 19.2 -27.8 47.9
vertex 21.4 -28 47.9
endloop
endfacet
facet normal -0.9 0 0.4
outer loop
vertex 18.3 -28 5.2
vertex 18.4 -29.2 5.5
vertex 18.7 -27.6 6
endloop
endfacet
facet normal 1 -0.1 0.1
outer loop
vertex 18.6 -28.8 52.1
vertex 18.9 -30.3 47.9
vertex 19.2 -27.8 47.9
endloop
endfacet
facet normal -0.8 0.5 0.1
outer loop
vertex 18.3 -28 5.2
vertex 18.7 -27.6 6
vertex 19.5 -25.8 4.5
endloop
endfacet
facet normal 0 1 0.2
outer loop
vertex 18.6 -12.7 46.1
vertex 18.4 -12.9 46.9
vertex 20.4 -12.9 46.8
endloop
endfacet
facet normal -0.7 -0.3 -0.7
outer loop
vertex 18.3 -20.1 5.7
vertex 19.2 -20.8 5.1
vertex 19.7 -22.4 5.3
endloop
endfacet
facet normal 0.8 -0.6 0.2
outer loop
vertex 28.4 -7.2 23.6
vertex 27.8 -6.8 27.4
vertex 26.8 -9.3 23.8
endloop
endfacet
facet normal -0.9 0.4 0
outer loop
vertex 21.4 -30.5 47.9
vertex 21.6 -30.1 52.1
vertex 22 -29.1 49.9
endloop
endfacet
facet normal -1 0 -0.2
outer loop
vertex 18.6 -12.7 46.1
vertex 18.9 -34.6 46.6
vertex 18.4 -12.9 46.9
endloop
endfacet
facet normal 0.7 -0.7 0.2
outer loop
vertex 27.8 -6.8 27.4
vertex 28.4 -7.2 23.6
vertex 29 -5.7 27.1
endloop
endfacet
facet normal 0.5 0 0.9
outer loop
vertex 21.5 -26.8 46.3
vertex 21.5 -34.6 46.6
vertex 23.9 -27.7 44.9
endloop
endfacet
facet normal 0.3 -0.9 -0.1
outer loop
vertex 27.1 -43.7 24.6
vertex 28.5 -43.1 23.7
vertex 28.8 -43.7 30.4
endloop
endfacet
facet normal -0.9 -0.4 0
outer loop
vertex 25.1 -40.5 22.9
vertex 26 -42.3 23
vertex 25.4 -41.9 30.6
endloop
endfacet
facet normal -1 0 0.3
outer loop
vertex 23.8 -39.8 19.9
vertex 24.6 -38 22.8
vertex 23.8 -16.4 23
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex 27.1 -43.7 30.4
vertex 27.1 -43.7 24.6
vertex 28.8 -43.7 30.4
endloop
endfacet
facet normal 1 0 -0.3
outer loop
vertex 20.9 -15.6 47.9
vertex 20.4 -12.9 46.8
vertex 21 -13.3 48.5
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex 19.7 -29.2 4
vertex 20.1 -29.2 5.4
vertex 18.4 -29.2 5.5
endloop
endfacet
facet normal 0 1 0
outer loop
vertex 22.7 -17.2 7.6
vertex 20.4 -17.2 6.5
vertex 20.7 -17.2 7.5
endloop
endfacet
facet normal 0.4 -0.4 -0.8
outer loop
vertex 28.4 -7.2 23.6
vertex 26.8 -9.3 23.8
vertex 25.5 -9 23
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex 26 -43.7 38.3
vertex 24.3 -43.7 38.4
vertex 26.7 -43.7 31.5
endloop
endfacet
facet normal 1 0 -0.3
outer loop
vertex 22 -29.1 49.9
vertex 21.4 -28 47.9
vertex 21.1 -18.6 47.9
endloop
endfacet
facet normal -0.9 0 0.3
outer loop
vertex 19 -17.2 3.7
vertex 19.7 -29.2 4
vertex 19.4 -17.2 4.8
endloop
endfacet
facet normal 0.7 0.2 0.7
outer loop
vertex 26.6 -41.1 31.1
vertex 26.7 -43.7 31.5
vertex 27.2 -41.9 30.6
endloop
endfacet
facet normal 0.6 -0.1 0.8
outer loop
vertex 21.3 -25.8 4.5
vertex 20.2 -27.7 5.1
vertex 21.5 -29.2 3.8
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 21.5 -15.9 52.1
vertex 23 -14 52.1
vertex 17.5 -14 52.1
endloop
endfacet
facet normal 0 1 0
outer loop
vertex 21.2 -17.2 4.3
vertex 17.7 -17.2 1.9
vertex 19 -17.2 3.7
endloop
endfacet
facet normal -0.1 -0.9 0.4
outer loop
vertex 21.5 -34.6 46.6
vertex 22.9 -32.4 52.1
vertex 17.5 -34.2 47.1
endloop
endfacet
facet normal -0.6 -0.2 0.8
outer loop
vertex 20.7 -22.7 7
vertex 21.1 -22.3 7.5
vertex 18.5 -17.2 6.4
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex 28.1 -43.7 42.1
vertex 27.1 -43.7 40.4
vertex 28.9 -43.7 40.4
endloop
endfacet
facet normal 0.9 0 -0.3
outer loop
vertex 21.1 -18.6 47.9
vertex 22 -16.9 50.3
vertex 22.9 -32.4 52.1
endloop
endfacet
facet normal 1 0 0
outer loop
vertex 21.4 -28 47.9
vertex 21.4 -30.5 47.9
vertex 21.5 -34.6 46.6
endloop
endfacet
facet normal 0.6 -0.3 0.7
outer loop
vertex 26 -9 28.1
vertex 27.8 -6.8 27.4
vertex 25.4 -7.5 29.2
endloop
endfacet
facet normal 0 -0.8 -0.6
outer loop
vertex 23.1 -29.1 7.1
vertex 25.3 -39.4 19.5
vertex 21.4 -29.2 7.1
endloop
endfacet
facet normal -0.4 0.9 -0.1
outer loop
vertex 21.6 -30.1 52.1
vertex 21.4 -30.5 47.9
vertex 19.8 -30.9 52.1
endloop
endfacet
facet normal -0.9 0.2 -0.5
outer loop
vertex 19.4 -17.2 4.8
vertex 18.3 -20.1 5.7
vertex 18.5 -17.2 6.4
endloop
endfacet
facet normal -0.6 -0.2 -0.8
outer loop
vertex 25.4 -41.9 30.6
vertex 24.9 -43.7 31.5
vertex 24.6 -40.7 30.9
endloop
endfacet
facet normal 0 1 0
outer loop
vertex 20.4 -17.2 5.8
vertex 21.1 -17.2 4.9
vertex 21.2 -17.2 4.7
endloop
endfacet
facet normal -1 0 0
outer loop
vertex 9 -29.2 1.8
vertex 9 -17.2 0.9
vertex 9 -29.2 0
endloop
endfacet
facet normal -0.8 -0.6 0.1
outer loop
vertex 22 -16.9 50.3
vertex 21.5 -15.9 52.1
vertex 20.9 -15.6 47.9
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex 18.1 -29.2 1.8
vertex 9 -29.2 1.8
vertex 18.1 -29.2 0
endloop
endfacet
facet normal -1 0 0.2
outer loop
vertex 19.4 -17.2 4.8
vertex 19.7 -29.2 4
vertex 19.7 -22.4 5.3
endloop
endfacet
facet normal 0.3 0.9 0.4
outer loop
vertex 22.3 -5.7 32.1
vertex 23.1 -12.2 44.6
vertex 24.4 -5.7 30.6
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex 23.1 -29.1 7.1
vertex 21.4 -29.2 7.1
vertex 20.1 -29.2 5.4
endloop
endfacet
facet normal 0.8 0.1 -0.6
outer loop
vertex 24.7 -5.8 22.4
vertex 25.5 -9 23
vertex 24.8 -8.6 22.2
endloop
endfacet
facet normal -1 0 0.2
outer loop
vertex 23.8 -16.4 23
vertex 21.6 -17.1 9.1
vertex 21.4 -29.2 7.1
endloop
endfacet
facet normal -0.4 -0.9 0
outer loop
vertex 20 -27.6 52.1
vertex 21.4 -28 47.9
vertex 21.7 -28.3 52.1
endloop
endfacet
facet normal 0 0 -1
outer loop
vertex 9 -29.2 0
vertex 17.6 -17.2 0
vertex 18.1 -29.2 0
endloop
endfacet
facet normal -1 0 0.2
outer loop
vertex 23.8 -39.8 19.9
vertex 23.8 -16.4 23
vertex 21.4 -29.2 7.1
endloop
endfacet
facet normal 0.5 -0.3 0.8
outer loop
vertex 29 -5.7 27.1
vertex 26 -5.7 28.8
vertex 27.8 -6.8 27.4
endloop
endfacet
facet normal -1 0.1 -0.1
outer loop
vertex 23.5 -13.2 23.3
vertex 21.5 -14.8 44.6
vertex 23.1 -11.5 29
endloop
endfacet
facet normal 0 0.8 -0.6
outer loop
vertex 23.5 -17.1 9.1
vertex 21.6 -17.1 9.1
vertex 23 -5.8 22.4
endloop
endfacet
facet normal 1 -0.2 -0.1
outer loop
vertex 21.3 -25.8 4.5
vertex 22.2 -23 6.5
vertex 21.6 -25.4 5.7
endloop
endfacet
facet normal 1 0 0.1
outer loop
vertex 21.1 -18.6 47.9
vertex 21.4 -28 47.9
vertex 21.5 -26.8 46.3
endloop
endfacet
facet normal 0.9 0 -0.4
outer loop
vertex 22 -29.1 49.9
vertex 21.1 -18.6 47.9
vertex 22.9 -32.4 52.1
endloop
endfacet
facet normal -0.8 -0.5 -0.1
outer loop
vertex 24.6 -40.7 30.9
vertex 25.1 -40.5 22.9
vertex 25.4 -41.9 30.6
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 22.9 -32.4 52.1
vertex 21.7 -28.3 52.1
vertex 21.6 -30.1 52.1
endloop
endfacet
facet normal -0.8 0.6 -0.3
outer loop
vertex 24.1 -8.8 28.4
vertex 26.8 -5.7 27.3
vertex 24.5 -9.6 26.1
endloop
endfacet
facet normal -0.8 0.5 -0.1
outer loop
vertex 25.5 -8.4 23.7
vertex 24.5 -9.6 26.1
vertex 26.8 -5.7 27.3
endloop
endfacet
facet normal 0.9 0.2 -0.4
outer loop
vertex 26.5 -38.6 22.8
vertex 26.6 -41.2 21.7
vertex 25.3 -39.4 19.5
endloop
endfacet
facet normal 0.8 0.6 0.1
outer loop
vertex 27.1 -40.9 22.9
vertex 26.6 -41.1 31.1
vertex 27.2 -41.9 30.6
endloop
endfacet
facet normal 0.6 0.4 -0.7
outer loop
vertex 22.2 -23 6.5
vertex 20.3 -20 6.5
vertex 22.4 -22.2 7.1
endloop
endfacet
facet normal 0.4 0.3 0.8
outer loop
vertex 27.2 -41.9 30.6
vertex 26.7 -43.7 31.5
vertex 28.8 -43.7 30.4
endloop
endfacet
facet normal 1 -0.1 -0.1
outer loop
vertex 20.4 -17.2 5.8
vertex 20.3 -20 6.5
vertex 20.2 -20.1 5.7
endloop
endfacet
facet normal 0.8 0.6 0
outer loop
vertex 25.3 -39.6 43
vertex 28.1 -43.7 42.1
vertex 25.9 -40.4 40.1
endloop
endfacet
facet normal 0 1 0
outer loop
vertex 17.6 -17.2 0
vertex 9 -17.2 0.9
vertex 17.7 -17.2 1.9
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex 19.7 -29.2 4
vertex 18.1 -29.2 1.8
vertex 18.1 -29.2 0
endloop
endfacet
facet normal -1 0.1 -0.1
outer loop
vertex 22 -29.1 49.9
vertex 21.6 -30.1 52.1
vertex 21.7 -28.3 52.1
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 21.5 -18.3 52.1
vertex 22.9 -32.4 52.1
vertex 23 -14 52.1
endloop
endfacet
facet normal -1 0 0.1
outer loop
vertex 23.5 -13.2 23.3
vertex 23 -5.8 22.4
vertex 21.6 -17.1 9.1
endloop
endfacet
facet normal 0.2 -0.3 -0.9
outer loop
vertex 28.4 -7.2 23.6
vertex 24.7 -5.8 22.4
vertex 29.7 -5.7 23.5
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 17.5 -32.5 52.1
vertex 19.8 -30.9 52.1
vertex 18.6 -28.8 52.1
endloop
endfacet
facet normal 1 0 0.1
outer loop
vertex 26 -43.7 38.3
vertex 26.7 -43.7 31.5
vertex 26 -41.2 38.3
endloop
endfacet
facet normal 0.8 0.5 -0.3
outer loop
vertex 20.3 -20 6.5
vertex 22.2 -23 6.5
vertex 21.5 -22.4 5.3
endloop
endfacet
facet normal 0.9 0.1 -0.5
outer loop
vertex 23.1 -29.1 7.1
vertex 22.7 -17.2 7.6
vertex 23.5 -17.1 9.1
endloop
endfacet
facet normal 0.8 -0.1 0.6
outer loop
vertex 24.4 -5.7 30.6
vertex 25.4 -7.5 29.2
vertex 26 -5.7 28.8
endloop
endfacet
facet normal 0.5 -0.2 -0.8
outer loop
vertex 25.4 -13.2 23.7
vertex 24.8 -8.6 22.2
vertex 25.6 -11.6 23.4
endloop
endfacet
facet normal 0 0.9 0.3
outer loop
vertex 20.9 -12.6 45.7
vertex 23.1 -12.2 44.6
vertex 21.3 -12.2 44.6
endloop
endfacet
facet normal 0 -0.7 0.7
outer loop
vertex 18.9 -34.6 46.6
vertex 22.4 -36.4 44.8
vertex 21.5 -34.6 46.6
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 17.7 -17.2 1.9
vertex 9 -29.2 1.8
vertex 18.1 -29.2 1.8
endloop
endfacet
facet normal 0.9 -0.3 0.2
outer loop
vertex 25.4 -13.2 23.7
vertex 26.8 -9.3 23.8
vertex 24.8 -11.2 29.6
endloop
endfacet
facet normal -1 -0.1 -0.1
outer loop
vertex 24.9 -43.7 31.5
vertex 24.3 -43.7 38.4
vertex 24.6 -40.7 30.9
endloop
endfacet
facet normal -0.7 -0.1 0.7
outer loop
vertex 21.1 -22.3 7.5
vertex 20.7 -22.7 7
vertex 21.4 -29.2 7.1
endloop
endfacet
facet normal -1 0 -0.1
outer loop
vertex 22.4 -36.4 44.8
vertex 21.5 -14.8 44.6
vertex 23.8 -16.4 23
endloop
endfacet
facet normal 0 -0.8 -0.6
outer loop
vertex 23.8 -39.8 19.9
vertex 21.4 -29.2 7.1
vertex 25.3 -39.4 19.5
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex 21.2 -17.2 4.8
vertex 21.1 -17.2 4.9
vertex 21.2 -17.2 4.7
endloop
endfacet
facet normal 0.7 0.7 0.3
outer loop
vertex 25.9 -40.4 40.1
vertex 28.1 -43.7 42.1
vertex 28.9 -43.7 40.4
endloop
endfacet
facet normal 0 -0.5 0.9
outer loop
vertex 23.2 -39.2 43.2
vertex 25.3 -39.6 43
vertex 24.3 -36.6 44.6
endloop
endfacet
facet normal -0.8 -0.5 0.2
outer loop
vertex 18.3 -20.1 5.7
vertex 19.7 -22.4 5.3
vertex 18.6 -20.3 6.5
endloop
endfacet
facet normal 1 0.1 0.1
outer loop
vertex 24.4 -5.7 30.6
vertex 23.1 -12.2 44.6
vertex 24.8 -11.2 29.6
endloop
endfacet
facet normal 1 0 0
outer loop
vertex 21.2 -20.6 4.8
vertex 21.2 -17.2 4.3
vertex 21.2 -17.2 4.7
endloop
endfacet
facet normal 0 0.9 0.3
outer loop
vertex 21.3 -12.2 44.6
vertex 18.6 -12.7 46.1
vertex 20.9 -12.6 45.7
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 19.2 -27.8 47.9
vertex 18.9 -30.3 47.9
vertex 21.4 -30.5 47.9
endloop
endfacet
facet normal 0.4 0.1 0.9
outer loop
vertex 23.1 -12.2 44.6
vertex 20.9 -12.6 45.7
vertex 23.3 -15 44.7
endloop
endfacet
facet normal 1 0 0
outer loop
vertex 25.9 -40.4 40.1
vertex 26 -41.2 38.3
vertex 26.5 -38.6 22.8
endloop
endfacet
facet normal -0.5 0.1 -0.8
outer loop
vertex 23.3 -5.7 29.4
vertex 26.8 -5.7 27.3
vertex 24.1 -8.8 28.4
endloop
endfacet
facet normal 0.8 0.4 -0.4
outer loop
vertex 28.5 -43.1 23.7
vertex 26.6 -41.2 21.7
vertex 27.1 -40.9 22.9
endloop
endfacet
facet normal 1 0 0.1
outer loop
vertex 21.5 -34.6 46.6
vertex 21.5 -26.8 46.3
vertex 21.4 -28 47.9
endloop
endfacet
facet normal 0.6 0 0.8
outer loop
vertex 21.5 -34.6 46.6
vertex 24.3 -36.6 44.6
vertex 23.9 -27.7 44.9
endloop
endfacet
facet normal 0 1 0.3
outer loop
vertex 20.9 -12.6 45.7
vertex 18.6 -12.7 46.1
vertex 20.4 -12.9 46.8
endloop
endfacet
facet normal -0.3 0 1
outer loop
vertex 18.5 -17.2 6.4
vertex 18.6 -20.3 6.5
vertex 20.7 -22.7 7
endloop
endfacet
facet normal 1 0.1 0.1
outer loop
vertex 23.3 -15 44.7
vertex 23.9 -27.7 44.9
vertex 25.4 -13.2 23.7
endloop
endfacet
facet normal 0 1 0.3
outer loop
vertex 18.4 -12.9 46.9
vertex 21 -13.3 48.5
vertex 20.4 -12.9 46.8
endloop
endfacet
facet normal 0.9 0 -0.5
outer loop
vertex 26.6 -42.1 39.5
vertex 26 -43.7 38.3
vertex 26 -41.2 38.3
endloop
endfacet
facet normal 0.6 -0.8 -0.1
outer loop
vertex 18.6 -28.8 52.1
vertex 19.2 -27.8 47.9
vertex 20 -27.6 52.1
endloop
endfacet
facet normal 0 0.9 0.3
outer loop
vertex 18.4 -12.9 46.9
vertex 17.5 -12.9 47
vertex 21 -13.3 48.5
endloop
endfacet
facet normal -0.4 0.1 0.9
outer loop
vertex 25.5 -8.4 23.7
vertex 24 -9.6 23.2
vertex 23.9 -11.2 23.4
endloop
endfacet
facet normal -0.8 -0.6 0.3
outer loop
vertex 19.7 -22.4 5.3
vertex 20.7 -22.7 7
vertex 18.6 -20.3 6.5
endloop
endfacet
facet normal 0 -0.8 -0.6
outer loop
vertex 26.6 -41.2 21.7
vertex 28.5 -43.1 23.7
vertex 26 -42.3 23
endloop
endfacet
facet normal 0.8 0.6 0.1
outer loop
vertex 27.1 -40.9 22.9
vertex 27.2 -41.9 30.6
vertex 28.5 -43.1 23.7
endloop
endfacet
facet normal 0.7 -0.7 0.2
outer loop
vertex 28.4 -7.2 23.6
vertex 29.7 -5.7 23.5
vertex 29 -5.7 27.1
endloop
endfacet
facet normal -0.8 -0.6 0
outer loop
vertex 27.1 -43.7 24.6
vertex 25.4 -41.9 30.6
vertex 26 -42.3 23
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex 24.3 -43.7 38.4
vertex 24.9 -43.7 31.5
vertex 26.7 -43.7 31.5
endloop
endfacet
facet normal 0.8 -0.1 0.6
outer loop
vertex 24.4 -5.7 30.6
vertex 24.8 -11.2 29.6
vertex 25.4 -7.5 29.2
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 21.5 -15.9 52.1
vertex 21.5 -18.3 52.1
vertex 23 -14 52.1
endloop
endfacet
facet normal -1 0 0
outer loop
vertex 24.3 -43.7 38.4
vertex 24.3 -42.2 38.8
vertex 24.6 -40.7 30.9
endloop
endfacet
facet normal 0 1 0.2
outer loop
vertex 21 -13.3 48.5
vertex 17.5 -12.9 47
vertex 17.5 -14 52.1
endloop
endfacet
facet normal -1 0.2 -0.1
outer loop
vertex 23.1 -11.5 29
vertex 23.9 -11.2 23.4
vertex 23.5 -13.2 23.3
endloop
endfacet
facet normal -0.5 -0.3 -0.8
outer loop
vertex 24.9 -43.7 31.5
vertex 25.4 -41.9 30.6
vertex 27.1 -43.7 30.4
endloop
endfacet
facet normal 0.6 0.5 -0.6
outer loop
vertex 25.9 -40.4 40.1
vertex 28.9 -43.7 40.4
vertex 26.6 -42.1 39.5
endloop
endfacet
facet normal 0.8 0 0.6
outer loop
vertex 21.2 -20.6 4.8
vertex 21.1 -17.2 4.9
vertex 20.4 -17.2 5.8
endloop
endfacet
facet normal -0.9 0 0.5
outer loop
vertex 20.3 -25.3 6.6
vertex 20.7 -22.7 7
vertex 19.7 -22.4 5.3
endloop
endfacet
facet normal -0.6 0.1 -0.8
outer loop
vertex 19.5 -25.8 4.5
vertex 19.7 -29.2 4
vertex 18.3 -28 5.2
endloop
endfacet
facet normal -0.9 0 -0.3
outer loop
vertex 22.3 -5.7 32.1
vertex 23.3 -5.7 29.4
vertex 22.9 -9.1 30.3
endloop
endfacet
facet normal 0.4 0 -0.9
outer loop
vertex 20.4 -27.6 6
vertex 22.4 -25.5 6.8
vertex 23.1 -29.1 7.1
endloop
endfacet
facet normal 0.9 -0.3 0.2
outer loop
vertex 26.8 -9.3 23.8
vertex 26 -9 28.1
vertex 24.8 -11.2 29.6
endloop
endfacet
facet normal 0.6 0.1 -0.8
outer loop
vertex 22.4 -22.2 7.1
vertex 22.7 -17.2 7.6
vertex 23.1 -29.1 7.1
endloop
endfacet
facet normal 0 1 0.2
outer loop
vertex 23 -14 52.1
vertex 21 -13.3 48.5
vertex 17.5 -14 52.1
endloop
endfacet
facet normal 0 -0.8 -0.6
outer loop
vertex 26 -42.3 23
vertex 23.8 -39.8 19.9
vertex 25.3 -39.4 19.5
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 21.5 -18.3 52.1
vertex 19.3 -18.7 52.1
vertex 20 -27.6 52.1
endloop
endfacet
facet normal -0.1 0.1 -1
outer loop
vertex 9 -29.2 0
vertex 9 -17.2 0.9
vertex 17.6 -17.2 0
endloop
endfacet
facet normal 0 -0.2 1
outer loop
vertex 23.2 -39.2 43.2
vertex 28.1 -43.7 42.1
vertex 25.3 -39.6 43
endloop
endfacet
facet normal 1 0.1 -0.1
outer loop
vertex 23.5 -17.1 9.1
vertex 24.8 -8.6 22.2
vertex 25.4 -13.2 23.7
endloop
endfacet
facet normal -0.8 0 0.6
outer loop
vertex 19 -17.2 3.7
vertex 17.7 -17.2 1.9
vertex 19.7 -29.2 4
endloop
endfacet
facet normal 0.6 -0.1 0.8
outer loop
vertex 21.2 -20.6 4.8
vertex 20.4 -17.2 5.8
vertex 20.2 -20.1 5.7
endloop
endfacet
facet normal 0 1 0
outer loop
vertex 18.5 -17.2 6.4
vertex 20.7 -17.2 7.5
vertex 20.4 -17.2 6.5
endloop
endfacet
facet normal 1 0.1 -0.2
outer loop
vertex 20.9 -15.6 47.9
vertex 21.1 -18.6 47.9
vertex 20.4 -12.9 46.8
endloop
endfacet
facet normal 0.4 0.1 -0.9
outer loop
vertex 22.7 -17.2 7.6
vertex 22.4 -22.2 7.1
vertex 20.4 -17.2 6.5
endloop
endfacet
facet normal -0.1 0.1 1
outer loop
vertex 17.7 -17.2 1.9
vertex 9 -17.2 0.9
vertex 9 -29.2 1.8
endloop
endfacet
facet normal 0.6 0 0.8
outer loop
vertex 25.4 -7.5 29.2
vertex 27.8 -6.8 27.4
vertex 26 -5.7 28.8
endloop
endfacet
facet normal -0.8 -0.6 0
outer loop
vertex 24.8 -41.4 40
vertex 23.2 -39.2 43.2
vertex 24 -40.2 39.3
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 22.9 -32.4 52.1
vertex 21.6 -30.1 52.1
vertex 19.8 -30.9 52.1
endloop
endfacet
facet normal 0 1 -0.1
outer loop
vertex 29.7 -5.7 23.5
vertex 24.7 -5.8 22.4
vertex 28 -5.7 23.6
endloop
endfacet
facet normal 1 0.3 0.1
outer loop
vertex 25.3 -39.6 43
vertex 25.9 -40.4 40.1
vertex 24.3 -36.6 44.6
endloop
endfacet
facet normal 0.7 0.2 0.7
outer loop
vertex 20.2 -20.1 5.7
vertex 21.5 -22.4 5.3
vertex 21.2 -20.6 4.8
endloop
endfacet
facet normal 0.9 0.1 -0.4
outer loop
vertex 25.3 -39.4 19.5
vertex 26.3 -35.8 22.8
vertex 26.5 -38.6 22.8
endloop
endfacet
facet normal -1 -0.2 -0.1
outer loop
vertex 25.1 -40.5 22.9
vertex 24.6 -40.7 30.9
vertex 24.6 -38 22.8
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 17.5 -32.5 52.1
vertex 22.9 -32.4 52.1
vertex 19.8 -30.9 52.1
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex 9 -29.2 1.8
vertex 9 -29.2 0
vertex 18.1 -29.2 0
endloop
endfacet
facet normal 1 0.1 -0.2
outer loop
vertex 21.5 -26.8 46.3
vertex 20.4 -12.9 46.8
vertex 21.1 -18.6 47.9
endloop
endfacet
facet normal -0.9 0.5 -0.1
outer loop
vertex 25.5 -8.4 23.7
vertex 23.9 -11.2 23.4
vertex 24.5 -9.6 26.1
endloop
endfacet
facet normal 0.5 0.3 -0.8
outer loop
vertex 26 -43.7 38.3
vertex 26.6 -42.1 39.5
vertex 28.9 -43.7 40.4
endloop
endfacet
facet normal 0.8 0 -0.6
outer loop
vertex 22.4 -25.5 6.8
vertex 21.6 -25.4 5.7
vertex 22.2 -23 6.5
endloop
endfacet
facet normal 0 -1 0
outer loop
vertex 26 -43.7 38.3
vertex 28.9 -43.7 40.4
vertex 27.1 -43.7 40.4
endloop
endfacet
facet normal -0.6 -0.7 0.2
outer loop
vertex 28.1 -43.7 42.1
vertex 23.2 -39.2 43.2
vertex 24.8 -41.4 40
endloop
endfacet
facet normal 1 0.1 0.1
outer loop
vertex 26.7 -43.7 31.5
vertex 26.6 -41.1 31.1
vertex 26 -41.2 38.3
endloop
endfacet
facet normal 0 1 0
outer loop
vertex 23 -5.8 22.4
vertex 28 -5.7 23.6
vertex 24.7 -5.8 22.4
endloop
endfacet
facet normal 0.7 0 -0.7
outer loop
vertex 18.1 -29.2 0
vertex 17.6 -17.2 0
vertex 21.5 -29.2 3.8
endloop
endfacet
facet normal 1 0 0.2
outer loop
vertex 21.3 -25.8 4.5
vertex 21.5 -29.2 3.8
vertex 21.2 -20.6 4.8
endloop
endfacet
facet normal 0.9 0.2 -0.4
outer loop
vertex 26.5 -38.6 22.8
vertex 27.1 -40.9 22.9
vertex 26.6 -41.2 21.7
endloop
endfacet
facet normal 1 0 0.1
outer loop
vertex 21.5 -29.2 3.8
vertex 21.2 -17.2 4.3
vertex 21.2 -20.6 4.8
endloop
endfacet
facet normal 0.9 0 -0.5
outer loop
vertex 21 -13.3 48.5
vertex 23 -14 52.1
vertex 22 -16.9 50.3
endloop
endfacet
facet normal 0.6 -0.2 -0.8
outer loop
vertex 26.8 -9.3 23.8
vertex 25.4 -13.2 23.7
vertex 25.6 -11.6 23.4
endloop
endfacet
facet normal 0 1 -0.1
outer loop
vertex 23.5 -17.1 9.1
vertex 22.7 -17.2 7.6
vertex 21.6 -17.1 9.1
endloop
endfacet
facet normal 0.7 -0.4 -0.5
outer loop
vertex 22.4 -25.5 6.8
vertex 20.4 -27.6 6
vertex 21.6 -25.4 5.7
endloop
endfacet
facet normal 0.9 0 -0.4
outer loop
vertex 21.3 -25.8 4.5
vertex 21.2 -20.6 4.8
vertex 21.5 -22.4 5.3
endloop
endfacet
facet normal 0 0 1
outer loop
vertex 21.5 -18.3 52.1
vertex 21.7 -28.3 52.1
vertex 22.9 -32.4 52.1
endloop
endfacet
facet normal 0 1 0
outer loop
vertex 23.3 -5.7 29.4
vertex 22.3 -5.7 32.1
vertex 24.4 -5.7 30.6
endloop
endfacet
facet normal -1 -0.1 -0.1
outer loop
vertex 23.5 -13.2 23.3
vertex 23.8 -16.4 23
vertex 21.5 -14.8 44.6
endloop
endfacet
facet normal -0.5 0 -0.9
outer loop
vertex 18.9 -34.6 46.6
vertex 18.6 -12.7 46.1
vertex 21.5 -14.8 44.6
endloop
endfacet
facet normal -0.2 -0.1 -1
outer loop
vertex 23.1 -29.1 7.1
vertex 22.4 -25.5 6.8
vertex 22.2 -23 6.5
endloop
endfacet
facet normal 0 1 0
outer loop
vertex 21.2 -17.2 4.7
vertex 21.2 -17.2 4.3
vertex 20.4 -17.2 5.8
endloop
endfacet
facet normal -0.5 -0.2 0.8
outer loop
vertex 18.7 -27.6 6
vertex 18.4 -29.2 5.5
vertex 21.4 -29.2 7.1
endloop
endfacet
facet normal 0.9 0.1 0.4
outer loop
vertex 20.9 -12.6 45.7
vertex 20.4 -12.9 46.8
vertex 21.5 -26.8 46.3
endloop
endfacet
facet normal 1 0.1 0.1
outer loop
vertex 23.1 -12.2 44.6
vertex 23.3 -15 44.7
vertex 24.8 -11.2 29.6
endloop
endfacet
facet normal 0.9 0.1 -0.4
outer loop
vertex 22.4 -22.2 7.1
vertex 23.1 -29.1 7.1
vertex 22.2 -23 6.5
endloop
endfacet
facet normal 1 0.1 -0.3
outer loop
vertex 21.5 -34.6 46.6
vertex 22 -29.1 49.9
vertex 22.9 -32.4 52.1
endloop
endfacet
facet normal 1 0.2 0.1
outer loop
vertex 26.6 -41.1 31.1
vertex 27.1 -40.9 22.9
vertex 26.5 -38.6 22.8
endloop
endfacet
facet normal 0.3 0 -0.9
outer loop
vertex 20.3 -20 6.5
vertex 20.4 -17.2 6.5
vertex 22.4 -22.2 7.1
endloop
endfacet
facet normal 1 0 0.1
outer loop
vertex 26.3 -35.8 22.8
vertex 25.4 -13.2 23.7
vertex 24.3 -36.6 44.6
endloop
endfacet
facet normal -0.9 -0.5 0
outer loop
vertex 24 -40.2 39.3
vertex 23.2 -39.2 43.2
vertex 24.6 -40.7 30.9
endloop
endfacet
facet normal -0.8 -0.1 0.5
outer loop
vertex 21.1 -22.3 7.5
vertex 21.4 -29.2 7.1
vertex 21.6 -17.1 9.1
endloop
endfacet
facet normal 0 1 0
outer loop
vertex 26 -5.7 28.8
vertex 23.3 -5.7 29.4
vertex 24.4 -5.7 30.6
endloop
endfacet
endsolid lightbox
```

*A lighter copy, so this page stays quick. The [full model](docs/models/light-box-v10.stl) opens in 3D too.*

<details>
<summary><b>Two details up close:</b> the ball mount and the drawer</summary>

| The ball mount | The drawer |
|:---:|:---:|
| ![The ring with the ball, above its mount on the lid](docs/pictures/box-v10-ball-mount.jpg) | ![The drawer sliding out of the back](docs/pictures/box-v10-drawer.jpg) |

*Computer renders of my own print files. The ball is drawn in; the drone is a 3D model of the Mini 2.*

</details>

### 2. Eyes

Two old Oculus Rift sensors, made for following a virtual reality headset, now follow the ball. They see only infrared,
and the ball blinks in a rhythm that no lamp has. Windows does not see them as cameras, so I wrote a
program that reads them directly, building on an open-source driver. Together they tell where the drone is, about 46 times a second.

### 3. A brain

A C++ engine compares where the drone *is* with where the drawing wants it to *be*, and decides how fast to fly. The
drone is always a little off. The loop always pulls it back.

### 4. A voice

The drone only trusts its own remote. So an Android tablet, plugged into that remote, runs an app I wrote on DJI's
official SDK. The laptop talks to the tablet, the tablet to the remote, the remote to the drone.

```mermaid
flowchart LR
    drawing["Drawing<br/>points, times, colours"] --> engine
    subgraph laptop [Laptop]
        eyes["Eyes<br/>find the blinking ball"] -- "where it is" --> engine["Brain<br/>decides the speed"]
    end
    engine -- "speed, over WiFi" --> tablet["Voice<br/>Android tablet<br/>with speed limits"]
    tablet -- USB --> remote[DJI remote] --> drone["DJI Mini 2"]
    engine -- "colour, over WiFi" --> light["Pen<br/>light + infrared ball"]
    light --- drone
    drone -. "infrared blinks" .-> sensors["2 Oculus Rift<br/>sensors"] -- USB --> eyes
```

### And a rehearsal room

Every drawing flies on the computer first, with the delay and drift of a real drone, and plays back in a 3D viewer. This
fox has only flown there so far:

![The 3D viewer playing back a simulated fox](docs/pictures/viewer-simulated-fox.png)

## What went wrong

Most of what I learned came from here.

| What happened | What was really going on | What I changed |
|---|---|---|
| **It climbed towards the ceiling.** | One sensor was following another bright spot, and thought the drone was too low. | If the two sensors disagree on the height, neither is trusted. |
| **It bounced off a wall that wasn't there.** | The code turned my crooked room into a much smaller straight box. | It now uses the real, crooked walls. |
| **It hit a real wall.** | Someone stepped in front of a sensor, and the drone was blind. | After 5 seconds without sight, the pilot gets the drone back. That has since worked on the real drone. |
| **Every line shivered.** | Not the steering. The drawing kept waiting for the drone: stop and go, all the way through a word. | It waits less while the light is on. The next flight was the sea. |

The last one is my favourite. I suspected the steering, but first replayed the real flights in a calculation. When that
predicted 446 seconds for a flight that took 202, I knew not to trust it yet: two directions were swapped. Once it
matched reality, it pointed at the actual cause.

**The best read in this repository is [the night the drone started to draw](docs/story-2026-12-13.md):** one evening, a
crash, a first word, and a sea at one in the morning.

## From idea to sea

| 2026 | |
|---|---|
| **20 October** | The idea |
| **4 November** | First lines of C++ |
| **9 November** | First commands from my own code, in the air |
| **19 November** | Webcams turn out not to be enough. I go back to an idea I had rejected: the Rift sensors |
| **3 December** | First flight on those sensors, and the climb to the ceiling |
| **12 December** | First complete circles, 2.9 cm off the line on average |
| **13 December** | A crash, and later that evening the first complete word |
| **14 December, 01:04** | The sea |

Every step in between is in the [journey log](docs/journey-log.md), dead ends included.

## Where it stands

| | |
|---|---|
| **Flown for real** | Holding its place, circles, words, and a 3D drawing with the light switching between the lines |
| **Not right yet** | The light switches about 0.3 seconds too early, and my room, about 2 x 2 x 2 m, limits the size |
| **Only simulated or calculated** | More drawings, such as the fox, the tree, the rings and the knot |
| **Next** | Exact light timing, and one large drawing in a bigger space |

The [project report](docs/project-report.md) lists every part, with the evidence for it.

## Try it, or build your own

The [build guide](docs/build-guide.md) goes from parts and wiring to the first drawing.

To try the engine without a drone, on Windows with Visual Studio 2022 Build Tools ("Desktop development with C++") and
CMake 3.25 or newer (the first build also compiles OpenCV, so it takes a while):

```bash
cmake --preset windows-msvc
cmake --build --preset debug
ctest --preset debug
```

## Where to find what

| I want to see... | Look in |
|---|---|
| How the drone is steered | [`engine/src/hold_session.cpp`](engine/src/hold_session.cpp) and [`axis_hold.cpp`](engine/src/axis_hold.cpp) |
| How the sensors are calibrated in flight | [`engine/src/calibration.cpp`](engine/src/calibration.cpp) |
| How it stays away from the walls | [`engine/src/flight_space.cpp`](engine/src/flight_space.cpp) |
| When it gives up and returns control to the pilot | [`engine/include/lpd/control_watch.hpp`](engine/include/lpd/control_watch.hpp) |
| How the blinking marker is found and followed | [`experiments/rift-sensor/`](experiments/rift-sensor/README.md) |
| How a drawing becomes a path | [`engine/apps/shape_path_main.cpp`](engine/apps/shape_path_main.cpp), results in [`paths/`](paths) |
| The program that flies | [`engine/apps/tracker_main.cpp`](engine/apps/tracker_main.cpp) |
| The tests | [`engine/tests/`](engine/tests) |
| The tablet app (Kotlin) | [`bridge-android/`](bridge-android) |
| The light's firmware (Arduino C++) | [`firmware/esp32-light/`](firmware/esp32-light/esp32-light.ino) |
| The 3D viewer (TypeScript, three.js) | [`viewer/`](viewer) |
| The box for the light (3D model) | [`docs/models/`](docs/models/light-box-v10.stl) |
| Wiring and design decisions | [`docs/hardware/`](docs/hardware/breadboard-ledstrip.svg), [`docs/decisions/`](docs/decisions/0001-build-system.md) |

## Built on

[OpenCV](https://opencv.org), [libusb](https://libusb.info), [GoogleTest](https://github.com/google/googletest),
[Rerun](https://rerun.io), [three.js](https://threejs.org) and the DJI Mobile SDK. Reading the Rift sensors is based on
the open driver by Philipp Zabel and Jan Schmidt in [OpenHMD](https://github.com/thaytan/OpenHMD) (Boost Software
License 1.0).
