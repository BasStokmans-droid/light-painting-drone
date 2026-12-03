#pragma once

#include <optional>

#include "lpd/axis_hold.hpp"
#include "lpd/circle_path.hpp"
#include "lpd/home_point.hpp"

namespace lpd {

// The steps of the flight test: hover, nudge right and let it settle, nudge up and let it settle,
// with a side camera also nudge forward and let it settle, then hold home in every direction.
// Each settle checks how the LED moved; refused means a check failed, so the drone only hovers.
// From holding, the drone can fly one circle around home and then holds again.
enum class HoldStage {
    kHovering,
    kNudgingRight,
    kSettlingRight,
    kNudgingUp,
    kSettlingUp,
    kNudgingForward,
    kSettlingForward,
    kHolding,
    kCircling,
    kRefused
};

// What to send to the drone this frame: speeds in m/s, from the drone's point of view.
struct HoldCommand {
    double right_mps = 0.0;
    double up_mps = 0.0;
    double forward_mps = 0.0;
};

struct HoldSessionParams {
    double nudge_speed_mps = 0.15;
    double nudge_time_s = 2.0;   // 0.15 m/s for 2 s: about 30 cm
    double settle_time_s = 2.0;  // so the drone has stopped before we measure
    NudgeCheck check;
    HoldParams hold;
    bool with_forward = false;  // a side camera is there to see forward and back
    CircleParams circle;
};

// Decides the drone's speeds for each camera frame. It never talks to the drone itself, so the
// whole sequence can be tested without one.
class HoldSession {
  public:
    explicit HoldSession(const HoldSessionParams& params = {}) : params_(params) {}

    // Starts the nudges. Takes the LED's offset from home now, to compare with after the nudge.
    void start_nudge(double now_s, const PixelOffset& offset);
    void hover() { stage_ = HoldStage::kHovering; }

    // Starts one circle around home, only while holding. A flat circle needs the forward scale
    // from the side camera. Returns whether it started. If a camera it needs loses the LED, the
    // circle stops and the drone holds home again; it also holds again when the lap is done.
    bool start_circle(double now_s, CirclePlane plane);
    void stop_circle();

    // The speeds to send now, from the LED's offset from home in the front camera and, if there
    // is one, the side camera. Empty means not in view. Each direction only steers on its own
    // camera, so losing the side view only stops forward and back.
    HoldCommand update(double now_s, const std::optional<PixelOffset>& front,
                       const std::optional<PixelOffset>& side = std::nullopt);

    HoldStage stage() const { return stage_; }
    std::optional<AxisScale> right_scale() const { return right_scale_; }
    std::optional<AxisScale> up_scale() const { return up_scale_; }
    std::optional<AxisScale> forward_scale() const { return forward_scale_; }

  private:
    void enter(HoldStage stage, double now_s);
    HoldCommand hold(const std::optional<PixelOffset>& front,
                     const std::optional<PixelOffset>& side) const;
    HoldCommand circle(double now_s, const std::optional<PixelOffset>& front,
                       const std::optional<PixelOffset>& side);
    double nudge_m() const { return params_.nudge_speed_mps * params_.nudge_time_s; }

    HoldSessionParams params_;
    HoldStage stage_ = HoldStage::kHovering;
    double stage_start_s_ = 0.0;
    PixelOffset before_nudge_;       // in the front camera
    PixelOffset side_before_nudge_;  // in the side camera, for the forward nudge
    std::optional<AxisScale> right_scale_;
    std::optional<AxisScale> up_scale_;
    std::optional<AxisScale> forward_scale_;
    CirclePlane plane_ = CirclePlane::kVertical;
};

}  // namespace lpd
