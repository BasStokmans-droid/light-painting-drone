# 0001: CMake with presets, dependencies via FetchContent

**Date:** 2026-11-04 · **Status:** accepted

## Decision

- Build with **CMake** (minimum 3.25) using **CMakePresets.json**, compiler **MSVC** (Visual Studio 2022 Build Tools).
- Get third-party libraries (GoogleTest now; Eigen, nlohmann/json, Rerun later) with CMake's **FetchContent**, each pinned to one release.
- Treat compiler warnings as errors (`/W4 /WX` on MSVC).

## Why

- CMake is the standard build tool in C++ robotics; presets turn "how do I build this?" into one command.
- FetchContent needs no extra tool: CMake downloads the exact version on first configure. Rerun's C++ SDK is officially distributed this way.
- Warnings as errors catch mistakes (unused variables, risky conversions) the moment they appear.

## Alternatives considered

- **vcpkg:** a real package manager, better for many or heavy dependencies. Extra tool to install and learn. Revisit if builds get slow (OpenCV is the likely trigger).
- **Hand-written Visual Studio solution:** Windows-only, hard to review in git.
