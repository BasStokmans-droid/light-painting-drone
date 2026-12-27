# Light Painting Drone

A small consumer drone that draws in the air with light, indoors, steered by a computer.

![The sea flight of 14 December 2026, as both tracking sensors saw it](docs/pictures/sea-flight-as-the-sensors-saw-it.svg)

*A real flight, not a simulation: a jellyfish, a fish, two cells, seaweed and a seabed, flown in one go in 122 seconds
on 14 December 2026. Drawn from the flight log: every line is where the two sensors saw the drone, in the colour its
light was told to have. Dashed: flying with the light off.*

The drone is a DJI Mini 2, which was never made for this. Indoors it does not know exactly where it is, and there is no
socket to plug a computer into. This project adds both: a home-made light with an infrared marker, two old Oculus Rift
sensors that follow that marker, a C++ engine that steers, and a tablet app that passes the commands on.

## How it works

```mermaid
flowchart LR
    path["Drawing<br/>(points, times, colours)"] --> engine
    subgraph laptop [Laptop]
        view["rift_view<br/>finds the blinking marker"] -- "where the drone is" --> engine["lpd_tracker<br/>compares with the drawing,<br/>decides the speed"]
    end
    engine -- "speed, over WiFi" --> tablet["Android tablet<br/>safety limits"]
    tablet -- USB --> remote[DJI remote] --> drone["DJI Mini 2"]
    engine -- "colour, over WiFi" --> light["ESP32 light<br/>+ infrared marker"]
    light --- drone
    drone -. "infrared blinks" .-> sensors["2 Oculus Rift sensors"] -- USB --> view
```

Many times a second: see where the drone is, compare that with where the drawing wants it, send a speed. The drone is
always a little off, and the loop always pulls it back.

## The story in short

1. **A light.** Eight RGBW LEDs and an ESP32 on the drone, controlled over WiFi.
2. **A simulator.** Drawings fly on the computer first, and a 3D viewer shows the result.
3. **A way in.** The Mini 2 only listens to its own remote, so a tablet app on DJI's official SDK became the bridge.
4. **Webcams, and why they were not enough.** They held the drone in place sideways, but mixed up the light with lamps
   and reflections, and saw nothing when the light was off.
5. **Oculus Rift sensors.** They see only infrared, and the marker blinks in a rhythm no lamp has.
6. **First flights.** A climb towards the ceiling, a wall that wasn't there, and two complete circles.
7. **It draws.** One night: a crash, a first word, and at one in the morning a sea in 3D.

Read [the night the drone started to draw](docs/story-2026-12-13.md) for the best part, or the
[journey log](docs/journey-log.md) for every step, including everything that went wrong.

## Where it stands

| | |
|---|---|
| **Flown on the real drone** | Holding its place, circles, words, and a 3D drawing with the light switching between the lines |
| **Not right yet** | The light switches about 0.3 s too early; the room, about 2 x 2 x 2 m, limits the size |
| **Only calculated or simulated** | Several more drawings, such as the fox, the tree, the rings and the knot |
| **Next** | Exact light timing, and one large drawing in a bigger space |

The [project report](docs/project-report.md) has the full status, with the evidence for each part.

## Build your own

The [build guide](docs/build-guide.md) goes from parts and wiring to the first drawing, in order.

To try the engine without any hardware, on Windows with Visual Studio 2022 Build Tools ("Desktop development with C++")
and CMake 3.25 or newer. The first build also compiles OpenCV, so it takes a while.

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
| Wiring and design decisions | [`docs/hardware/`](docs/hardware/breadboard-ledstrip.svg), [`docs/decisions/`](docs/decisions/0001-build-system.md) |

## Built on

[OpenCV](https://opencv.org), [libusb](https://libusb.info), [GoogleTest](https://github.com/google/googletest),
[Rerun](https://rerun.io), [three.js](https://threejs.org) and the DJI Mobile SDK. Reading the Rift sensors is based on
the open driver by Philipp Zabel and Jan Schmidt in [OpenHMD](https://github.com/thaytan/OpenHMD) (Boost Software
License 1.0).
