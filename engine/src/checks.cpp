#include "lpd/checks.hpp"

#include <cstddef>
#include <format>

namespace lpd {
namespace {

bool inside(const Vec3& p, const Vec3& lo, const Vec3& hi) {
    return p.x >= lo.x && p.x <= hi.x && p.y >= lo.y && p.y <= hi.y && p.z >= lo.z && p.z <= hi.z;
}

}  // namespace

std::vector<std::string> check_show(const Show& show, const Limits& limits) {
    std::vector<std::string> problems;
    const auto& wps = show.waypoints;
    if (wps.size() < 2) {
        problems.push_back("a show needs at least 2 waypoints");
        return problems;
    }

    for (std::size_t i = 0; i < wps.size(); ++i) {
        if (!inside(wps[i].position_m, limits.area_min_m, limits.area_max_m)) {
            problems.push_back(std::format("waypoint {} is outside the flying area", i));
        }
        if (i == 0) {
            continue;
        }

        const double step_s = wps[i].time_s - wps[i - 1].time_s;
        if (step_s <= 0.0) {
            problems.push_back(std::format("waypoint {}: time does not move forward", i));
            continue;
        }
        const double speed_mps = length(wps[i].position_m - wps[i - 1].position_m) / step_s;
        if (speed_mps > limits.max_speed_mps) {
            problems.push_back(
                std::format("waypoint {}: {:.2f} m/s is faster than the limit of {:.2f} m/s", i,
                            speed_mps, limits.max_speed_mps));
        }
    }
    return problems;
}

}  // namespace lpd
