#pragma once

#include "lpd/vec3.hpp"

namespace lpd {

struct ControllerParams {
    double gain_per_s = 2.0;     // correction speed per metre of error (1 m off -> 2 m/s back)
    double max_speed_mps = 1.5;  // never command more than this
};

// Feedforward + proportional feedback: fly the planned velocity, plus a correction that pulls the
// drone back toward the planned position. Too high a gain makes the drone wobble because of delay.
Vec3 velocity_command(const ControllerParams& params, const Vec3& planned_position_m,
                      const Vec3& planned_velocity_mps, const Vec3& measured_position_m);

}  // namespace lpd
