#include "lpd/calibration.hpp"

#include <algorithm>
#include <cmath>
#include <format>
#include <map>
#include <numeric>
#include <sstream>

namespace lpd {

namespace {
constexpr std::array<std::pair<const char*, double Leaks::*>, 6> kLeaks{
    {{"forward_in_right", &Leaks::forward_in_right},
     {"up_in_right", &Leaks::up_in_right},
     {"right_in_up", &Leaks::right_in_up},
     {"forward_in_up", &Leaks::forward_in_up},
     {"right_in_forward", &Leaks::right_in_forward},
     {"up_in_forward", &Leaks::up_in_forward}}};
}  // namespace

namespace {
// A place this many metres nearer to the sensor. The scale says how far away the sensor is: the
// lens magnifies focal_px at one metre. The limits are for places that can't be right.
double farther(double focal_px, double px_per_m, double nearer_m) {
    if (focal_px <= 0.0) return 1.0;
    return std::clamp(1.0 - nearer_m * std::abs(px_per_m) / focal_px, 0.3, 3.0);
}
}  // namespace

double front_farther(const Calibration& calibration, double focal_px, double forward_m) {
    return farther(focal_px, calibration.right.px_per_m, forward_m);
}

// +1 for a side sensor on the drone's right, -1 on its left. There, forward is to the left in its
// picture: a negative scale.
static double side_of(const Calibration& calibration) {
    return calibration.forward->px_per_m > 0.0 ? 1.0 : -1.0;
}

double side_farther(const Calibration& calibration, double focal_px, double right_m) {
    if (!calibration.forward) return 1.0;
    return farther(focal_px, calibration.forward->px_per_m, side_of(calibration) * right_m);
}

Calibration calibration_at(const Calibration& calibration, double focal_px, const Vec3& place_m) {
    if (focal_px <= 0.0 || !calibration.forward) return calibration;
    const double front = front_farther(calibration, focal_px, place_m.y);
    const double side = side_farther(calibration, focal_px, place_m.x);
    // Coming closer also pushes what is off centre outwards: a leak that grows with the distance
    // from home.
    const auto pushed = [&](double px_per_m, double far, double from_home_px) {
        return std::abs(px_per_m) / focal_px * from_home_px / (far * far);
    };
    const Leaks& was = calibration.leaks;
    const double right_px = calibration.right.px_per_m * place_m.x + was.up_in_right * place_m.z +
                            was.forward_in_right * place_m.y;
    const double up_px = calibration.up.px_per_m * place_m.z + was.right_in_up * place_m.x +
                         was.forward_in_up * place_m.y;
    const double forward_px = calibration.forward->px_per_m * place_m.y +
                              was.right_in_forward * place_m.x + was.up_in_forward * place_m.z;
    Calibration there = calibration;
    there.right.px_per_m /= front;
    there.up.px_per_m /= front;
    there.forward->px_per_m /= side;
    if (there.side_up) there.side_up->px_per_m /= side;
    there.leaks = {.forward_in_right = was.forward_in_right / front +
                                       pushed(calibration.right.px_per_m, front, right_px),
                   .up_in_right = was.up_in_right / front,
                   .right_in_up = was.right_in_up / front,
                   .forward_in_up =
                       was.forward_in_up / front + pushed(calibration.right.px_per_m, front, up_px),
                   .right_in_forward = was.right_in_forward / side +
                                       side_of(calibration) *
                                           pushed(calibration.forward->px_per_m, side, forward_px),
                   .up_in_forward = was.up_in_forward / side};
    return there;
}

std::string calibration_to_text(const Calibration& calibration) {
    std::string text = std::format("right_px_per_m {}\nup_px_per_m {}\n",
                                   calibration.right.px_per_m, calibration.up.px_per_m);
    if (calibration.forward)
        text += std::format("forward_px_per_m {}\n", calibration.forward->px_per_m);
    if (calibration.side_up)
        text += std::format("side_up_px_per_m {}\n", calibration.side_up->px_per_m);
    for (const auto& [name, leak] : kLeaks)
        if (calibration.leaks.*leak != 0.0)
            text += std::format("{}_px_per_m {}\n", name, calibration.leaks.*leak);
    return text;
}

std::optional<Calibration> calibration_from_text(std::string_view text) {
    std::istringstream lines{std::string(text)};
    std::map<std::string, double> values;
    std::string name;
    double value = 0.0;
    while (lines >> name >> value) {
        // A scale of zero (or not a number) would divide by zero when holding.
        if (!std::isfinite(value) || value == 0.0) return std::nullopt;
        values[name] = value;
    }
    if (!values.contains("right_px_per_m") || !values.contains("up_px_per_m")) return std::nullopt;
    Calibration calibration{.right = {values["right_px_per_m"]}, .up = {values["up_px_per_m"]}};
    if (values.contains("forward_px_per_m"))
        calibration.forward = AxisScale{values["forward_px_per_m"]};
    if (values.contains("side_up_px_per_m"))
        calibration.side_up = AxisScale{values["side_up_px_per_m"]};
    for (const auto& [leak_name, leak] : kLeaks)
        if (const auto found = values.find(std::string(leak_name) + "_px_per_m");
            found != values.end())
            calibration.leaks.*leak = found->second;
    return calibration;
}

namespace {

// The average, if every value has its sign and lies within max_spread of it.
std::optional<double> agreed(const std::vector<double>& values, double max_spread) {
    if (values.empty()) return std::nullopt;
    const double mean = std::accumulate(values.begin(), values.end(), 0.0) / values.size();
    for (const double value : values)
        if (std::abs(value - mean) > max_spread * std::abs(mean)) return std::nullopt;
    return mean;
}

// The direction of a move, as a word: right or left, up or down, forward or backward.
const char* direction_name(int axis, double sign) {
    constexpr const char* kOut[] = {"right", "up", "forward"};
    constexpr const char* kBack[] = {"left", "down", "backward"};
    return sign > 0 ? kOut[axis] : kBack[axis];
}

}  // namespace

Calibrator::Calibrator(const CalibrationParams& params, bool with_side)
    : params_(params), with_side_(with_side) {
    std::vector<Axis> axes{Axis::kRight, Axis::kUp};
    if (with_side) axes.push_back(Axis::kForward);
    for (const Axis axis : axes) {
        moves_.push_back({axis, +1.0});
        moves_.push_back({axis, -1.0});
    }
}

bool Calibrator::start(double now_s, const std::optional<PixelOffset>& front,
                       const std::optional<PixelOffset>& side,
                       const std::optional<Calibration>& before) {
    if (!front || (with_side_ && !side)) return false;
    before_ = before;
    for (int axis = 0; axis < 3; ++axis) {
        samples_[axis].clear();
        scale_[axis].reset();
    }
    side_up_samples_.clear();
    rounds_.clear();
    sent_.clear();
    speed_mps_ = flown_m_ = {};
    last_s_ = now_s;
    result_.reset();
    failure_.clear();
    index_ = 0;
    running_ = true;
    begin_move(now_s, *front, side);
    return true;
}

void Calibrator::begin_move(double now_s, const PixelOffset& front,
                            const std::optional<PixelOffset>& side) {
    front_before_ = front;
    side_before_ = side;
    phase_ = Phase::kMoving;
    phase_start_s_ = now_s;
}

std::optional<double> Calibrator::metres_from_home(Axis axis,
                                                   const std::optional<PixelOffset>& front,
                                                   const std::optional<PixelOffset>& side) const {
    auto scale = scale_[static_cast<int>(axis)];
    if (!scale && before_) {
        if (axis == Axis::kRight) scale = before_->right.px_per_m;
        if (axis == Axis::kUp) scale = before_->up.px_per_m;
        if (axis == Axis::kForward && before_->forward) scale = before_->forward->px_per_m;
    }
    if (!scale) return std::nullopt;
    switch (axis) {
        case Axis::kRight:
            if (front) return front->x_px / *scale;
            break;
        case Axis::kUp:
            if (front) return front->y_px / *scale;
            break;
        case Axis::kForward:
            if (side) return side->x_px / *scale;
            break;
    }
    return std::nullopt;
}

HoldCommand Calibrator::hold_known(const std::optional<PixelOffset>& front,
                                   const std::optional<PixelOffset>& side,
                                   std::optional<Axis> free_axis) const {
    HoldCommand command;
    double* speeds[] = {&command.right_mps, &command.up_mps, &command.forward_mps};
    for (const Axis axis : {Axis::kRight, Axis::kUp, Axis::kForward}) {
        if (axis == free_axis) continue;
        const auto from_home_m = metres_from_home(axis, front, side);
        if (!from_home_m) continue;
        // hold_speed takes pixels and a scale; one metre at a scale of 1 px/m is the same.
        *speeds[static_cast<int>(axis)] = hold_speed(params_.hold, {1.0}, *from_home_m);
    }
    return command;
}

HoldCommand Calibrator::update(double now_s, const std::optional<PixelOffset>& front,
                               const std::optional<PixelOffset>& side) {
    if (!running_) return {};
    // Where the drone should be by now: it starts on a command late and speeds up slowly (both
    // measured, see rift_sim.hpp).
    constexpr double kDelay_s = 0.2;
    constexpr double kResponse_s = 0.35;
    while (sent_.size() > 1 && sent_[1].first <= now_s - kDelay_s) sent_.pop_front();
    const HoldCommand command = !sent_.empty() && sent_.front().first <= now_s - kDelay_s
                                    ? sent_.front().second
                                    : HoldCommand{};
    const double dt_s = std::min(now_s - last_s_, kResponse_s);
    last_s_ = now_s;
    const std::array<double, 3> wanted_mps{command.right_mps, command.up_mps, command.forward_mps};
    for (std::size_t i = 0; i < 3; ++i) {
        speed_mps_[i] += (wanted_mps[i] - speed_mps_[i]) * dt_s / kResponse_s;
        flown_m_[i] += speed_mps_[i] * dt_s;
    }
    if (front && side) rounds_.push_back({now_s, flown_m_, {front->x_px, front->y_px, side->x_px}});
    const HoldCommand next = next_command(now_s, front, side);
    sent_.emplace_back(now_s, next);
    return next;
}

HoldCommand Calibrator::next_command(double now_s, const std::optional<PixelOffset>& front,
                                     const std::optional<PixelOffset>& side) {
    const Move& move = moves_[index_];
    const double in_phase_s = now_s - phase_start_s_;
    switch (phase_) {
        case Phase::kMoving: {
            if (in_phase_s >= params_.move_s) {
                phase_ = Phase::kSettling;
                phase_start_s_ = now_s;
                return hold_known(front, side, move.axis);
            }
            HoldCommand command = hold_known(front, side, move.axis);
            const double speed = move.sign * params_.speed_mps;
            switch (move.axis) {
                case Axis::kRight:
                    command.right_mps = speed;
                    break;
                case Axis::kUp:
                    command.up_mps = speed;
                    break;
                case Axis::kForward:
                    command.forward_mps = speed;
                    break;
            }
            return command;
        }
        case Phase::kSettling: {
            // Wait, then measure as soon as every sensor it needs sees the marker.
            const HoldCommand command = hold_known(front, side, move.axis);
            if (in_phase_s < params_.settle_s) return command;
            if (!front || (with_side_ && !side)) {
                if (in_phase_s >= params_.settle_s + params_.wait_s)
                    fail(std::format("a sensor lost the marker after the {} move",
                                     direction_name(static_cast<int>(move.axis), move.sign)));
                return command;
            }
            if (!measure(*front, side)) return {};
            phase_ = Phase::kReturning;
            phase_start_s_ = now_s;
            home_since_s_.reset();
            return hold_known(front, side, std::nullopt);
        }
        case Phase::kReturning: {
            // Fly back home in every direction known so far, this one included, then wait
            // until it stays there.
            const auto from_home_m = metres_from_home(move.axis, front, side);
            const bool all_seen = front && (!with_side_ || side);
            if (all_seen && from_home_m && std::abs(*from_home_m) <= params_.home_m) {
                if (!home_since_s_) home_since_s_ = now_s;
            } else {
                home_since_s_.reset();
            }
            if (home_since_s_ && now_s - *home_since_s_ >= params_.home_still_s) {
                ++index_;
                if (index_ == moves_.size()) {
                    finish();
                    return {};
                }
                begin_move(now_s, *front, side);
                return hold_known(front, side, moves_[index_].axis);
            }
            if (in_phase_s >= params_.return_timeout_s) {
                fail(std::format("it did not get back home after the {} move",
                                 direction_name(static_cast<int>(move.axis), move.sign)));
                return {};
            }
            return hold_known(front, side, std::nullopt);
        }
    }
    return {};
}

bool Calibrator::measure(const PixelOffset& front, const std::optional<PixelOffset>& side) {
    const Move& move = moves_[index_];
    const int axis = static_cast<int>(move.axis);
    const double commanded_m = move.sign * params_.speed_mps * params_.move_s;
    const double front_dx = front.x_px - front_before_.x_px;
    const double front_dy = front.y_px - front_before_.y_px;
    double side_dx = 0.0;
    double side_dy = 0.0;
    if (side && side_before_) {
        side_dx = side->x_px - side_before_->x_px;
        side_dy = side->y_px - side_before_->y_px;
    }
    // Which picture direction shows this move (along), and which should barely change (across).
    double along_px = 0.0;
    double across_px = 0.0;
    switch (move.axis) {
        case Axis::kRight:  // the front sensor sees right as x
            along_px = front_dx;
            across_px = front_dy;
            break;
        case Axis::kUp:  // and up as y
            along_px = front_dy;
            across_px = front_dx;
            break;
        case Axis::kForward:  // the side sensor sees forward as x
            along_px = side_dx;
            across_px = side_dy;
            break;
    }
    const auto scale = measure_scale(commanded_m, along_px, across_px, params_.check);
    // Going forward, the front sensor should barely see sideways movement.
    const bool went_sideways =
        move.axis == Axis::kForward && std::abs(front_dx) > std::abs(along_px);
    if (!scale || went_sideways) {
        fail(
            std::format("the {} move did not show up as expected: {:.0f} px along, {:.0f} px "
                        "across{}",
                        direction_name(axis, move.sign), along_px, across_px,
                        went_sideways ? ", and the front sensor saw it go sideways" : ""));
        return false;
    }
    samples_[axis].push_back(scale->px_per_m);
    // The side sensor sees up as y too: a second opinion on the height while holding.
    if (move.axis == Axis::kUp && side) {
        const auto side_up = measure_scale(commanded_m, side_dy, side_dx, params_.check);
        if (side_up) side_up_samples_.push_back(side_up->px_per_m);
    }
    if (samples_[axis].size() == 1) {
        scale_[axis] = scale->px_per_m;  // first estimate: enough to fly back home
        return true;
    }
    // Both moves done: they must agree.
    scale_[axis] = agreed(samples_[axis], params_.max_spread);
    if (!scale_[axis]) {
        fail(std::format("{} and {} measured too differently ({:.0f} and {:.0f} px/m)",
                         direction_name(axis, 1.0), direction_name(axis, -1.0),
                         std::abs(samples_[axis][0]), std::abs(samples_[axis][1])));
        return false;
    }
    return true;
}

void Calibrator::finish() {
    running_ = false;
    Calibration calibration{.right = {*scale_[0]}, .up = {*scale_[1]}};
    if (with_side_) {
        calibration.forward = AxisScale{*scale_[2]};
        // Only as a second opinion when both up and down showed it clearly and alike.
        if (side_up_samples_.size() == 2) {
            const auto side_up = agreed(side_up_samples_, params_.max_spread);
            if (side_up) calibration.side_up = AxisScale{*side_up};
        }
    }
    if (with_side_) calibration.leaks = measure_leaks();
    result_ = calibration;
}

Leaks Calibrator::measure_leaks() const {
    // Changes over a second, not places: the drone also drifts, and that adds up over a minute.
    // Least squares: the pixels per metre in each direction that explain those changes best.
    std::array<std::array<double, 3>, 3> moved{};  // flown x flown
    std::array<std::array<double, 3>, 3> shown{};  // picture x flown
    for (std::size_t from = 0, to = 0; to < rounds_.size(); ++to) {
        while (rounds_[from].time_s < rounds_[to].time_s - 1.0) ++from;
        for (std::size_t i = 0; i < 3; ++i) {
            const double flown_m = rounds_[to].flown_m[i] - rounds_[from].flown_m[i];
            for (std::size_t j = 0; j < 3; ++j) {
                moved[i][j] += flown_m * (rounds_[to].flown_m[j] - rounds_[from].flown_m[j]);
                shown[j][i] += flown_m * (rounds_[to].seen_px[j] - rounds_[from].seen_px[j]);
            }
        }
    }
    const auto determinant = [](const std::array<std::array<double, 3>, 3>& m) {
        return m[0][0] * (m[1][1] * m[2][2] - m[1][2] * m[2][1]) -
               m[0][1] * (m[1][0] * m[2][2] - m[1][2] * m[2][0]) +
               m[0][2] * (m[1][0] * m[2][1] - m[1][1] * m[2][0]);
    };
    const double all = determinant(moved);
    if (std::abs(all) < 1e-9) return {};
    std::array<std::array<double, 3>, 3> px_per_m{};  // picture x direction
    for (std::size_t picture = 0; picture < 3; ++picture)
        for (std::size_t direction = 0; direction < 3; ++direction) {
            auto replaced = moved;
            for (std::size_t i = 0; i < 3; ++i) replaced[i][direction] = shown[picture][i];
            px_per_m[picture][direction] = determinant(replaced) / all;
            // More than this isn't a sensor that stands a bit crooked: don't correct for it.
            if (picture != direction &&
                std::abs(px_per_m[picture][direction]) > 0.4 * std::abs(*scale_[picture]))
                return {};
        }
    return {.forward_in_right = px_per_m[0][2],
            .up_in_right = px_per_m[0][1],
            .right_in_up = px_per_m[1][0],
            .forward_in_up = px_per_m[1][2],
            .right_in_forward = px_per_m[2][0],
            .up_in_forward = px_per_m[2][1]};
}

void Calibrator::fail(std::string why) {
    running_ = false;
    failure_ = std::move(why);
}

std::string Calibrator::step() const {
    if (!running_) return "done";
    const Move& move = moves_[index_];
    const char* phase = phase_ == Phase::kMoving     ? "moving"
                        : phase_ == Phase::kSettling ? "measuring"
                                                     : "back to home";
    return std::format("{}: {}", direction_name(static_cast<int>(move.axis), move.sign), phase);
}

}  // namespace lpd
