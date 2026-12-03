#include "lpd/calibration.hpp"

#include <cmath>
#include <format>
#include <map>
#include <numeric>
#include <sstream>

namespace lpd {

std::string calibration_to_text(const Calibration& calibration) {
    std::string text = std::format("right_px_per_m {}\nup_px_per_m {}\n",
                                   calibration.right.px_per_m, calibration.up.px_per_m);
    if (calibration.forward)
        text += std::format("forward_px_per_m {}\n", calibration.forward->px_per_m);
    if (calibration.side_up)
        text += std::format("side_up_px_per_m {}\n", calibration.side_up->px_per_m);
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

const char* axis_name(int axis) {
    constexpr const char* kNames[] = {"right", "up", "forward"};
    return kNames[axis];
}

}  // namespace

Calibrator::Calibrator(const CalibrationParams& params, bool with_side)
    : params_(params), with_side_(with_side) {
    std::vector<Axis> axes{Axis::kRight, Axis::kUp};
    if (with_side) axes.push_back(Axis::kForward);
    for (const Axis axis : axes) {
        for (int round = 0; round < params.rounds; ++round) {
            moves_.push_back({axis, +1.0});
            moves_.push_back({axis, -1.0});
        }
    }
}

bool Calibrator::start(double now_s, const std::optional<PixelOffset>& front,
                       const std::optional<PixelOffset>& side) {
    if (!front || (with_side_ && !side)) return false;
    right_px_per_m_.clear();
    up_px_per_m_.clear();
    forward_px_per_m_.clear();
    side_up_px_per_m_.clear();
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
    moving_ = true;
    phase_start_s_ = now_s;
}

HoldCommand Calibrator::update(double now_s, const std::optional<PixelOffset>& front,
                               const std::optional<PixelOffset>& side) {
    if (!running_) return {};
    const Move& move = moves_[index_];
    const double in_phase_s = now_s - phase_start_s_;
    if (moving_) {
        if (in_phase_s < params_.move_s) {
            const double speed = move.sign * params_.speed_mps;
            switch (move.axis) {
                case Axis::kRight:
                    return {.right_mps = speed};
                case Axis::kUp:
                    return {.up_mps = speed};
                case Axis::kForward:
                    return {.forward_mps = speed};
            }
        }
        moving_ = false;
        phase_start_s_ = now_s;
        return {};
    }
    // Settling: wait, then measure as soon as every sensor it needs sees the marker.
    if (in_phase_s < params_.settle_s) return {};
    if (!front || (with_side_ && !side)) {
        if (in_phase_s >= params_.settle_s + params_.wait_s)
            fail(std::format("a sensor lost the marker after the {} move",
                             axis_name(static_cast<int>(move.axis))));
        return {};
    }
    if (!measure(*front, side)) return {};
    ++index_;
    if (index_ == moves_.size()) {
        finish();
        return {};
    }
    begin_move(now_s, *front, side);
    return {};
}

bool Calibrator::measure(const PixelOffset& front, const std::optional<PixelOffset>& side) {
    const Move& move = moves_[index_];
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
    std::vector<double>* samples = nullptr;
    switch (move.axis) {
        case Axis::kRight:  // the front sensor sees right as x
            along_px = front_dx;
            across_px = front_dy;
            samples = &right_px_per_m_;
            break;
        case Axis::kUp:  // and up as y
            along_px = front_dy;
            across_px = front_dx;
            samples = &up_px_per_m_;
            break;
        case Axis::kForward:  // the side sensor sees forward as x
            along_px = side_dx;
            across_px = side_dy;
            samples = &forward_px_per_m_;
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
                        axis_name(static_cast<int>(move.axis)), along_px, across_px,
                        went_sideways ? ", and the front sensor saw it go sideways" : ""));
        return false;
    }
    samples->push_back(scale->px_per_m);
    // The side sensor sees up as y too: a second opinion on the height while holding.
    if (move.axis == Axis::kUp && side) {
        const auto side_up = measure_scale(commanded_m, side_dy, side_dx, params_.check);
        if (side_up) side_up_px_per_m_.push_back(side_up->px_per_m);
    }
    return true;
}

void Calibrator::finish() {
    running_ = false;
    const auto right = agreed(right_px_per_m_, params_.max_spread);
    const auto up = agreed(up_px_per_m_, params_.max_spread);
    if (!right || !up) {
        failure_ = "the moves of one direction measured too differently (drift or a wrong spot)";
        return;
    }
    Calibration calibration{.right = {*right}, .up = {*up}};
    if (with_side_) {
        const auto forward = agreed(forward_px_per_m_, params_.max_spread);
        if (!forward) {
            failure_ = "the forward moves measured too differently (drift or a wrong spot)";
            return;
        }
        calibration.forward = AxisScale{*forward};
        // Only as a second opinion when every up move showed it clearly and alike.
        if (side_up_px_per_m_.size() == up_px_per_m_.size()) {
            const auto side_up = agreed(side_up_px_per_m_, params_.max_spread);
            if (side_up) calibration.side_up = AxisScale{*side_up};
        }
    }
    result_ = calibration;
}

void Calibrator::fail(std::string why) {
    running_ = false;
    failure_ = std::move(why);
}

std::string Calibrator::step() const {
    if (!running_) return "done";
    const Move& move = moves_[index_];
    const int per_axis = 2 * params_.rounds;
    return std::format("{} {}, move {} of {}, {}", axis_name(static_cast<int>(move.axis)),
                       move.sign > 0 ? "out" : "back", index_ % per_axis + 1, per_axis,
                       moving_ ? "moving" : "settling");
}

}  // namespace lpd
