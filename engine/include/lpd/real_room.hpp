#pragma once
// A copy of the real room of 2026-12-12 for the simulator: where both Rift sensors stood and how
// their lenses bend, fitted to what they saw during that flight and to its calibration moves.
// Metres from that flight's first home. Check: the four floor corners, marked by flying to them,
// came out at the same height within 2 cm, which the fit was not told.

#include <vector>

#include "lpd/rift_sim.hpp"

namespace lpd {

// size: the same room that many times as big, as a stand-in for a bigger one. The sensors then see
// its corners at the same spots. How bright the marker still is that far away is not simulated.
inline RiftSimParams real_room(double size = 1.0) {
    RiftSimParams room;
    room.front_camera = SimCamera{.position_m = {-0.5493, 2.5372, 0.4733},
                                  .look = {0.3618, -0.9231, -0.1301},
                                  .image_right = {-0.9246, -0.3732, 0.0766},
                                  .image_down = {-0.1193, 0.0926, -0.9885},
                                  .fx_px = 728.1,
                                  .fy_px = 728.1,
                                  .bend = 0.355};
    room.side_camera = SimCamera{.position_m = {-2.6162, 0.4115, 0.8333},
                                 .look = {0.9671, -0.1918, -0.1673},
                                 .image_right = {-0.1912, -0.9814, 0.0199},
                                 .image_down = {-0.1680, 0.0127, -0.9857},
                                 .fx_px = 728.1,
                                 .fy_px = 728.1,
                                 .bend = 0.355};
    for (auto* camera : {&room.front_camera, &room.side_camera})
        (*camera)->position_m = (*camera)->position_m * size;
    return room;
}

// The corners marked in that room, in the order of box_walls.hpp.
inline std::vector<Vec3> real_room_corners_m(double size = 1.0) {
    std::vector<Vec3> corners_m{{-0.6588, 0.7195, -0.5386}, {0.5592, 0.7052, -0.5593},
                                {0.6164, -0.5063, -0.5578}, {-0.6527, -0.7357, -0.5381},
                                {-1.2953, 0.7969, 0.9458},  {1.1106, 0.6957, 0.8754},
                                {0.6642, -0.6660, 0.8605},  {-1.0282, -0.5332, 0.8198}};
    for (Vec3& corner_m : corners_m) corner_m = corner_m * size;
    return corners_m;
}

}  // namespace lpd
