# Light Painting Drone

A DJI Mini 2 paints pictures in the air with a self-built RGBW light, synced to music.
A C++ engine flies the show (first in simulation, then on the real drone); Python tools prepare shows and analyse flights.

## Layout

| Folder | What |
|---|---|
| `engine/` | C++ library, apps and tests |
| `docs/decisions/` | Why the project is built the way it is |

## Build and test (Windows)

Needs Visual Studio 2022 Build Tools ("Desktop development with C++") and CMake 3.25+.

```bash
cmake --preset windows-msvc
cmake --build --preset debug
ctest --preset debug
```
