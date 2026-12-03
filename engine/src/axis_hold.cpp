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
    return track_speed(params, scale, offset_px, 0.0, 0.0);
}

double track_speed(const HoldParams& params, const AxisScale& scale, double offset_px,
                   double target_m, double target_mps) {
    double from_home_m = offset_px / scale.px_per_m;
    // Closer to the target than the deadband counts as on it, so the drone doesn't twitch.
    if (std::abs(target_m - from_home_m) < params.deadband_m) from_home_m = target_m;
    const ControllerParams controller{.gain_per_s = params.gain_per_s,
                                      .max_speed_mps = params.max_speed_mps};
    return velocity_command(controller, {target_m, 0.0, 0.0}, {target_mps, 0.0, 0.0},
                            {from_home_m, 0.0, 0.0})
        .x;
}

}  // namespace lpd
