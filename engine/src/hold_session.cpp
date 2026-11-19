#include "lpd/hold_session.hpp"

namespace lpd {

void HoldSession::enter(HoldStage stage, double now_s) {
    stage_ = stage;
    stage_start_s_ = now_s;
}

void HoldSession::start_nudge(double now_s, const PixelOffset& offset) {
    before_nudge_ = offset;
    right_scale_.reset();
    up_scale_.reset();
    enter(HoldStage::kNudgingRight, now_s);
}

HoldCommand HoldSession::update(double now_s, const std::optional<PixelOffset>& offset) {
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
            up_scale_ = measure_scale(nudge_m(), offset->y_px - before_nudge_.y_px,
                                      offset->x_px - before_nudge_.x_px, params_.check);
            enter(up_scale_ ? HoldStage::kHolding : HoldStage::kRefused, now_s);
            return {};
        case HoldStage::kHolding:
            if (!offset) return {};  // LED lost: hover rather than steer on old information
            return {.right_mps = hold_speed(params_.hold, *right_scale_, offset->x_px),
                    .up_mps = hold_speed(params_.hold, *up_scale_, offset->y_px)};
        case HoldStage::kHovering:
        case HoldStage::kRefused:
            return {};
    }
    return {};
}

}  // namespace lpd
