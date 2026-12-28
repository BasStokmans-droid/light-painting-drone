# Light Painting Drone: project report

**Author:** Bas Stokmans · **Status as of:** 2026-12-27

A DJI Mini 2 that paints pictures in the air with a self-built RGBW light, steered by a C++ engine made for it.
I started this project to show what I can do for a drone choreography role: turning an idea into motion and
light, with safety and testing built in from the start.

**Where it stands today.** The drone draws. On 14 December it flew a complete 3D drawing about 2 m wide, indoors, in
122 seconds, steered by two Oculus Rift sensors and with the light switching between the lines. Before that it wrote a
word three times. The light still switches about 0.3 seconds too early, and the room limits the size. How that day went
is in [the night the drone started to draw](story-2026-12-13.md). How to build it yourself is in the
[build guide](build-guide.md).

![The sea flight, as both sensors saw it](pictures/sea-flight-as-the-sensors-saw-it.svg)

*The sea of 14 December, drawn from the flight log: where the sensors saw the drone, in the colour its light was told
to have.*

## From idea to sea

| 2026 | |
|---|---|
| **20 October** | The idea |
| **4 November** | First lines of C++ |
| **9 November** | First commands from code, in the air |
| **19 November** | Webcams turn out not to be enough. Back to an idea rejected earlier: the Rift sensors |
| **3 December** | First flight on those sensors, and the climb to the ceiling |
| **12 December** | First complete circles, 2.9 cm off the line on average |
| **13 December** | A crash, and later that evening the first complete word |
| **14 December, 01:04** | The sea |

## Status at a glance

| Part | Status | Evidence |
|---|---|---|
| RGBW light on ESP32-C3, on USB and battery | Works on hardware | Colours set over WiFi from web page and UDP |
| Simulator with delay, inertia and drift | Works, simulation only | Part of the 184 automated tests (66 for the core, 118 for tracking and flying), all passing |
| Show checks (area, speed, time) | Works | Tests; the fox and sun pass, too-fast shows are rejected |
| 3D viewer with long-exposure light trail | Works | Replays recorded flights |
| Simulated flight driving the real LED | Works on hardware | Fox show ran on the real strip over WiFi |
| Android bridge: laptop to tablet to remote to drone | Works on hardware | Reports `DJI Mini 2`, connected, live battery level |
| Live camera image on the tablet | Works on hardware | Screenshot of the running app |
| Ground station screen with live telemetry | Works on the ground | Altitude, speed, heading, satellites and links from the drone; Land, Stop and Remote Takeover not yet tested on this screen |
| Virtual Stick accepted by the Mini 2 | Works on the ground | Switched on and off from code, zero speed, not flying |
| Colour wheel on the tablet drives the light | Works on hardware | Tapped red on the wheel, the strip turned red |
| Webcam finds the LED | Works on hardware, by hand, in a dark room | Follows the strip; needs the main lights off; not yet tested on the drone |
| Home point: offset from a saved spot, on screen and in a CSV log | Works on hardware | Used in flight to measure the nudges and the hold; offset is in camera pixels |
| Delay from LED on to camera seeing it | Measured | Median 136 ms (87 to 273 ms), 15 of 20 trials valid, includes WiFi to the ESP |
| Starting the motors from code | Works on the ground | Idle for 3 s, then off; the propellers were seen spinning and stopping; the drone stayed on the ground |
| Speed commands from code in flight | Accepted by the drone | Nudges of 30 cm and 50 cm ran while hovering indoors; Virtual Stick on and off worked |
| Moving the drone from code | Works on hardware | 8 nudges right, each seen by the camera as a sideways move in the same direction; the distance in centimetres is not measured yet |
| Holding the drone at home with the camera, sideways | Works on hardware, indoors | Back within 20 px of home 1.3 to 1.8 s after each nudge; then held within -21 to +29 px, longest 39 s. Without the hold it drifted up to 400 px |
| Second camera from the side | Works by hand, LED only | Both cameras at 30 fps; the side camera saw the LED in 31% of frames, so it needs another marker |
| Circle around home, upright and flat, on the two Rift sensors | Works on hardware, indoors | 12 Dec: both flown in full, 24 s each, 2.9 cm from the line on average and 8.6 cm at worst, measured by the sensors that steer it. On 3 Dec a false height alarm stopped both halfway |
| Calibration flight (C) from home, hold from the moment the code takes over | Works on hardware, indoors | Calibrated in both sensors, then held home steadily |
| Safety checks against a sensor following the wrong spot (jumps, fence, height) | Flown on hardware | On 3 Dec they wrongly stopped both circles. With the fixes, no false alarm during either circle on 12 Dec; no real wrong spot to catch in that flight |
| Simulated Rift room, fitted to the flight of 3 Dec | Works, simulation only | Reproduces the height alarm of 3 Dec. Calm air: 30 of 30 circles and paths finish, within 4.5 cm. Gusty air: 91 of 114, limited by the calibration (18% off on average) |
| A log of every flight, and what it says about the drone (`lpd_flight_fit`) | Works on hardware | The circle flight of 12 Dec: 0.56 s reaction sideways and 0.60 s forward (simulator: 0.55 s), 0.31 s up and down. Every flight since 13 Dec logged itself |
| Paths from a file (P) | Works on hardware, indoors | 13 and 14 Dec: a word flown in full three times (102, 145 and 202 s), then a 3D drawing of a sea about 2 m wide in 122 s, with the light switching between the lines. The path starts where it has the most room. The light goes on and off about 0.3 s too early |
| Going on with a stopped path (R) | Automated tests only | Dark back to just before where it stopped, then on |
| Giving the drone back to the remote by itself | Works on hardware | 13 Dec: when a sensor is blind for 5 s; also when the tablet stops answering or the pilot takes over |
| Copy of the real room, with the real tracker in it and a live 3D view | Works, simulation only | Fitted to the flight of 12 Dec; the old program got stuck 25 cm from home there, the real one 24 cm. Since 13 Dec also the new room, fitted to its marking flight |
| Flight space: eight corners marked with K, drawn see-through over the live sensor pictures | Marking works on hardware | 12 and 13 Dec: two whole real rooms marked by flying to their corners. The walls were then placed wrong and the drone bounced; rewritten to use both sensors together, with walls that push back. Flown with a word on 13 Dec |
| Holding in all three directions, with a learned push against steady drift | Works on hardware, indoors | Held home and flew every word and the sea this way on 13 and 14 Dec |
| Learning from one flight to the next | **Not started** | Planned, see [What comes next](#what-comes-next) |

## How the system works

```mermaid
flowchart TB
    file["Drawing: a text file with points, times and colours"] --> tracker
    subgraph laptop [Laptop]
        rift["rift_view: finds the marker by its blinking"] -- "UDP 9770: where it is in both pictures" --> tracker["lpd_tracker: checks, calibration, control"]
        tracker --> log["Flight log (CSV)"] --> fit["lpd_flight_fit: how the drone answers"]
    end
    sensors["Two Oculus Rift CV1 sensors"] -- "USB 3, about 46 pictures a second" --> rift
    tracker -- "UDP 9750: speeds" --> bridge["Bridge app on the tablet: speed limits, stops when the laptop is silent"]
    bridge -- "status" --> tracker
    bridge -- USB --> remote["DJI remote"] --> drone["DJI Mini 2"]
    tracker -- "UDP 4210: colour" --> light["ESP32-C3: RGBW strip and infrared marker, on the drone"]
    light -. "infrared, blinking 4 times a second" .-> sensors
```

| Component | Language | Folder | Role |
|---|---|---|---|
| Engine and simulator | C++20 | `engine/` | Tracking, calibration, control, safety checks, drawings, simulated drone and room |
| Sensor program | C++20, libusb | `experiments/rift-sensor/` | Reads the Rift sensors, finds and follows the marker |
| Viewer | TypeScript, three.js | `viewer/` | Replays simulated flights with a timeline; shows the simulated room live |
| Bridge | Kotlin, DJI Mobile SDK 4.18 | `bridge-android/` | UDP in, Virtual Stick out, status back |
| Light firmware | C++ (Arduino) | `firmware/esp32-light/` | Sets the LED colour from UDP or a web page |
| Test tools | Python | `tools/` | Talks to the bridge: status, ground test, flight test |

The split follows the work: C++ for everything that runs live, other languages for tools around it.

### Where to find what

| I want to see... | Look in |
|---|---|
| How the drone is steered | [`engine/src/hold_session.cpp`](../engine/src/hold_session.cpp) and [`axis_hold.cpp`](../engine/src/axis_hold.cpp) |
| How the sensors are calibrated in flight | [`engine/src/calibration.cpp`](../engine/src/calibration.cpp) |
| How it stays away from the walls | [`engine/src/flight_space.cpp`](../engine/src/flight_space.cpp) |
| When it gives up and returns control to the pilot | [`engine/include/lpd/control_watch.hpp`](../engine/include/lpd/control_watch.hpp) |
| How the blinking marker is found and followed | [`experiments/rift-sensor/`](../experiments/rift-sensor/README.md) |
| How a drawing becomes a path | [`engine/apps/shape_path_main.cpp`](../engine/apps/shape_path_main.cpp), results in [`paths/`](../paths) |
| The program that flies | [`engine/apps/tracker_main.cpp`](../engine/apps/tracker_main.cpp) |
| The tests | [`engine/tests/`](../engine/tests) |
| The tablet app (Kotlin) | [`bridge-android/`](../bridge-android) |
| The light's firmware (Arduino C++) | [`firmware/esp32-light/`](../firmware/esp32-light/esp32-light.ino) |
| The 3D viewer (TypeScript, three.js) | [`viewer/`](../viewer) |
| The box for the light (3D model) | [`docs/models/`](models/light-box-v10.stl) |
| Wiring and design decisions | [`docs/hardware/`](hardware/breadboard-ledstrip.svg), [`docs/decisions/`](decisions/0001-build-system.md) |

## Key design decisions

**Simulate first, then fly.** The controller only sees numbers, so it cannot tell a simulated drone from a real
one. Everything can be tested at a desk without risking the drone, and the simulated part can be swapped out later.

**A thin bridge instead of reverse engineering.** The Mini 2 only talks to its remote, and the remote only to a
phone or tablet. I considered reverse-engineering DJI's software and rejected it: licence terms, encryption, risk
of bricking the drone, and an official SDK already does the job. The bridge app only passes messages along.

**Safety rules live on the tablet, not on the laptop.** The bridge caps speed (1 m/s horizontal, 0.5 m/s vertical)
and zeroes the command when no new one arrives within 0.3 s. A bug or crash on the laptop cannot override that.

**Check shows before they fly.** `check_show` rejects a show that leaves the flying area, goes too fast, or has
time running backwards. A problem is found on the ground, not in the air.

**Infrared sensors instead of webcams.** Webcams only find the drone while its light is on, and mixed it up with lamps
and reflections. The Rift sensors see only infrared, so the marker stays visible while the drawing light is off. The
price was a driver swap and a program of our own to read them.

**Recognise the marker by its rhythm.** The brightest spot is not always the drone: a light bulb also gives off
infrared. The marker is dark for 50 ms, four times a second. A lamp never is, so it is dropped after a moment. Blinking
faster would not help: at about 46 pictures a second, a faster blink looks like a steady light.

**Fly ahead, then correct.** Every speed has three parts. The speed the drawing itself has at that point, a correction
that grows with how far the drone is off (the P of PID), and a slowly learned push against steady drift (the I). There
is no D: it has not been needed or tried so far, and it would react to every bit of noise in the measured position.

**The path waits for the drone.** A drawing has its own clock, and it slows down when the drone falls behind. Waiting
too soon made the drone stop and go, and the lines shake; waiting a little later made the sea smooth.

**When in doubt, don't steer.** A marker that jumps further than a drone can fly, or whose height the two sensors
disagree on, is not trusted. That direction then hovers. After 5 seconds without a sensor, the pilot gets the drone back.

**Draw like a pen plotter.** A show is a list of strokes. The drone flies to a stroke's start with the light off,
settles, and draws with the light on. Every run of a stroke then starts from the same state.

## Results so far

Complete drawings by the real drone, indoors, on 13 and 14 December:

| Drawing | Planned | Flown | Shake: half the time below / 90% of the time below |
|---|---|---|---|
| A word | 71 s | 102 s | 1.1 / 3.4 cm |
| The word with rays around it | 88 s | 145 s | 2.4 / 5.2 cm |
| The same, larger: 1.8 m wide | 134 s | 202 s | 1.4 / 5.3 cm |
| A sea in 3D, about 2 m wide | 103 s | 122 s | **0.7 / 2.2 cm** |

Shake is what is left of the flown line after smoothing it over 20 cm. It is measured by the sensors that also steer the
drone, so it compares the flights with each other; it is not an independent measurement. How far the light was from
its line was worked out for the large word: typically 8 cm, and within 16 cm for 90% of the time.

The very first results came from simulated flights, with assumed drone behaviour (0.15 s command delay, 0.3 s response time, 0.05 m/s drift). These
values are estimates and have not been measured on the real Mini 2.

| Show | Duration | Worst error | Mean error |
|---|---|---|---|
| Sun (circle, 1 m radius) | 9.5 s | 28.5 cm | 16.2 cm |
| Fox (7 strokes, sharp corners) | 49 s | 34.1 cm | 11.9 cm |

![The simulated fox](pictures/viewer-simulated-fox.png)

Those errors were the point of that stage. Plain feedback is too late on curves and corners, and the viewer shows it:
the fox's corners come out rounded and the shapes do not quite close.

## Link to the research

Mueller, Schoellig and D'Andrea (IROS 2012) describe the same problem: feedback can only react after an error has
occurred, while most of the error repeats from run to run. They adjust the commanded path between flights, so the
learned input acts sooner and with larger amplitude. In their experiments the error reached noise level after five
to six iterations, about 2 to 3 cm on average.

My plan follows that structure, on top of DJI's flight controller, using a coarse model of the drone. It has not
been implemented yet. Source: F. L. Mueller, A. P. Schoellig, R. D'Andrea, *Iterative learning of feed-forward
corrections for high-performance tracking*, IROS 2012.

## Problems solved along the way

| Problem | Cause | Fix |
|---|---|---|
| LED strip dark on power alone | Addressable LEDs need a data signal | Drive DIN from the ESP32 |
| First LED green, the rest whitish | ESP32's 3.3 V signal is marginal for a strip on 5 V, so bits are misread | Lower the strip's supply voltage slightly (USB rail) |
| Strip dead on battery, but worked with an accidental link between circuits | The two circuits had no working common ground; the ESP's header pins were not soldered properly | Solder the pins properly |
| Soldering station: wrong temperature reading, tingle from the tip | A cable short burned a resistor in the sensor circuit | Retired the station: internal damage cannot be trusted |
| ESP32 boot loop on first use | Blank flash; the chip keeps resetting | Upload through bootloader mode |
| Rerun SDK would not compile | Version 0.22 is incompatible with MSVC 17.14 | Upgrade to 0.24.1 |
| Sensors opened, but every picture failed | Windows problem with the WinUSB driver | The libusbK driver instead |
| One of the two sensors froze | Both on one USB controller, which has no room for two | One sensor per controller |
| Commands arrived nowhere, and everything looked fine | The router had given the tablet and the light new addresses | Check that the tablet answers; give the drone back when it does not |
| Drone kept drifting to one side | Feedback on the distance alone never quite cancels a steady push | Learn the push (the I of PID) |
| Marker lost during its own blinks | Its speed was worked out per picture, so two pictures close together gave enormous speeds | Smooth the speed over time |
| Shaking lines | The path stopped and started as soon as the drone was 2 cm behind | Wait later while the light is on |
| Android build failures | DJI SDK needs ConstraintLayout; its startup class was renamed in 4.18 | Add the dependency; use the new class name |

## Solved, cause not proven: the motors would not start

The Mini 2 first rejected the SDK's motor start on the ground (`Undefined Error`), and the motors also did not start
with the stick command on the remote. After a firmware update, the same SDK command worked. The update is the likely
cause, but only that one thing was tried, so this is not proven. The stick command has not been retested.

## What comes next

1. Switch the light as late as the drone is: about 0.3 seconds.
2. Take the scale from the two sensors instead of from the calibration flight.
3. Measure from how far the sensors still see the marker, and how exact they are there.
4. One large drawing in a larger space.
5. Learn between flights, following the paper above.
6. Python tools: image to strokes, and timing to music.

The step-by-step history is in [journey-log.md](journey-log.md).

## Build and run

Requires Visual Studio 2022 Build Tools with C++, CMake 3.25+, and Node.js.

```bash
cmake --preset windows-msvc
cmake --build --preset debug
ctest --preset debug
build\windows-msvc\engine\Debug\lpd_sim.exe --show fox
```

Then start the viewer from `viewer/` with `npm install` and `npm run dev`. Add `--esp <ip>` to the simulator to
drive the real light. The bridge needs your own DJI App Key in `bridge-android/secrets.properties`.
