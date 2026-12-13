#pragma once
// Copies of the real room for the simulator: where both Rift sensors stood, how their lenses bend,
// and the corners that were marked (in the order of box_walls.hpp).

#include <vector>

#include "lpd/rift_sim.hpp"

namespace lpd {

struct RealRoom {
    SimCamera front;
    SimCamera side;
    std::vector<Vec3> corners_m;

    RiftSimParams sensors() const {
        RiftSimParams params;
        params.front_camera = front;
        params.side_camera = side;
        return params;
    }
};

// Fitted to what both sensors saw during the flight of 2026-12-12 and to its calibration moves.
// Metres from that flight's first home. Check: the four floor corners, marked by flying to them,
// came out at the same height within 2 cm, which the fit was not told.
inline RealRoom room_of_12_dec() {
    return {.front = SimCamera{.position_m = {-0.5493, 2.5372, 0.4733},
                               .look = {0.3618, -0.9231, -0.1301},
                               .image_right = {-0.9246, -0.3732, 0.0766},
                               .image_down = {-0.1193, 0.0926, -0.9885},
                               .fx_px = 728.1,
                               .fy_px = 728.1,
                               .bend = 0.355},
            .side = SimCamera{.position_m = {-2.6162, 0.4115, 0.8333},
                              .look = {0.9671, -0.1918, -0.1673},
                              .image_right = {-0.1912, -0.9814, 0.0199},
                              .image_down = {-0.1680, 0.0127, -0.9857},
                              .fx_px = 728.1,
                              .fy_px = 728.1,
                              .bend = 0.355},
            .corners_m = {{-0.6588, 0.7195, -0.5386},
                          {0.5592, 0.7052, -0.5593},
                          {0.6164, -0.5063, -0.5578},
                          {-0.6527, -0.7357, -0.5381},
                          {-1.2953, 0.7969, 0.9458},
                          {1.1106, 0.6957, 0.8754},
                          {0.6642, -0.6660, 0.8605},
                          {-1.0282, -0.5332, 0.8198}}};
}

// The sensors moved and the corners marked again, on 2026-12-13. Metres from the middle. Fitted to
// the marking flight only, which says nothing about size. The size comes from the drone's lowest
// hover: on 12 December that was 0.52 m above the floor, and it is taken to be the same here.
inline RealRoom room_of_13_dec() {
    return {.front = SimCamera{.position_m = {-0.1004, 2.2936, 0.2728},
                               .look = {0.0000, -0.9906, -0.1367},
                               .image_right = {-0.9964, -0.0116, 0.0839},
                               .image_down = {-0.0847, 0.1362, -0.9871},
                               .fx_px = 728.1,
                               .fy_px = 728.1,
                               .bend = 0.355},
            .side = SimCamera{.position_m = {-2.3026, 0.5359, 0.5982},
                              .look = {0.9607, -0.2525, -0.1157},
                              .image_right = {-0.2560, -0.9665, -0.0164},
                              .image_down = {-0.1077, 0.0454, -0.9932},
                              .fx_px = 728.1,
                              .fy_px = 728.1,
                              .bend = 0.355},
            .corners_m = {{-0.5103, 0.7664, -0.7090},
                          {0.7286, 0.9979, -0.7090},
                          {0.6883, -0.8955, -0.7090},
                          {-0.5551, -0.7358, -0.7090},
                          {-0.8693, 0.8730, 0.7636},
                          {0.6973, 1.0289, 0.5951},
                          {0.8278, -1.1475, 0.6527},
                          {-1.0073, -0.8875, 0.8247}}};
}

}  // namespace lpd
