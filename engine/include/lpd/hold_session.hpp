#pragma once

#include <optional>

#include "lpd/home_point.hpp"
#include "lpd/side_hold.hpp"

namespace lpd {

// The steps of the flight test: hover, nudge right, hover until the drone has stopped, check how
// the LED moved, then hold home. Refused means the check failed, so the drone only hovers.
enum class HoldStage { kHovering, kNudging, kSettling, kHolding, kRefused };

struct HoldSessionParams {
    double nudge_speed_mps = 0.15;
    double nudge_time_s = 2.0;   // 0.15 m/s for 2 s: about 30 cm
    double settle_time_s = 2.0;  // so the drone has stopped before we measure
    NudgeCheck check;
    SideHoldParams hold;
};

// Decides the drone's sideways speed for each camera frame. It never talks to the drone itself,
// so the whole sequence can be tested without one.
class HoldSession {
  public:
    explicit HoldSession(const HoldSessionParams& params = {}) : params_(params) {}

    // Starts the nudge. Takes the LED's offset from home now, to compare with after the nudge.
    void start_nudge(double now_s, const PixelOffset& offset);
    void hover() { stage_ = HoldStage::kHovering; }

    // The sideways speed to send now. offset is empty when the LED is not in view.
    double update(double now_s, const std::optional<PixelOffset>& offset);

    HoldStage stage() const { return stage_; }
    std::optional<SideScale> scale() const { return scale_; }

  private:
    void enter(HoldStage stage, double now_s);

    HoldSessionParams params_;
    HoldStage stage_ = HoldStage::kHovering;
    double stage_start_s_ = 0.0;
    PixelOffset before_nudge_;
    std::optional<SideScale> scale_;
};

}  // namespace lpd
