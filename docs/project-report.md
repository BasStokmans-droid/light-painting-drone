# Light Painting Drone: project report

**Author:** Bas Stokmans · **Status as of:** 2026-11-08

A DJI Mini 2 that paints pictures in the air with a self-built RGBW light, steered by my own C++ engine.
I started this project to show what I can do for a drone choreography role: turning an idea into motion and
light, in C++ and Python, with safety and testing built in from the start.

**Where it stands today.** The light, the simulator, the 3D viewer and the link from my laptop to the drone all
work, and code can start and stop the motors with the drone on the ground. The drone has not yet flown under code
control: that is the next test.

## Status at a glance

| Part | Status | Evidence |
|---|---|---|
| RGBW light on ESP32-C3, on USB and battery | Works on hardware | Colours set over WiFi from web page and UDP |
| Simulator with delay, inertia and drift | Works, simulation only | 31 automated tests pass |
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
| A log of every flight, and what it says about the drone (`lpd_flight_fit`) | Works on a recorded flight | The circle flight of 12 Dec: 0.56 s reaction sideways and 0.60 s forward (simulator: 0.55 s), 0.31 s up and down. The automatic log has not been used in a flight yet |
| Paths from a file (P) | First word drawn on hardware, not yet a good picture | The upright 40 cm square and a word with the light switching between the lines. The path starts where it has the most room and waits for a drone that is behind. With `--fill` it becomes as big as fits between the walls. Not flown yet On 13 Dec the real drone drew six letters, about 4 cm off the line on average; the light was late and the letters too close. Both changed since, not flown yet. |
| Going on with a stopped path (R) | Automated tests only | Dark back to just before where it stopped, then on |
| Giving the drone back to the remote by itself | Works on hardware | 13 Dec: when a sensor is blind for 5 s; also when the tablet stops answering or the pilot takes over |
| Copy of the real room, with the real tracker in it and a live 3D view | Works, simulation only | Fitted to the flight of 12 Dec; the old program got stuck 25 cm from home there, the real one 24 cm. Since 13 Dec also the new room, fitted to its marking flight |
| Flight space: eight corners marked with K, drawn see-through over the live sensor pictures | Marking works on hardware | 12 and 13 Dec: two whole real rooms marked by flying to their corners. The walls were then placed wrong and the drone bounced; rewritten to use both sensors together, with walls that push back. Tested in simulation and on the recorded positions, not flown yet |
| Camera calibration, up/down and forward/back hold, learning layer | **Not started** | Planned, see [What comes next](#what-comes-next) |

## How the system works

```
Image + song ──► Python tools (planned) ──► show
                                             │
                                             ▼
                              C++ engine on the laptop
                              checks, show player, controller
                                 │                     │
                     UDP over WiFi (9750)      UDP over WiFi (4210)
                                 ▼                     ▼
                     Android bridge on tablet    ESP32-C3 + RGBW LEDs
                                 │ USB
                                 ▼
                     DJI remote ──► Mini 2
                                             │
                              recording (JSON) ──► 3D viewer
```

| Component | Language | Folder | Role |
|---|---|---|---|
| Engine and simulator | C++20 | `engine/` | Shows, safety checks, simulated drone, controller, recordings |
| Viewer | TypeScript, three.js | `viewer/` | Replays flights on a dark stage; timeline with tracking error |
| Bridge | Kotlin, DJI Mobile SDK 4.18 | `bridge-android/` | UDP in, Virtual Stick out, status back |
| Light firmware | C++ (Arduino) | `firmware/esp32-light/` | Sets the LED colour from UDP or a web page |
| Test tools | Python | `tools/` | Talks to the bridge: status, ground test, flight test |

The split follows the work: C++ for everything that runs live, other languages for tools around it.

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

**Draw like a pen plotter.** A show is a list of strokes. The drone flies to a stroke's start with the light off,
settles, and draws with the light on. Every run of a stroke then starts from the same state.

## Results so far

Simulated flights, with assumed drone behaviour (0.15 s command delay, 0.3 s response time, 0.05 m/s drift). These
values are estimates and have not been measured on the real Mini 2.

| Show | Duration | Worst error | Mean error |
|---|---|---|---|
| Sun (circle, 1 m radius) | 9.5 s | 28.5 cm | 16.2 cm |
| Fox (7 strokes, sharp corners) | 49 s | 34.1 cm | 11.9 cm |

The errors are the point of this stage. Plain feedback is too late on curves and corners, and the viewer shows it:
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
| Android build failures | DJI SDK needs ConstraintLayout; its startup class was renamed in 4.18 | Add the dependency; use the new class name |

## Solved, cause not proven: the motors would not start

The Mini 2 first rejected the SDK's motor start on the ground (`Undefined Error`), and the motors also did not start
with the stick command on the remote. After a firmware update, the same SDK command worked. The update is the likely
cause, but only that one thing was tried, so this is not proven. The stick command has not been retested.

## What comes next

1. Run the first flight test: 30 cm sideways and back from code.
2. Measure the drone's real delay and inertia, and put those values in the simulator.
3. Steer ahead by the measured delay.
4. Add a simulated camera with noise and delay, plus safety rules for a lost signal.
5. Track the LED with a webcam in C++ (OpenCV) and close the loop.
6. Learn between flights, following the paper above.
7. Python tools: image to strokes, and timing to music.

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
