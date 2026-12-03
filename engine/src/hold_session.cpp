#include "lpd/hold_session.hpp"

#include <cmath>

namespace lpd {

void HoldSession::enter(HoldStage stage, double now_s) {
    stage_ = stage;
    stage_start_s_ = now_s;
}

void HoldSession::start_nudge(double now_s, const PixelOffset& offset) {
    before_nudge_ = offset;
    right_scale_.reset();
    up_scale_.reset();
    forward_scale_.reset();
    enter(HoldStage::kNudgingRight, now_s);
}

HoldCommand HoldSession::update(double now_s, const std::optional<PixelOffset>& front,
                                const std::optional<PixelOffset>& side) {
    const auto& offset = front;  // the right and up nudges are measured in the front camera
    const double in_stage_s = now_s - stage_start_s_;
    switch (stage_) {
        case HoldStage::kNudgingRight:
            if (in_stage_s < params_.nudge_time_s) return {.right_mps = params_.nudge_speed_mps};
            enter(HoldStage::kSettlingRight, now_s);
            return {};
        case HoldStage::kSettlingRight:
            if (in_stage_s < params_.settle_time_s || !offset) return {};
            // Right shows up in x; any movement in y is across the nudge.
            right_scale_ = measure_scale(nudge_m(), offset->x_px - before_nudge_.x_px,
                                         offset->y_px - before_nudge_.y_px, params_.check);
            if (!right_scale_) {
                enter(HoldStage::kRefused, now_s);
                return {};
            }
            before_nudge_ = *offset;  // the up nudge is measured from here
            enter(HoldStage::kNudgingUp, now_s);
            return {};
        case HoldStage::kNudgingUp:
            if (in_stage_s < params_.nudge_time_s) return {.up_mps = params_.nudge_speed_mps};
            enter(HoldStage::kSettlingUp, now_s);
            return {};
        case HoldStage::kSettlingUp:
            if (in_stage_s < params_.settle_time_s || !offset) return {};
            // Up shows up in y; now x is the movement across.
            if (params_.with_forward && !side) return {};  // the forward nudge needs its start
            up_scale_ = measure_scale(nudge_m(), offset->y_px - before_nudge_.y_px,
                                      offset->x_px - before_nudge_.x_px, params_.check);
            if (!up_scale_) {
                enter(HoldStage::kRefused, now_s);
                return {};
            }
            if (!params_.with_forward) {
                enter(HoldStage::kHolding, now_s);
                return {};
            }
            before_nudge_ = *offset;  // the forward nudge is measured from here, in both cameras
            side_before_nudge_ = *side;
            enter(HoldStage::kNudgingForward, now_s);
            return {};
        case HoldStage::kNudgingForward:
            if (in_stage_s < params_.nudge_time_s) return {.forward_mps = params_.nudge_speed_mps};
            enter(HoldStage::kSettlingForward, now_s);
            return {};
        case HoldStage::kSettlingForward: {
            if (in_stage_s < params_.settle_time_s || !offset || !side) return {};
            // Forward shows up in the side camera's x; its y is movement across the nudge.
            const double along_px = side->x_px - side_before_nudge_.x_px;
            forward_scale_ = measure_scale(nudge_m(), along_px,
                                           side->y_px - side_before_nudge_.y_px, params_.check);
            // Cross-check with the front camera: going forward, it should barely see sideways
            // movement. If it saw more than the side camera did, the drone went sideways instead.
            const double front_sideways_px = offset->x_px - before_nudge_.x_px;
            if (std::abs(front_sideways_px) > std::abs(along_px)) forward_scale_.reset();
            enter(forward_scale_ ? HoldStage::kHolding : HoldStage::kRefused, now_s);
            return {};
        }
        case HoldStage::kHolding:
            return hold(front, side);
        case HoldStage::kCircling:
            return circle(now_s, front, side);
        case HoldStage::kHovering:
        case HoldStage::kRefused:
            return {};
    }
    return {};
}

HoldCommand HoldSession::hold(const std::optional<PixelOffset>& front,
                              const std::optional<PixelOffset>& side) const {
    // Each direction steers on its own camera. LED lost in a camera: those directions get zero,
    // hover rather than steer on old information.
    HoldCommand command;
    if (front) {
        command.right_mps = hold_speed(params_.hold, *right_scale_, front->x_px);
        command.up_mps = hold_speed(params_.hold, *up_scale_, front->y_px);
    }
    if (forward_scale_ && side)
        command.forward_mps = hold_speed(params_.hold, *forward_scale_, side->x_px);
    return command;
}

bool HoldSession::start_circle(double now_s, CirclePlane plane) {
    if (stage_ != HoldStage::kHolding) return false;
    if (plane == CirclePlane::kHorizontal && !forward_scale_) return false;
    plane_ = plane;
    enter(HoldStage::kCircling, now_s);
    return true;
}

void HoldSession::stop_circle() {
    if (stage_ == HoldStage::kCircling) stage_ = HoldStage::kHolding;
}

HoldCommand HoldSession::circle(double now_s, const std::optional<PixelOffset>& front,
                                const std::optional<PixelOffset>& side) {
    const bool flat = plane_ == CirclePlane::kHorizontal;
    // Without the cameras this circle needs, we can't tell where on it the drone is: stop
    // circling and hold home with what is still in view.
    if (!front || (flat && !side)) {
        stop_circle();
        return hold(front, side);
    }
    const CirclePoint point = circle_point(params_.circle, now_s - stage_start_s_);
    if (point.done) {
        stop_circle();
        return hold(front, side);
    }

    // Start from holding home in every direction, then let the circle's two directions follow
    // the moving point instead.
    HoldCommand command = hold(front, side);
    command.right_mps =
        track_speed(params_.hold, *right_scale_, front->x_px, point.first_m, point.first_mps);
    if (flat)
        command.forward_mps = track_speed(params_.hold, *forward_scale_, side->x_px, point.second_m,
                                          point.second_mps);
    else
        command.up_mps =
            track_speed(params_.hold, *up_scale_, front->y_px, point.second_m, point.second_mps);
    return command;
}

}  // namespace lpd
