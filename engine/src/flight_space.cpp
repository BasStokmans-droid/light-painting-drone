#include "lpd/flight_space.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <format>
#include <sstream>

namespace lpd {
namespace {

// What both sensors see of one spot: front x and y, side x and y.
using Seen = std::array<double, 4>;
using Place = std::array<double, 3>;  // left, back, up
using Slopes = std::array<Seen, 3>;   // how Seen changes per step in left, back and up

constexpr double kMaxMisfit_px = 25.0;  // the real flights fit within about 3 px
constexpr double kLeastVolume = 1e6;    // 100 px in every direction
constexpr double kLeastSize_m = 0.3;    // smaller than twice the margin: nowhere to fly

Seen seen_at(const SpaceCorner& corner) {
    return {corner.front.x_px, corner.front.y_px, corner.side.x_px, corner.side.y_px};
}

// What the sensors see at a place between the corners: the average of the eight corners, each
// counting more the closer it is. Along every edge that is the straight line between its corners.
Seen between_corners(const std::vector<SpaceCorner>& corners, const Place& place) {
    const auto [left, back, up] = place;
    const std::array<double, 4> round{(1 - left) * (1 - back), left * (1 - back), left * back,
                                      (1 - left) * back};
    Seen seen{};
    for (std::size_t i = 0; i < kBoxCorners; ++i) {
        const double weight = round[i % 4] * (i < 4 ? 1 - up : up);
        const Seen corner = seen_at(corners[i]);
        for (std::size_t k = 0; k < seen.size(); ++k) seen[k] += weight * corner[k];
    }
    return seen;
}

Slopes slopes_at(const std::vector<SpaceCorner>& corners, const Place& place) {
    Slopes slopes{};
    for (std::size_t axis = 0; axis < 3; ++axis) {
        // Straight in each direction, so the slope is simply the far side minus the near side.
        Place low = place;
        Place high = place;
        low[axis] = 0.0;
        high[axis] = 1.0;
        const Seen from = between_corners(corners, low);
        const Seen to = between_corners(corners, high);
        for (std::size_t k = 0; k < from.size(); ++k) slopes[axis][k] = to[k] - from[k];
    }
    return slopes;
}

double dot(const Seen& a, const Seen& b) {
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[3] * b[3];
}

double determinant(const std::array<Place, 3>& m) {
    return m[0][0] * (m[1][1] * m[2][2] - m[1][2] * m[2][1]) -
           m[0][1] * (m[1][0] * m[2][2] - m[1][2] * m[2][0]) +
           m[0][2] * (m[1][0] * m[2][1] - m[1][1] * m[2][0]);
}

// The smallest box around a path.
struct Reach {
    Vec3 low;
    Vec3 high;
};
Reach reach_of(const Show& path) {
    Vec3 low = path.waypoints.front().position_m;
    Vec3 high = low;
    for (const Waypoint& point : path.waypoints) {
        const Vec3& at = point.position_m;
        low = {std::min(low.x, at.x), std::min(low.y, at.y), std::min(low.z, at.z)};
        high = {std::max(high.x, at.x), std::max(high.y, at.y), std::max(high.z, at.z)};
    }
    return {low, high};
}

struct Fit {
    Place place;
    double misfit_px;
};

// Walks from `place` to where the corners' picture matches what was seen (Gauss-Newton: follow
// the slopes to where the difference should be zero, look again, repeat).
Fit walk_to(const std::vector<SpaceCorner>& corners, const Seen& seen, Place place) {
    const auto difference = [&] {
        Seen off = between_corners(corners, place);
        for (std::size_t k = 0; k < off.size(); ++k) off[k] = seen[k] - off[k];
        return off;
    };
    for (int step = 0; step < 30; ++step) {
        const Seen off = difference();
        const Slopes slopes = slopes_at(corners, place);
        std::array<Place, 3> m{};
        Place goal{};
        for (std::size_t i = 0; i < 3; ++i) {
            goal[i] = dot(slopes[i], off);
            for (std::size_t j = 0; j < 3; ++j) m[i][j] = dot(slopes[i], slopes[j]);
            m[i][i] += 1e-3;
        }
        const double all = determinant(m);
        if (std::abs(all) < 1e-9) break;
        for (std::size_t axis = 0; axis < 3; ++axis) {
            auto replaced = m;
            for (std::size_t i = 0; i < 3; ++i) replaced[i][axis] = goal[i];
            const double move = std::clamp(determinant(replaced) / all, -0.3, 0.3);
            place[axis] = std::clamp(place[axis] + move, -1.0, 2.0);
        }
    }
    const Seen off = difference();
    return {place, std::sqrt(dot(off, off) / 4.0)};
}

}  // namespace

bool is_space(const std::vector<SpaceCorner>& corners) {
    if (corners.size() != kBoxCorners) return false;
    // At every corner, left, back and up must be three really different directions, and the same
    // way round: a flat or twisted shape fails.
    double first = 0.0;
    for (std::size_t i = 0; i < kBoxCorners; ++i) {
        const bool left = i % 4 == 1 || i % 4 == 2;
        const bool back = i % 4 >= 2;
        const Slopes slopes =
            slopes_at(corners, {left ? 1.0 : 0.0, back ? 1.0 : 0.0, i < 4 ? 0.0 : 1.0});
        // Front x shows left, side x shows back, front y shows up.
        const double volume = determinant({{{slopes[0][0], slopes[0][2], slopes[0][1]},
                                            {slopes[1][0], slopes[1][2], slopes[1][1]},
                                            {slopes[2][0], slopes[2][2], slopes[2][1]}}});
        if (i == 0) first = volume;
        if (std::abs(volume) < kLeastVolume || volume * first < 0.0) return false;
    }
    return true;
}

std::optional<SpacePlace> place_in_space(const std::vector<SpaceCorner>& corners,
                                         const LedDetection& front, const LedDetection& side) {
    if (corners.size() != kBoxCorners) return std::nullopt;
    const Seen seen = seen_at({front, side});
    const Fit fit = walk_to(corners, seen, {0.5, 0.5, 0.5});
    if (fit.misfit_px > kMaxMisfit_px) return std::nullopt;
    return SpacePlace{.left = fit.place[0], .back = fit.place[1], .up = fit.place[2]};
}

BoxPoint SpaceAroundHome::from_home(const SpacePlace& place) const {
    return {.right_m = (place.left - home.left) * size.right_m,
            .forward_m = (place.back - home.back) * size.forward_m,
            .up_m = (place.up - home.up) * size.up_m};
}

std::optional<SpaceAroundHome> space_around_home(const std::vector<SpaceCorner>& corners,
                                                 const Calibration& calibration,
                                                 const LedDetection& front_home,
                                                 const LedDetection& side_home) {
    const auto home = place_in_space(corners, front_home, side_home);
    if (!home || !calibration.forward) return std::nullopt;
    const Slopes slopes = slopes_at(corners, {home->left, home->back, home->up});
    SpaceAroundHome space;
    space.home = *home;
    // The drone faces the front sensor: the room's left is its right, the room's back its back.
    space.size = {.right_m = slopes[0][0] / calibration.right.px_per_m,
                  .forward_m = slopes[1][2] / calibration.forward->px_per_m,
                  .up_m = slopes[2][1] / calibration.up.px_per_m};
    if (space.size.right_m < kLeastSize_m || space.size.forward_m > -kLeastSize_m ||
        space.size.up_m < kLeastSize_m)
        return std::nullopt;
    const BoxPoint right_back_floor = space.from_home({.left = 0.0, .back = 1.0, .up = 0.0});
    const BoxPoint left_front_ceiling = space.from_home({.left = 1.0, .back = 0.0, .up = 1.0});
    space.walls = {.min = right_back_floor, .max = left_front_ceiling};
    return space;
}

SpaceCorner seen_from_home(const std::vector<SpaceCorner>& corners, const SpaceAroundHome& space,
                           const BoxPoint& at) {
    const Seen seen =
        between_corners(corners, {space.home.left + at.right_m / space.size.right_m,
                                  space.home.back + at.forward_m / space.size.forward_m,
                                  space.home.up + at.up_m / space.size.up_m});
    return {.front = {.x_px = seen[0], .y_px = seen[1]},
            .side = {.x_px = seen[2], .y_px = seen[3]}};
}

std::optional<SpaceCorner> roomiest_home(const std::vector<SpaceCorner>& corners,
                                         const SpaceAroundHome& space, const Show& path,
                                         double margin_m) {
    if (path.waypoints.empty()) return std::nullopt;
    const auto [low, high] = reach_of(path);
    const auto& [min, max] = space.walls;
    if (high.x - low.x + 2.0 * margin_m > max.right_m - min.right_m ||
        high.y - low.y + 2.0 * margin_m > max.forward_m - min.forward_m ||
        high.z - low.z + 2.0 * margin_m > max.up_m - min.up_m)
        return std::nullopt;
    return seen_from_home(corners, space,
                          {.right_m = (min.right_m + max.right_m - low.x - high.x) / 2.0,
                           .forward_m = (min.forward_m + max.forward_m - low.y - high.y) / 2.0,
                           .up_m = (min.up_m + max.up_m - low.z - high.z) / 2.0});
}

double times_to_fill(const SpaceAroundHome& space, const Show& path, double margin_m) {
    if (path.waypoints.empty()) return 0.0;
    const auto [low, high] = reach_of(path);
    const auto& [min, max] = space.walls;
    const auto fits = [&](double room_m, double reach_m) {
        return (room_m - 2.0 * margin_m) / std::max(reach_m, 0.01);
    };
    return std::min({fits(max.right_m - min.right_m, high.x - low.x),
                     fits(max.forward_m - min.forward_m, high.y - low.y),
                     fits(max.up_m - min.up_m, high.z - low.z)});
}

Show enlarged(const Show& path, double times) {
    Show result = path;
    for (std::size_t i = 0; i < path.waypoints.size(); ++i) {
        result.waypoints[i].position_m = path.waypoints[i].position_m * times;
        if (i == 0) continue;
        const Waypoint& from = path.waypoints[i - 1];
        const Waypoint& to = path.waypoints[i];
        // A longer line takes longer. Waiting takes as long as before.
        const bool waits = length(to.position_m - from.position_m) < 1e-6;
        result.waypoints[i].time_s =
            result.waypoints[i - 1].time_s + (to.time_s - from.time_s) * (waits ? 1.0 : times);
    }
    return result;
}

SpaceCorner middle_of(const std::vector<SpaceCorner>& corners) {
    const Seen seen = between_corners(corners, {0.5, 0.5, 0.5});
    return {.front = {.x_px = seen[0], .y_px = seen[1]},
            .side = {.x_px = seen[2], .y_px = seen[3]}};
}

NearestWall nearest_wall(const FlightBox& walls, const BoxPoint& at) {
    const std::array<NearestWall, 6> all{{{"right wall", at.right_m - walls.min.right_m},
                                          {"left wall", walls.max.right_m - at.right_m},
                                          {"front", walls.max.forward_m - at.forward_m},
                                          {"back wall", at.forward_m - walls.min.forward_m},
                                          {"floor", at.up_m - walls.min.up_m},
                                          {"ceiling", walls.max.up_m - at.up_m}}};
    return *std::ranges::min_element(all, {}, &NearestWall::distance_m);
}

std::string corners_to_text(const std::vector<SpaceCorner>& corners) {
    std::string text;
    for (const SpaceCorner& corner : corners)
        text += std::format("corner {} {} {} {}\n", corner.front.x_px, corner.front.y_px,
                            corner.side.x_px, corner.side.y_px);
    return text;
}

std::optional<std::vector<SpaceCorner>> corners_from_text(const std::string& text) {
    std::vector<SpaceCorner> corners;
    std::istringstream in(text);
    std::string name;
    SpaceCorner corner;
    while (in >> name) {
        if (name != "corner" ||
            !(in >> corner.front.x_px >> corner.front.y_px >> corner.side.x_px >> corner.side.y_px))
            return std::nullopt;
        corners.push_back(corner);
    }
    if (!is_space(corners)) return std::nullopt;
    return corners;
}

}  // namespace lpd
