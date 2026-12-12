#pragma once

#include "lpd/show.hpp"

namespace lpd {

// A circle for the drone to fly around its home point, slowly, in one of two planes.
//   vertical:   in the plane the front camera sees: right and up.
//   horizontal: flat, at one height: right and forward.
// Home lies on the circle, and the circle's centre is radius_m to the drone's left, so the drone
// starts and ends at home. It starts by going up (vertical) or forward (horizontal).
enum class CirclePlane { kVertical, kHorizontal };

struct CircleParams {
    double radius_m = 0.3;
    double lap_s = 20.0;  // one lap at full speed: 2 * pi * 0.3 m / 20 s, about 9 cm/s
    double ramp_s = 4.0;  // speeding up at the start and slowing down at the end take this long
};

// Where the drone should be on the circle at a moment, and how fast that point moves, both as
// offsets from home in metres along two directions: first is right, second is up (vertical) or
// forward (horizontal). done: the lap is over and the point is back at home.
struct CirclePoint {
    double first_m = 0.0;
    double second_m = 0.0;
    double first_mps = 0.0;
    double second_mps = 0.0;
    bool done = false;
};

// The point at time_s since the circle started. One lap takes lap_s + ramp_s seconds in all.
CirclePoint circle_point(const CircleParams& params, double time_s);

// The same circle as a path (see show.hpp): its point every 0.1 s, in metres from home (x right,
// y forward, z up), in the plane it is flown in.
Show circle_as_path(const CircleParams& params, CirclePlane plane);

}  // namespace lpd
