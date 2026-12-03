#include "lpd/hold_session.hpp"

#include <cmath>
#include <format>

namespace lpd {

HoldSession::HoldSession(const HoldSessionParams& params)
    : params_(params), calibrator_(params.calibration, params.with_side) {}

void HoldSession::take_control() { stage_ = resting_stage(); }

bool HoldSession::start_calibration(double now_s, const std::optional<PixelOffset>& front,
                                    const std::optional<PixelOffset>& side) {
    if (!calibrator_.start(now_s, front, side)) return false;
    stage_ = HoldStage::kCalibrating;
    return true;
}

bool HoldSession::start_circle(double now_s, CirclePlane plane) {
    if (stage_ != HoldStage::kHolding) return false;
    if (plane == CirclePlane::kHorizontal && !calibration_->forward) return false;
    plane_ = plane;
    circle_start_s_ = now_s;
    stage_ = HoldStage::kCircling;
    return true;
}

void HoldSession::stop_circle() {
    if (stage_ == HoldStage::kCircling) stage_ = HoldStage::kHolding;
}

HoldCommand HoldSession::update(double now_s, const std::optional<PixelOffset>& front,
                                const std::optional<PixelOffset>& side) {
    caution_.clear();
    switch (stage_) {
        case HoldStage::kHovering:
            return {};
        case HoldStage::kCalibrating: {
            // The calibration moves the drone on purpose and measures the raw positions.
            const HoldCommand command = calibrator_.update(now_s, front, side);
            if (calibrator_.running()) return command;
            if (calibrator_.result()) calibration_ = calibrator_.result();
            stage_ = resting_stage();
            return {};
        }
        case HoldStage::kHolding:
            return hold(trust(front, side));
        case HoldStage::kCircling:
            return circle(now_s, trust(front, side));
    }
    return {};
}

HoldSession::Trusted HoldSession::trust(const std::optional<PixelOffset>& front,
                                        const std::optional<PixelOffset>& side) {
    const Calibration& calibration = *calibration_;
    Trusted seen{front, side};
    if (seen.front) {
        const double right_m = seen.front->x_px / calibration.right.px_per_m;
        const double up_m = seen.front->y_px / calibration.up.px_per_m;
        if (std::hypot(right_m, up_m) > params_.fence_m) {
            caution_ = std::format("front sensor sees it {:.0f} cm from home: not trusted",
                                   100.0 * std::hypot(right_m, up_m));
            seen.front.reset();
        }
    }
    if (seen.side && calibration.forward) {
        const double forward_m = seen.side->x_px / calibration.forward->px_per_m;
        if (std::abs(forward_m) > params_.fence_m) {
            caution_ = std::format("side sensor sees it {:.0f} cm from home: not trusted",
                                   100.0 * std::abs(forward_m));
            seen.side.reset();
        }
    }
    // Both sensors see the height. If they disagree, one follows the wrong spot, and we can't
    // tell which: trust neither.
    if (seen.front && seen.side && calibration.side_up) {
        const double front_up_m = seen.front->y_px / calibration.up.px_per_m;
        const double side_up_m = seen.side->y_px / calibration.side_up->px_per_m;
        if (std::abs(front_up_m - side_up_m) > params_.height_disagreement_m) {
            caution_ = std::format("the sensors disagree on the height by {:.0f} cm: not trusted",
                                   100.0 * std::abs(front_up_m - side_up_m));
            seen.front.reset();
            seen.side.reset();
        }
    }
    return seen;
}

HoldCommand HoldSession::hold(const Trusted& seen) const {
    // Each direction steers on its own sensor. A sensor that can't be trusted: those directions
    // get zero, hover rather than steer on wrong information.
    const Calibration& calibration = *calibration_;
    HoldCommand command;
    if (seen.front) {
        command.right_mps = hold_speed(params_.hold, calibration.right, seen.front->x_px);
        command.up_mps = hold_speed(params_.hold, calibration.up, seen.front->y_px);
    }
    if (calibration.forward && seen.side)
        command.forward_mps = hold_speed(params_.hold, *calibration.forward, seen.side->x_px);
    return command;
}

HoldCommand HoldSession::circle(double now_s, const Trusted& seen) {
    const bool flat = plane_ == CirclePlane::kHorizontal;
    // Without the sensors this circle needs, we can't tell where on it the drone is: stop
    // circling and hold home with what can still be trusted.
    if (!seen.front || (flat && !seen.side)) {
        stop_circle();
        return hold(seen);
    }
    const CirclePoint point = circle_point(params_.circle, now_s - circle_start_s_);
    if (point.done) {
        stop_circle();
        return hold(seen);
    }
    // Start from holding home in every direction, then let the circle's two directions follow
    // the moving point instead.
    const Calibration& calibration = *calibration_;
    HoldCommand command = hold(seen);
    command.right_mps = track_speed(params_.hold, calibration.right, seen.front->x_px,
                                    point.first_m, point.first_mps);
    if (flat)
        command.forward_mps = track_speed(params_.hold, *calibration.forward, seen.side->x_px,
                                          point.second_m, point.second_mps);
    else
        command.up_mps = track_speed(params_.hold, calibration.up, seen.front->y_px, point.second_m,
                                     point.second_mps);
    return command;
}

}  // namespace lpd
