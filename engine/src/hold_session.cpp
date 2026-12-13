#include "lpd/hold_session.hpp"

#include <algorithm>
#include <cmath>
#include <format>

#include "lpd/flight_space.hpp"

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
    drift_push_ = {};
    home_moved();
}

std::optional<Calibration> HoldSession::calibration_from_home(const PixelOffset& front,
                                                              const PixelOffset& side) const {
    if (!calibration_) return std::nullopt;
    return calibration_at(*calibration_, params_.focal_px, place({front, side}, {}));
}

std::vector<SpaceCorner> HoldSession::with_places(std::vector<SpaceCorner> corners,
                                                  const HomePoint& front_home,
                                                  const HomePoint& side_home) const {
    if (!calibration_ || !front_home.is_set() || !side_home.is_set()) return corners;
    for (SpaceCorner& corner : corners) {
        corner.at_m =
            place({front_home.offset_of(corner.front), side_home.offset_of(corner.side)}, {});
        corner.front_farther = front_farther(*calibration_, params_.focal_px, corner.at_m.y);
        corner.side_farther = side_farther(*calibration_, params_.focal_px, corner.at_m.x);
    }
    return corners;
}

void HoldSession::home_moved(const PixelOffset& front, const PixelOffset& side) {
    calibration_ = calibration_from_home(front, side);
    front_guard_.reset();
    side_guard_.reset();
    last_trusted_ = {};
    last_place_m_ = {};
}

bool HoldSession::start_calibration(double now_s, const std::optional<PixelOffset>& front,
                                    const std::optional<PixelOffset>& side) {
    if (!calibrator_.start(now_s, front, side, calibration_)) return false;
    stage_ = HoldStage::kCalibrating;
    return true;
}

std::string HoldSession::path_refusal(const Show& path, bool needs_side) const {
    if (stage_ != HoldStage::kHolding) return "not holding home";
    if (path.waypoints.size() < 2) return "the path has fewer than two points";
    if (needs_side && !calibration_->forward)
        return "it moves forward and back, which needs the side sensor calibrated";
    // From the last frame's trusted positions: every direction the path uses must be seen.
    // A path that stays upright only needs the front sensor; forward then counts if it is seen.
    const auto& front = last_trusted_.front;
    const auto& side = last_trusted_.side;
    if (!front || (needs_side && !side)) return "a sensor it needs does not see the marker";
    const Calibration& calibration = *calibration_;
    const double right_m = front->x_px / calibration.right.px_per_m;
    const double up_m = front->y_px / calibration.up.px_per_m;
    const double forward_m =
        side && calibration.forward ? side->x_px / calibration.forward->px_per_m : 0.0;
    const double from_home_m = std::sqrt(right_m * right_m + up_m * up_m + forward_m * forward_m);
    if (from_home_m > params_.start_radius_m)
        return std::format("{:.0f} cm from home, more than {:.0f}", 100.0 * from_home_m,
                           100.0 * params_.start_radius_m);
    if (length(path.waypoints.front().position_m) > params_.start_radius_m)
        return "the path does not start at home";
    for (std::size_t i = 1; i < path.waypoints.size(); ++i) {
        const Waypoint& from = path.waypoints[i - 1];
        const Waypoint& to = path.waypoints[i];
        if (to.time_s <= from.time_s) return "its times do not go up";
        const double speed_mps =
            length(to.position_m - from.position_m) / (to.time_s - from.time_s);
        if (speed_mps > params_.path_max_mps)
            return std::format("it asks for {:.0f} cm/s at {:.1f} s, more than {:.0f}",
                               100.0 * speed_mps, from.time_s, 100.0 * params_.path_max_mps);
    }
    // The path is straight between its points, so it stays inside the box if they all do.
    if (box_) {
        NearestWall worst{.name = "", .distance_m = params_.box_margin_m};
        for (const Waypoint& point : path.waypoints) {
            const NearestWall wall =
                nearest_wall(*box_, {point.position_m.x, point.position_m.y, point.position_m.z});
            if (wall.distance_m < worst.distance_m) worst = wall;
        }
        if (worst.distance_m < params_.box_margin_m)
            return std::format(
                "home is {:.0f} cm too close to the {} for it",
                std::max(1.0, std::round(100.0 * (params_.box_margin_m - worst.distance_m))),
                worst.name);
    }
    return {};
}

bool HoldSession::start_circle(double now_s, CirclePlane plane) {
    return start_path(now_s, circle_as_path(params_.circle, plane), "circle");
}

bool HoldSession::start_path(double now_s, const Show& path, std::string name) {
    bool needs_side = false;
    for (const Waypoint& point : path.waypoints)
        needs_side = needs_side || std::abs(point.position_m.y) > 0.005;
    const std::string refusal = path_refusal(path, needs_side);
    if (!refusal.empty()) {
        path_end_ = std::format("{} not started: {}", name, refusal);
        return false;
    }
    path_ = path;
    path_name_ = std::move(name);
    path_needs_side_ = needs_side;
    path_end_.clear();
    path_start_s_ = path_last_s_ = front_seen_s_ = side_seen_s_ = now_s;
    path_time_s_ = 0.0;
    stage_ = HoldStage::kFollowing;
    path_light_ = kLedOff;
    return true;
}

bool HoldSession::placed() const {
    return box_ && place_ && nearest_wall(*box_, *place_).distance_m > -params_.beyond_walls_m;
}

HoldCommand HoldSession::keep_in_box(HoldCommand command, const Trusted& seen) const {
    if (!box_ || !calibration_) return command;
    // Only push when both sensors are trusted and agree on the place.
    const double push_per_s = placed() && seen.front && seen.side ? params_.push_back_per_s : 0.0;
    const auto limit = [&](double& speed_mps, double at_m, double low_m, double high_m) {
        const double too_low_m = low_m + params_.box_margin_m - at_m;
        const double too_high_m = at_m - (high_m - params_.box_margin_m);
        const auto push = [&](double too_close_m) {
            return std::min(push_per_s * too_close_m, params_.push_back_max_mps);
        };
        // A speed that is already faster back in stays.
        if (too_low_m >= 0.0) speed_mps = std::max(speed_mps, push(too_low_m));
        if (too_high_m >= 0.0) speed_mps = std::min(speed_mps, -push(too_high_m));
    };
    std::optional<BoxPoint> at = place_;
    if (!at) {
        at.emplace();  // a lost sensor's directions hover anyway
        if (seen.front) {
            at->right_m = seen.front->x_px / calibration_->right.px_per_m;
            at->up_m = seen.front->y_px / calibration_->up.px_per_m;
        }
        if (seen.side && calibration_->forward)
            at->forward_m = seen.side->x_px / calibration_->forward->px_per_m;
    }
    limit(command.right_mps, at->right_m, box_->min.right_m, box_->max.right_m);
    limit(command.up_mps, at->up_m, box_->min.up_m, box_->max.up_m);
    limit(command.forward_mps, at->forward_m, box_->min.forward_m, box_->max.forward_m);
    return command;
}

void HoldSession::end_path(std::string reason) {
    if (stage_ != HoldStage::kFollowing) return;
    stage_ = HoldStage::kHolding;
    path_end_ = std::move(reason);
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
            // The calibration moves stay inside the flight box too (with the old calibration's
            // scales: a box needs one). A move cut short there would measure a wrong scale.
            const HoldCommand allowed = keep_in_box(command, seen);
            if (calibrator_.moving() &&
                (allowed.right_mps != command.right_mps || allowed.up_mps != command.up_mps ||
                 allowed.forward_mps != command.forward_mps))
                calibrator_.refuse("a wall cut a move short: put home farther from the walls");
            if (calibrator_.running()) return against_drift(allowed);
            if (calibrator_.result()) calibration_ = calibrator_.result();
            stage_ = resting_stage();
            return {};
        }
        case HoldStage::kHolding: {
            const Trusted seen = trust(now_s, front, side);
            return against_drift(keep_in_box(hold(now_s, seen), seen));
        }
        case HoldStage::kFollowing: {
            const Trusted seen = trust(now_s, front, side);
            return against_drift(keep_in_box(follow(now_s, seen), seen));
        }
    }
    return {};
}

HoldSession::Trusted HoldSession::see(const std::optional<PixelOffset>& front,
                                      const std::optional<PixelOffset>& side) {
    front_trust_ = front ? SensorTrust::kTrusted : SensorTrust::kLost;
    side_trust_ = side ? SensorTrust::kTrusted : SensorTrust::kLost;
    return {front, side, std::nullopt};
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

    // The fence around home is for when the walls are unknown.
    double right_m = 0.0;
    double forward_m = 0.0;
    if (seen.front) {
        right_m = seen.front->x_px / calibration.right.px_per_m;
        const double up_m = seen.front->y_px / calibration.up.px_per_m;
        if (!placed() && std::hypot(right_m, up_m) > params_.fence_m)
            refuse(seen.front, front_trust_, SensorTrust::kOutsideFence,
                   std::format("front sensor sees it {:.0f} cm from home: not trusted",
                               100.0 * std::hypot(right_m, up_m)));
    }
    if (seen.side && calibration.forward) {
        forward_m = seen.side->x_px / calibration.forward->px_per_m;
        if (!placed() && std::abs(forward_m) > params_.fence_m)
            refuse(seen.side, side_trust_, SensorTrust::kOutsideFence,
                   std::format("side sensor sees it {:.0f} cm from home: not trusted",
                               100.0 * std::abs(forward_m)));
    }
    // Both sensors see the height. If they disagree by more than the perspective explains, one
    // follows the wrong spot, and we can't tell which: trust neither.
    if (seen.front && seen.side && calibration.side_up) {
        const double front_up_m = seen.front->y_px / calibration.up.px_per_m *
                                  front_farther(calibration, params_.focal_px, forward_m);
        const double side_up_m = seen.side->y_px / calibration.side_up->px_per_m *
                                 side_farther(calibration, params_.focal_px, right_m);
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
    seen = straighten(seen);
    last_trusted_ = seen;
    return seen;
}

Vec3 HoldSession::place(const Trusted& seen, const Vec3& was_m) const {
    const Calibration& calibration = *calibration_;
    const Leaks& leaks = calibration.leaks;
    // Every direction is corrected for the others: for the leaks, and for how near the drone is to
    // the sensor. Both are much smaller than the moves themselves, so a few rounds settle on the
    // answer.
    Vec3 at = was_m;
    for (int i = 0; i < 12; ++i) {
        const Vec3 was = at;
        if (seen.front) {
            const double far = front_farther(calibration, params_.focal_px, was.y);
            at.x = (seen.front->x_px * far - leaks.forward_in_right * was.y -
                    leaks.up_in_right * was.z) /
                   calibration.right.px_per_m;
            at.z =
                (seen.front->y_px * far - leaks.right_in_up * was.x - leaks.forward_in_up * was.y) /
                calibration.up.px_per_m;
        }
        if (seen.side && calibration.forward)
            at.y = (seen.side->x_px * side_farther(calibration, params_.focal_px, was.x) -
                    leaks.right_in_forward * was.x - leaks.up_in_forward * was.z) /
                   calibration.forward->px_per_m;
        if (!seen.front && seen.side && calibration.side_up)
            at.z = seen.side->y_px * side_farther(calibration, params_.focal_px, was.x) /
                   calibration.side_up->px_per_m;
    }
    return at;
}

HoldSession::Trusted HoldSession::straighten(Trusted seen) {
    const Calibration& calibration = *calibration_;
    if (seen.front) seen.up_m = seen.front->y_px / calibration.up.px_per_m;
    if (!calibration.forward) return seen;
    const Vec3 at = last_place_m_ = place(seen, last_place_m_);
    if (seen.front || (seen.side && calibration.side_up)) seen.up_m = at.z;
    if (seen.front) {
        seen.front->x_px = at.x * calibration.right.px_per_m;
        seen.front->y_px = at.z * calibration.up.px_per_m;
    }
    if (seen.side) seen.side->x_px = at.y * calibration.forward->px_per_m;
    return seen;
}

void HoldSession::learn_drift(double now_s, const Trusted& seen, const Vec3& target_m,
                              const Vec3& speed_mps) {
    const double dt_s = std::clamp(now_s - learned_s_, 0.0, 0.1);
    learned_s_ = now_s;
    const Calibration& calibration = *calibration_;
    Vec3 off_m;
    if (seen.front) off_m.x = target_m.x - seen.front->x_px / calibration.right.px_per_m;
    if (seen.up_m) off_m.z = target_m.z - *seen.up_m;
    if (seen.side && calibration.forward)
        off_m.y = target_m.y - seen.side->x_px / calibration.forward->px_per_m;
    if (length(off_m) > params_.learn_within_m) return;
    if (const double speed = length(speed_mps); speed > 0.0) {
        const Vec3 along = speed_mps / speed;
        off_m -= along * dot(along, off_m);
    }
    const auto learn = [&](double& push_mps, double off) {
        push_mps = std::clamp(push_mps + params_.learn_per_s2 * off * dt_s, -params_.push_max_mps,
                              params_.push_max_mps);
    };
    learn(drift_push_.x, off_m.x);
    learn(drift_push_.y, off_m.y);
    learn(drift_push_.z, off_m.z);
}

HoldCommand HoldSession::against_drift(HoldCommand command) const {
    const double max_mps = params_.hold.max_speed_mps;
    command.right_mps = std::clamp(command.right_mps + drift_push_.x, -max_mps, max_mps);
    command.forward_mps = std::clamp(command.forward_mps + drift_push_.y, -max_mps, max_mps);
    command.up_mps = std::clamp(command.up_mps + drift_push_.z, -max_mps, max_mps);
    return command;
}

HoldCommand HoldSession::hold(double now_s, const Trusted& seen) {
    learn_drift(now_s, seen, {}, {});
    // Each direction steers on its own sensor. A sensor that can't be trusted: those directions
    // get zero, hover rather than steer on wrong information.
    const Calibration& calibration = *calibration_;
    HoldCommand command;
    if (seen.front)
        command.right_mps = hold_speed(params_.hold, calibration.right, seen.front->x_px);
    if (seen.up_m)
        command.up_mps =
            hold_speed(params_.hold, calibration.up, *seen.up_m * calibration.up.px_per_m);
    if (calibration.forward && seen.side)
        command.forward_mps = hold_speed(params_.hold, *calibration.forward, seen.side->x_px);
    return command;
}

double HoldSession::path_pace(const ShowSample& point, const Trusted& seen) const {
    Vec3 off_m;
    if (seen.front) off_m.x = seen.front->x_px / calibration_->right.px_per_m - point.position_m.x;
    if (seen.up_m) off_m.z = *seen.up_m - point.position_m.z;
    if (seen.side && calibration_->forward)
        off_m.y = seen.side->x_px / calibration_->forward->px_per_m - point.position_m.y;
    const bool lit = !point.color.is_off();
    const double on_path_m = lit ? params_.lit_on_path_m : params_.on_path_m;
    const double wait_path_m = lit ? params_.lit_wait_path_m : params_.wait_path_m;
    const double late = (length(off_m) - on_path_m) / (wait_path_m - on_path_m);
    // Never quite still: a steady wind can keep the drone a little off for good.
    return std::clamp(1.0 - late, 0.1, 1.0);
}

HoldCommand HoldSession::follow(double now_s, const Trusted& seen) {
    const double dt_s = now_s - path_last_s_;
    path_last_s_ = now_s;
    if (seen.front) front_seen_s_ = now_s;
    if (seen.side) side_seen_s_ = now_s;
    // How long a sensor this path needs has not been trusted.
    const double front_gone_s = now_s - front_seen_s_;
    const double side_gone_s = path_needs_side_ ? now_s - side_seen_s_ : 0.0;
    // Gone too long: we no longer know where the drone is. Stop and hold home with what can
    // still be trusted.
    if (front_gone_s > params_.coast_s + params_.pause_s) {
        end_path(
            std::format("{} stopped: the front sensor {}", path_name_, trust_text(front_trust_)));
        return hold(now_s, seen);
    }
    if (side_gone_s > params_.coast_s + params_.pause_s) {
        end_path(
            std::format("{} stopped: the side sensor {}", path_name_, trust_text(side_trust_)));
        return hold(now_s, seen);
    }
    // Gone longer than a short loss: the path waits (its clock stands still) and the drone
    // stays where it is, until the marker is back.
    const bool paused = front_gone_s > params_.coast_s || side_gone_s > params_.coast_s;
    // How fast the path runs now: 1 is as planned, 0 stands still.
    const double pace = paused ? 0.0 : path_pace(sample(path_, now_s - path_start_s_), seen);
    // After a gap in the rounds only a moment counts as waiting: where the drone is now says
    // nothing about the rest.
    path_start_s_ += paused ? dt_s : std::min(dt_s, 0.1) * (1.0 - pace);
    const double time_s = path_time_s_ = now_s - path_start_s_;
    if (time_s >= path_.duration_s()) {
        end_path(path_name_ + " done");
        return hold(now_s, seen);
    }
    const ShowSample point = sample(path_, time_s);
    const Vec3 speed_mps = point.velocity_mps * pace;
    learn_drift(now_s, seen, point.position_m, speed_mps);
    // Also while the path pauses: the drone stays there, so the line stays whole.
    path_light_ = sample(path_, time_s + params_.light_ahead_s).color;
    // Each direction follows the moving point on its own sensor. A sensor briefly lost: its
    // directions fly the point's own speed, without a correction, until it is back.
    const Calibration& calibration = *calibration_;
    HoldCommand command;
    command.right_mps = seen.front ? track_speed(params_.hold, calibration.right, seen.front->x_px,
                                                 point.position_m.x, speed_mps.x)
                                   : speed_mps.x;
    command.up_mps =
        seen.up_m ? track_speed(params_.hold, calibration.up, *seen.up_m * calibration.up.px_per_m,
                                point.position_m.z, speed_mps.z)
                  : speed_mps.z;
    if (calibration.forward)
        command.forward_mps = seen.side
                                  ? track_speed(params_.hold, *calibration.forward, seen.side->x_px,
                                                point.position_m.y, speed_mps.y)
                                  : speed_mps.y;
    return command;
}

}  // namespace lpd
