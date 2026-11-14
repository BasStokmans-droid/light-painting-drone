#include "lpd/axis_hold.hpp"

#include <cmath>

#include "lpd/controller.hpp"

namespace lpd {

std::optional<SideScale> measure_side_scale(double commanded_right_m, double moved_x_px,
                                            double moved_y_px, const NudgeCheck& check) {
    if (commanded_right_m == 0.0) return std::nullopt;
    if (std::abs(moved_x_px) < check.min_sideways_px) return std::nullopt;
    if (std::abs(moved_y_px) > std::abs(moved_x_px)) return std::nullopt;
    return SideScale{moved_x_px / commanded_right_m};
}

double side_hold_speed(const SideHoldParams& params, const SideScale& scale, double offset_x_px) {
    const double right_of_home_m = offset_x_px / scale.px_per_m_right;
    if (std::abs(right_of_home_m) < params.deadband_m) return 0.0;
    const ControllerParams controller{.gain_per_s = params.gain_per_s,
                                      .max_speed_mps = params.max_speed_mps};
    return velocity_command(controller, {}, {}, {right_of_home_m, 0.0, 0.0}).x;
}

}  // namespace lpd
