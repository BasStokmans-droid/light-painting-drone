# Light Painting Drone

A DJI Mini 2 that paints pictures in the air with a self-built RGBW light, steered by a C++ engine: simulated first,
then flown for real. A portfolio project for drone choreography.

**Read the [project report](docs/project-report.md)** for the design, results and current status, or the
[journey log](docs/journey-log.md) for the step-by-step story. Short on time? Read
[the night the drone started to draw](docs/story-2026-12-13.md).

**Status:** on 14 December 2026 the real drone flew a complete 3D drawing about 2 m wide, indoors, in 122 seconds, with
the light switching between the lines. Two Oculus Rift sensors tell the code where the drone is. Next: switching the
light exactly on time, and a larger space.

## Layout

| Folder | What |
|---|---|
| `engine/` | C++20 engine and simulator, with tests |
| `viewer/` | 3D replay of flights (TypeScript, three.js) |
| `bridge-android/` | Android app between the laptop and the DJI remote (Kotlin) |
| `firmware/esp32-light/` | Firmware for the RGBW light |
| `tools/` | Python tools for testing the bridge |
| `docs/` | Report, journey log, hardware, design decisions |

## Build and test (Windows)

Needs Visual Studio 2022 Build Tools ("Desktop development with C++") and CMake 3.25+.

```bash
cmake --preset windows-msvc
cmake --build --preset debug
ctest --preset debug
```
