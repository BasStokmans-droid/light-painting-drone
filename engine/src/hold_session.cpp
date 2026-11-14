#include "lpd/hold_session.hpp"

namespace lpd {

void HoldSession::enter(HoldStage stage, double now_s) {
    stage_ = stage;
    stage_start_s_ = now_s;
}

void HoldSession::start_nudge(double now_s, const PixelOffset& offset) {
    before_nudge_ = offset;
    scale_.reset();
    enter(HoldStage::kNudging, now_s);
}

double HoldSession::update(double now_s, const std::optional<PixelOffset>& offset) {
    const double in_stage_s = now_s - stage_start_s_;
    switch (stage_) {
        case HoldStage::kNudging:
            if (in_stage_s < params_.nudge_time_s) return params_.nudge_speed_mps;
            enter(HoldStage::kSettling, now_s);
            return 0.0;
        case HoldStage::kSettling:
            if (in_stage_s < params_.settle_time_s || !offset) return 0.0;
            scale_ = measure_side_scale(params_.nudge_speed_mps * params_.nudge_time_s,
                                        offset->x_px - before_nudge_.x_px,
                                        offset->y_px - before_nudge_.y_px, params_.check);
            enter(scale_ ? HoldStage::kHolding : HoldStage::kRefused, now_s);
            return 0.0;
        case HoldStage::kHolding:
            if (!offset) return 0.0;  // LED lost: hover rather than steer on old information
            return side_hold_speed(params_.hold, *scale_, offset->x_px);
        case HoldStage::kHovering:
        case HoldStage::kRefused:
            return 0.0;
    }
    return 0.0;
}

}  // namespace lpd
