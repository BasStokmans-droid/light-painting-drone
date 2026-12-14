#include "lpd/show.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <sstream>

namespace lpd {

double Show::duration_s() const { return waypoints.empty() ? 0.0 : waypoints.back().time_s; }

ShowSample sample(const Show& show, double time_s) {
    const auto& wps = show.waypoints;
    if (wps.empty()) {
        return {};
    }
    if (time_s <= wps.front().time_s) {
        return {wps.front().position_m, {}, wps.front().color};
    }
    if (time_s >= wps.back().time_s) {
        return {wps.back().position_m, {}, wps.back().color};
    }

    // `next` is the first waypoint after time_s, so we are on the segment [next - 1, next].
    const auto next =
        std::upper_bound(wps.begin(), wps.end(), time_s,
                         [](double t, const Waypoint& waypoint) { return t < waypoint.time_s; });
    const Waypoint& from = *(next - 1);
    const Waypoint& to = *next;

    const double segment_s = to.time_s - from.time_s;
    const double fraction = (time_s - from.time_s) / segment_s;
    const Vec3 step_m = to.position_m - from.position_m;
    return {from.position_m + step_m * fraction, step_m / segment_s, from.color};
}

Show make_circle_show(const Vec3& center_m, double radius_m, double duration_s, Rgbw color,
                      int segments) {
    Show show;
    show.waypoints.reserve(static_cast<std::size_t>(segments) + 1);
    for (int i = 0; i <= segments; ++i) {
        const double fraction = static_cast<double>(i) / segments;
        const double angle_rad = 2.0 * std::numbers::pi * fraction;
        const Vec3 offset_m{radius_m * std::cos(angle_rad), 0.0, radius_m * std::sin(angle_rad)};
        show.waypoints.push_back({fraction * duration_s, center_m + offset_m, color});
    }
    return show;
}

StrokeShow make_stroke_show(const std::vector<Stroke>& strokes, const Vec3& start_m,
                            const StrokeShowParams& params) {
    // Even a zero-length move gets a little time, so waypoint times always move forward.
    constexpr double kMinMoveS = 0.1;
    StrokeShow result;
    auto& wps = result.show.waypoints;
    double time_s = 0.0;
    wps.push_back({time_s, start_m, kLedOff});

    // A waypoint's colour applies to the segment that starts there.
    auto move_to = [&](const Vec3& p, double speed_mps, Rgbw color_from_here) {
        time_s += std::max(kMinMoveS, length(p - wps.back().position_m) / speed_mps);
        wps.push_back({time_s, p, color_from_here});
    };

    for (const Stroke& stroke : strokes) {
        if (stroke.points_m.size() < 2) continue;
        move_to(stroke.points_m.front(), params.travel_speed_mps, kLedOff);  // travel, dark
        time_s += params.settle_s;  // settle, then light on
        wps.push_back({time_s, stroke.points_m.front(), stroke.color});

        const double start_s = time_s;
        for (std::size_t i = 1; i < stroke.points_m.size(); ++i) {
            const bool last = i + 1 == stroke.points_m.size();
            move_to(stroke.points_m[i], params.draw_speed_mps, last ? kLedOff : stroke.color);
        }
        result.cues.push_back({stroke.name, start_s, time_s});
    }
    return result;
}

bool Show::has_light() const {
    return std::ranges::any_of(waypoints,
                               [](const Waypoint& point) { return !point.color.is_off(); });
}

std::optional<Show> path_from_text(const std::string& text) {
    Show path;
    std::istringstream lines(text);
    std::string line;
    while (std::getline(lines, line)) {
        const auto first = line.find_first_not_of(" \t\r");
        if (first == std::string::npos || line[first] == '#') continue;
        std::istringstream fields(line);
        Waypoint point;
        if (!(fields >> point.time_s >> point.position_m.x >> point.position_m.y >>
              point.position_m.z))
            return std::nullopt;
        if (int red = 0; fields >> red) {
            int green = 0;
            int blue = 0;
            int white = 0;
            if (!(fields >> green >> blue >> white)) return std::nullopt;
            const auto level = [](int value) {
                return static_cast<std::uint8_t>(std::clamp(value, 0, 255));
            };
            point.color = {level(red), level(green), level(blue), level(white)};
        }
        path.waypoints.push_back(point);
    }
    return path;
}

}  // namespace lpd
