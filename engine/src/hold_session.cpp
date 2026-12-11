#include "lpd/hold_session.hpp"

#include <cmath>
#include <format>

namespace lpd {

const char* trust_text(SensorTrust trust) {
    switch (trust) {
        case SensorTrust::kTrusted:
            return "trusted";
        case SensorTrust::kLost:
            return "lost the marker";
        case SensorTrust::kJumped:
            return "saw the marker jump";
        case SensorTrust::kOutsideFence:
            return "saw it outside the fence";
        case SensorTrust::kHeightDisagrees:
            return "disagreed on the height";
    }
    return "?";
}

HoldSession::HoldSession(const HoldSessionParams& params)
    : params_(params),
      calibrator_(params.calibration, params.with_side),
      front_guard_(params.guard),
      side_guard_(params.guard) {}

void HoldSession::take_control() {
    stage_ = resting_stage();
    front_guard_.reset();
    side_guard_.reset();
    last_trusted_ = {};
}

bool HoldSession::start_calibration(double now_s, const std::optional<PixelOffset>& front,
                                    const std::optional<PixelOffset>& side) {
    if (!calibrator_.start(now_s, front, side)) return false;
    stage_ = HoldStage::kCalibrating;
    return true;
}

bool HoldSession::near_home(bool with_forward) const {
    // From the last frame's trusted positions: every direction the circle uses must be seen.
    const Calibration& calibration = *calibration_;
    const auto& front = last_trusted_.front;
    const auto& side = last_trusted_.side;
    if (!front || (with_forward && !side)) return false;
    double forward_m = 0.0;
    if (with_forward) forward_m = side->x_px / calibration.forward->px_per_m;
    const double right_m = front->x_px / calibration.right.px_per_m;
    const double up_m = front->y_px / calibration.up.px_per_m;
    return std::sqrt(right_m * right_m + up_m * up_m + forward_m * forward_m) <=
           params_.start_radius_m;
}

bool HoldSession::start_circle(double now_s, CirclePlane plane) {
    if (stage_ != HoldStage::kHolding) return false;
    if (plane == CirclePlane::kHorizontal && !calibration_->forward) return false;
    if (!near_home(plane == CirclePlane::kHorizontal)) return false;
    plane_ = plane;
    circle_start_s_ = circle_last_s_ = front_seen_s_ = side_seen_s_ = now_s;
    circle_end_.clear();
    stage_ = HoldStage::kCircling;
    return true;
}

void HoldSession::end_circle(std::string reason) {
    if (stage_ != HoldStage::kCircling) return;
    stage_ = HoldStage::kHolding;
    circle_end_ = std::move(reason);
}

HoldCommand HoldSession::update(double now_s, const std::optional<PixelOffset>& front,
                                const std::optional<PixelOffset>& side) {
    caution_.clear();
    switch (stage_) {
        case HoldStage::kHovering:
            // Nothing steers, so nothing is checked: the jump checks only keep up with the marker.
            remember(now_s, see(front, side));
            return {};
        case HoldStage::kCalibrating: {
            // The calibration moves the drone on purpose and measures the raw positions, with only
            // the jump check: no calibration yet for the fence and the height check.
            const Trusted seen = check_jumps(now_s, see(front, side));
            remember(now_s, seen);
            const HoldCommand command = calibrator_.update(now_s, seen.front, seen.side);
            if (calibrator_.running()) return command;
            if (calibrator_.result()) calibration_ = calibrator_.result();
            stage_ = resting_stage();
            return {};
        }
        case HoldStage::kHolding:
            return hold(trust(now_s, front, side));
        case HoldStage::kCircling:
            return circle(now_s, trust(now_s, front, side));
    }
    return {};
}

HoldSession::Trusted HoldSession::see(const std::optional<PixelOffset>& front,
                                      const std::optional<PixelOffset>& side) {
    front_trust_ = front ? SensorTrust::kTrusted : SensorTrust::kLost;
    side_trust_ = side ? SensorTrust::kTrusted : SensorTrust::kLost;
    return {front, side};
}

void HoldSession::refuse(std::optional<PixelOffset>& offset, SensorTrust& verdict, SensorTrust why,
                         std::string text) {
    offset.reset();
    verdict = why;
    caution_ = std::move(text);
}

HoldSession::Trusted HoldSession::check_jumps(double now_s, Trusted seen) {
    // A marker that jumped farther than the drone can move is probably another spot.
    if (seen.front && !front_guard_.plausible(now_s, seen.front->x_px, seen.front->y_px))
        refuse(seen.front, front_trust_, SensorTrust::kJumped,
               "front sensor: the marker jumped: not trusted");
    if (seen.side && !side_guard_.plausible(now_s, seen.side->x_px, seen.side->y_px))
        refuse(seen.side, side_trust_, SensorTrust::kJumped,
               "side sensor: the marker jumped: not trusted");
    return seen;
}

void HoldSession::remember(double now_s, const Trusted& seen) {
    if (seen.front) front_guard_.trust(now_s, seen.front->x_px, seen.front->y_px);
    if (seen.side) side_guard_.trust(now_s, seen.side->x_px, seen.side->y_px);
}

HoldSession::Trusted HoldSession::trust(double now_s, const std::optional<PixelOffset>& front,
                                        const std::optional<PixelOffset>& side) {
    const Calibration& calibration = *calibration_;
    Trusted seen = check_jumps(now_s, see(front, side));

    double right_m = 0.0;
    double forward_m = 0.0;
    if (seen.front) {
        right_m = seen.front->x_px / calibration.right.px_per_m;
        const double up_m = seen.front->y_px / calibration.up.px_per_m;
        if (std::hypot(right_m, up_m) > params_.fence_m)
            refuse(seen.front, front_trust_, SensorTrust::kOutsideFence,
                   std::format("front sensor sees it {:.0f} cm from home: not trusted",
                               100.0 * std::hypot(right_m, up_m)));
    }
    if (seen.side && calibration.forward) {
        forward_m = seen.side->x_px / calibration.forward->px_per_m;
        if (std::abs(forward_m) > params_.fence_m)
            refuse(seen.side, side_trust_, SensorTrust::kOutsideFence,
                   std::format("side sensor sees it {:.0f} cm from home: not trusted",
                               100.0 * std::abs(forward_m)));
    }
    // Both sensors see the height. If they disagree by more than the perspective explains, one
    // follows the wrong spot, and we can't tell which: trust neither.
    if (seen.front && seen.side && calibration.side_up) {
        const double front_up_m = seen.front->y_px / calibration.up.px_per_m;
        const double side_up_m = seen.side->y_px / calibration.side_up->px_per_m;
        const double allowed_m = params_.height_disagreement_m +
                                 params_.height_disagreement_per_m * std::hypot(right_m, forward_m);
        if (std::abs(front_up_m - side_up_m) > allowed_m) {
            const std::string text =
                std::format("the sensors disagree on the height by {:.0f} cm: not trusted",
                            100.0 * std::abs(front_up_m - side_up_m));
            refuse(seen.front, front_trust_, SensorTrust::kHeightDisagrees, text);
            refuse(seen.side, side_trust_, SensorTrust::kHeightDisagrees, text);
        }
    }

    // Only what passed every check becomes the place the next frame is compared with.
    remember(now_s, seen);
    last_trusted_ = seen;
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
    const double dt_s = now_s - circle_last_s_;
    circle_last_s_ = now_s;
    if (seen.front) front_seen_s_ = now_s;
    if (seen.side) side_seen_s_ = now_s;
    // How long a sensor this circle needs has not been trusted.
    const double front_gone_s = now_s - front_seen_s_;
    const double side_gone_s = flat ? now_s - side_seen_s_ : 0.0;
    // Gone too long: we no longer know where the drone is. Stop circling and hold home with
    // what can still be trusted.
    if (front_gone_s > params_.coast_s + params_.pause_s) {
        end_circle(std::format("circle stopped: the front sensor {}", trust_text(front_trust_)));
        return hold(seen);
    }
    if (side_gone_s > params_.coast_s + params_.pause_s) {
        end_circle(std::format("circle stopped: the side sensor {}", trust_text(side_trust_)));
        return hold(seen);
    }
    // Gone longer than a short loss: the circle waits (its clock stands still) and the drone
    // stays where it is, until the marker is back.
    const bool paused = front_gone_s > params_.coast_s || side_gone_s > params_.coast_s;
    if (paused) circle_start_s_ += dt_s;
    CirclePoint point = circle_point(params_.circle, now_s - circle_start_s_);
    if (point.done) {
        end_circle("circle done");
        return hold(seen);
    }
    if (paused) point.first_mps = point.second_mps = 0.0;
    // Start from holding home in every direction, then let the circle's two directions follow
    // the moving point instead. A sensor briefly lost: its directions fly the point's own speed,
    // without a correction, until it is back.
    const Calibration& calibration = *calibration_;
    HoldCommand command = hold(seen);
    command.right_mps = seen.front ? track_speed(params_.hold, calibration.right, seen.front->x_px,
                                                 point.first_m, point.first_mps)
                                   : point.first_mps;
    if (flat)
        command.forward_mps = seen.side
                                  ? track_speed(params_.hold, *calibration.forward, seen.side->x_px,
                                                point.second_m, point.second_mps)
                                  : point.second_mps;
    else
        command.up_mps = seen.front ? track_speed(params_.hold, calibration.up, seen.front->y_px,
                                                  point.second_m, point.second_mps)
                                    : point.second_mps;
    return command;
}

}  // namespace lpd
