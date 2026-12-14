#pragma once
// Which corners of the flight space belong together, for every window that draws it. Only
// numbers, so rift_view can use it without the rest of the engine.

#include <array>
#include <cstddef>

namespace lpd {

// The order the corners are marked in: round the four low ones, then the same round for the high
// ones. So corner i + 4 is above corner i.
constexpr std::size_t kBoxCorners = 8;

// The floor, the ceiling and the four walls, each as its corners in a round.
constexpr std::array<std::array<std::size_t, 4>, 6> kBoxWalls{
    {{0, 1, 2, 3}, {4, 5, 6, 7}, {0, 1, 5, 4}, {1, 2, 6, 5}, {2, 3, 7, 6}, {3, 0, 4, 7}}};

}  // namespace lpd
