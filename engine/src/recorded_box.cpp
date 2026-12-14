#include "lpd/recorded_box.hpp"

#include <algorithm>
#include <format>
#include <limits>
#include <sstream>

namespace lpd {
namespace {

void extend(std::optional<PixelRange>& range, double at_px) {
    if (!range) range = PixelRange{at_px, at_px};
    range->min_px = std::min(range->min_px, at_px);
    range->max_px = std::max(range->max_px, at_px);
}

// One direction's edges in metres from home. The scale can be negative (the front sensor sees
// the drone's right as left), so the smallest pixel may be the largest distance.
void place(const std::optional<PixelRange>& range, const std::optional<double>& home_px,
           const std::optional<AxisScale>& scale, double& low_m, double& high_m) {
    low_m = -std::numeric_limits<double>::infinity();
    high_m = std::numeric_limits<double>::infinity();
    if (!range || !home_px || !scale) return;
    const double a_m = (range->min_px - *home_px) / scale->px_per_m;
    const double b_m = (range->max_px - *home_px) / scale->px_per_m;
    low_m = std::min(a_m, b_m);
    high_m = std::max(a_m, b_m);
}

}  // namespace

void BoxRecorder::add(double now_s, const std::optional<LedDetection>& front,
                      const std::optional<LedDetection>& side) {
    if (front && front_guard_.plausible(now_s, front->x_px, front->y_px)) {
        front_guard_.trust(now_s, front->x_px, front->y_px);
        extend(box_.front_x, front->x_px);
        extend(box_.front_y, front->y_px);
    }
    if (side && side_guard_.plausible(now_s, side->x_px, side->y_px)) {
        side_guard_.trust(now_s, side->x_px, side->y_px);
        extend(box_.side_x, side->x_px);
    }
}

FlightBox box_from_home(const RecordedBox& box, const Calibration& calibration,
                        const HomePoint& front_home, const HomePoint& side_home) {
    std::optional<double> front_x;
    std::optional<double> front_y;
    std::optional<double> side_x;
    if (const auto home = front_home.position()) {
        front_x = home->x_px;
        front_y = home->y_px;
    }
    if (const auto home = side_home.position()) side_x = home->x_px;
    FlightBox placed;
    place(box.front_x, front_x, calibration.right, placed.min.right_m, placed.max.right_m);
    place(box.front_y, front_y, calibration.up, placed.min.up_m, placed.max.up_m);
    place(box.side_x, side_x, calibration.forward, placed.min.forward_m, placed.max.forward_m);
    return placed;
}

std::string recorded_box_to_text(const RecordedBox& box) {
    std::string text;
    const auto line = [&text](const char* name, const std::optional<PixelRange>& range) {
        if (range) text += std::format("{} {} {}\n", name, range->min_px, range->max_px);
    };
    line("front_x_px", box.front_x);
    line("front_y_px", box.front_y);
    line("side_x_px", box.side_x);
    return text;
}

std::optional<RecordedBox> recorded_box_from_text(const std::string& text) {
    RecordedBox box;
    std::istringstream lines(text);
    std::string name;
    PixelRange range;
    while (lines >> name >> range.min_px >> range.max_px) {
        if (range.min_px > range.max_px) return std::nullopt;
        if (name == "front_x_px") box.front_x = range;
        if (name == "front_y_px") box.front_y = range;
        if (name == "side_x_px") box.side_x = range;
    }
    if (!box.front_x || !box.front_y) return std::nullopt;
    return box;
}

}  // namespace lpd
