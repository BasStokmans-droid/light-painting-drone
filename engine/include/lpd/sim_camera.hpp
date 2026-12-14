#pragma once
// A simulated camera, for testing the tracking without the sensors: a pinhole camera somewhere in
// the room that turns a point into a pixel. Nearer things move more pixels per metre, as with a
// real sensor, so a drone flying toward a camera looks bigger and shifts in the picture even at
// the same height. Those are the effects a fixed scale (pixels per metre) gets wrong.

#include <optional>

#include "lpd/vec3.hpp"

namespace lpd {

struct SimCamera {
    Vec3 position_m;       // where the camera is
    Vec3 look;             // the direction it looks in (length 1)
    Vec3 image_right;      // the world direction that moves a point right in the picture (length 1)
    Vec3 image_down;       // and down in the picture (length 1)
    double fx_px = 500.0;  // pixels per unit of sideways angle (focal length)
    double fy_px = 500.0;
    // How much the lens squeezes the picture toward its edges (0: not). A real Rift sensor does.
    double bend = 0.0;
};

struct PixelPoint {
    double x_px = 0.0;
    double y_px = 0.0;
};

// Where the camera sees this point, relative to the picture's centre. Nothing if it is behind the
// camera.
std::optional<PixelPoint> project(const SimCamera& camera, const Vec3& point_m);

}  // namespace lpd
