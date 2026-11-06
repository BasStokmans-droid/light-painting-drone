#pragma once

#include <string>
#include <vector>

#include "lpd/show.hpp"
#include "lpd/vec3.hpp"

namespace lpd {

// What the drone and the room allow.
struct Limits {
    double max_speed_mps = 1.0;
    Vec3 area_min_m;  // lowest corner of the flying area
    Vec3 area_max_m;  // highest corner of the flying area
};

// Checks a show before it flies. Returns one readable line per problem; empty means "can be flown".
std::vector<std::string> check_show(const Show& show, const Limits& limits);

}  // namespace lpd
