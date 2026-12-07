#include "lpd/axis_hold.hpp"

#include <cmath>

#include "lpd/controller.hpp"

namespace lpd {

std::optional<AxisScale> measure_scale(double commanded_m, double moved_along_px,
                                       double moved_across_px, const NudgeCheck& check) {
    if (commanded_m == 0.0) return std::nullopt;
    if (std::abs(moved_along_px) < check.min_along_px) return std::nullopt;
    if (std::abs(moved_across_px) > std::abs(moved_along_px)) return std::nullopt;
    return AxisScale{moved_along_px / commanded_m};
}

double hold_speed(const HoldParams& params, const AxisScale& scale, double offset_px) {
    const double from_home_m = offset_px / scale.px_per_m;
    if (std::abs(from_home_m) < params.deadband_m) return 0.0;
    const ControllerParams controller{.gain_per_s = params.gain_per_s,
                                      .max_speed_mps = params.max_speed_mps};
    return velocity_command(controller, {}, {}, {from_home_m, 0.0, 0.0}).x;
}

}  // namespace lpd
