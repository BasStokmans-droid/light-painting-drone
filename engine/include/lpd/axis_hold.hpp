#pragma once

#include <optional>

namespace lpd {

// How the camera sees the drone move in one direction (right, or up): how many pixels the LED
// moves in the picture per metre the drone moves. Negative when the picture runs the other way:
// right is minus x (the camera faces the drone), and up is minus y (y grows downwards).
struct AxisScale {
    double px_per_m = 0.0;
};

// What a nudge must show before we trust it. Too little movement along the nudge, or more
// movement across it than along it, means the drone did not move the way we asked.
struct NudgeCheck {
    double min_along_px = 15.0;
};

// Measures the scale from one nudge: the drone was told to move commanded_m, and the LED moved
// moved_along_px in the nudge's direction and moved_across_px across it. Nothing if the check
// fails.
std::optional<AxisScale> measure_scale(double commanded_m, double moved_along_px,
                                       double moved_across_px, const NudgeCheck& check = {});

struct HoldParams {
    double gain_per_s = 0.8;     // 10 cm from home -> 8 cm/s back
    double max_speed_mps = 0.2;  // gentle: indoors, close to walls
    double deadband_m = 0.03;    // closer to home than this counts as home, so it doesn't twitch
};

// The speed in one direction that steers the drone back to home, from the LED's offset in the
// picture in that same direction.
double hold_speed(const HoldParams& params, const AxisScale& scale, double offset_px);

// The speed in one direction that keeps the drone on a moving target: the target's own speed,
// plus a correction toward where the target is now. target_m is measured from home, in metres.
// hold_speed is this with a target that stays at home.
double track_speed(const HoldParams& params, const AxisScale& scale, double offset_px,
                   double target_m, double target_mps);

}  // namespace lpd
