#pragma once

#include <optional>

namespace lpd {

// How the camera sees the drone's sideways moves: how many pixels x changes in the picture per
// metre the drone moves to its own right. Negative when the camera faces the drone (mirrored).
struct SideScale {
    double px_per_m_right = 0.0;
};

// What a nudge must show before we trust it. Too little sideways movement, or more up and down
// than sideways, means the drone did not move the way we asked.
struct NudgeCheck {
    double min_sideways_px = 15.0;
};

// Measures the scale from one nudge: the drone was told to move commanded_right_m to its right,
// and the LED moved by moved_x_px and moved_y_px in the picture. Nothing if the check fails.
std::optional<SideScale> measure_side_scale(double commanded_right_m, double moved_x_px,
                                            double moved_y_px, const NudgeCheck& check = {});

struct SideHoldParams {
    double gain_per_s = 0.8;     // 10 cm from home -> 8 cm/s back
    double max_speed_mps = 0.2;  // gentle: indoors, close to walls
    double deadband_m = 0.03;    // closer to home than this counts as home, so it doesn't twitch
};

// The sideways speed that steers the drone back to home, from the LED's offset in the picture.
double side_hold_speed(const SideHoldParams& params, const SideScale& scale, double offset_x_px);

}  // namespace lpd
