# Light Painting Drone

A DJI Mini 2 that paints pictures in the air with a self-built RGBW light, steered by a C++ engine: simulated first,
then flown for real. A portfolio project for drone choreography.

**Read the [project report](docs/project-report.md)** for the design, results and current status, or the
[journey log](docs/journey-log.md) for the step-by-step story.

**Status:** the light, simulator, 3D viewer and the laptop-to-drone link work. The drone has not yet flown under
code control.

## Layout

| Folder | What |
|---|---|
| `engine/` | C++20 engine and simulator, with tests |
| `viewer/` | 3D replay of flights (TypeScript, three.js) |
| `bridge-android/` | Android app between the laptop and the DJI remote (Kotlin) |
| `firmware/esp32-light/` | Firmware for the RGBW light |
| `tools/` | Python tools for testing the bridge |
| `learn/explainer/` | Generator for a C++ explainer video about this code |
| `docs/` | Report, journey log, roadmap, research, design decisions |

## Build and test (Windows)

Needs Visual Studio 2022 Build Tools ("Desktop development with C++") and CMake 3.25+.

```bash
cmake --preset windows-msvc
cmake --build --preset debug
ctest --preset debug
```
