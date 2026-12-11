#include "lpd/circle_path.hpp"

#include <cmath>
#include <numbers>

namespace lpd {

CirclePoint circle_point(const CircleParams& params, double time_s) {
    constexpr double kFullTurn = 2.0 * std::numbers::pi;
    const double turn_speed = kFullTurn / params.lap_s;  // radians per second at full speed
    const double ramp = params.ramp_s;
    const double total = params.lap_s + ramp;  // the ramps at both ends together cost one ramp_s

    // How far round the circle (angle) and how fast it turns now. The turning speed rises evenly
    // during the first ramp, stays steady, and falls evenly during the last ramp, so the drone is
    // never asked for a sudden jump in speed.
    double angle = 0.0;
    double turning = 0.0;
    CirclePoint point;
    if (time_s <= 0.0) {
        return point;
    } else if (time_s < ramp) {
        angle = turn_speed * time_s * time_s / (2.0 * ramp);
        turning = turn_speed * time_s / ramp;
    } else if (time_s <= total - ramp) {
        angle = turn_speed * (time_s - ramp / 2.0);
        turning = turn_speed;
    } else if (time_s < total) {
        const double left_s = total - time_s;
        angle = kFullTurn - turn_speed * left_s * left_s / (2.0 * ramp);
        turning = turn_speed * left_s / ramp;
    } else {
        point.done = true;
        return point;
    }

    // Home is on the circle at angle 0, the centre radius_m to the left of it.
    const double r = params.radius_m;
    point.first_m = r * (std::cos(angle) - 1.0);
    point.second_m = r * std::sin(angle);
    point.first_mps = -r * std::sin(angle) * turning;
    point.second_mps = r * std::cos(angle) * turning;
    return point;
}

// A circle as a path: its point every 0.1 s, in the plane it is flown in.
Show circle_as_path(const CircleParams& params, CirclePlane plane) {
    Show path;
    for (int i = 0;; ++i) {
        const double time_s = 0.1 * i;
        const CirclePoint point = circle_point(params, time_s);
        const Vec3 at = plane == CirclePlane::kHorizontal
                            ? Vec3{point.first_m, point.second_m, 0.0}
                            : Vec3{point.first_m, 0.0, point.second_m};
        path.waypoints.push_back({.time_s = time_s, .position_m = at});
        if (point.done) return path;
    }
}

}  // namespace lpd
