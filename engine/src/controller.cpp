#include "lpd/controller.hpp"

namespace lpd {

Vec3 velocity_command(const ControllerParams& params, const Vec3& planned_position_m,
                      const Vec3& planned_velocity_mps, const Vec3& measured_position_m) {
    const Vec3 error_m = planned_position_m - measured_position_m;
    return clamp_length(planned_velocity_mps + error_m * params.gain_per_s, params.max_speed_mps);
}

}  // namespace lpd
