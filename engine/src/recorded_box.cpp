#include "lpd/recorded_box.hpp"

#include <algorithm>
#include <array>
#include <format>
#include <limits>
#include <sstream>

namespace lpd {
namespace {

// Flatter than this, the 15 cm the drone stays from every edge leaves almost nothing (about 45 cm).
constexpr double kSmallest_px = 150.0;

// Between the lower and the higher half of the values: the innermost one of each.
std::optional<PixelRange> between_halves(std::array<double, kBoxCorners> at_px) {
    std::ranges::sort(at_px);
    const double low_px = at_px[kBoxCorners / 2 - 1];
    const double high_px = at_px[kBoxCorners / 2];
    if (high_px - low_px < kSmallest_px) return std::nullopt;
    return PixelRange{low_px, high_px};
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

std::optional<RecordedBox> box_from_corners(const std::vector<BoxCorner>& corners) {
    if (corners.size() != kBoxCorners) return std::nullopt;
    std::array<double, kBoxCorners> front_x{}, front_y{}, side_x{}, side_y{};
    bool with_side = true;
    for (std::size_t i = 0; i < kBoxCorners; ++i) {
        front_x[i] = corners[i].front.x_px;
        front_y[i] = corners[i].front.y_px;
        with_side = with_side && corners[i].side.has_value();
        side_x[i] = corners[i].side ? corners[i].side->x_px : 0.0;
        side_y[i] = corners[i].side ? corners[i].side->y_px : 0.0;
    }
    const auto x = between_halves(front_x);
    const auto y = between_halves(front_y);
    if (!x || !y) return std::nullopt;
    RecordedBox box{.front_x = *x, .front_y = *y, .side_x = {}, .side_y = {}};
    if (!with_side) return box;
    box.side_x = between_halves(side_x);
    box.side_y = between_halves(side_y);
    if (!box.side_x || !box.side_y) return std::nullopt;
    return box;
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

std::string corners_to_text(const std::vector<BoxCorner>& corners) {
    std::string text;
    for (const BoxCorner& corner : corners) {
        text += std::format("corner {} {}", corner.front.x_px, corner.front.y_px);
        if (corner.side) text += std::format(" {} {}", corner.side->x_px, corner.side->y_px);
        text += "\n";
    }
    return text;
}

std::optional<std::vector<BoxCorner>> corners_from_text(const std::string& text) {
    std::vector<BoxCorner> corners;
    std::istringstream lines(text);
    std::string line;
    while (std::getline(lines, line)) {
        std::istringstream in(line);
        std::string name;
        BoxCorner corner;
        if (!(in >> name >> corner.front.x_px >> corner.front.y_px) || name != "corner")
            return std::nullopt;
        LedDetection side;
        if (in >> side.x_px >> side.y_px) corner.side = side;
        corners.push_back(corner);
    }
    if (!box_from_corners(corners)) return std::nullopt;
    return corners;
}

}  // namespace lpd
