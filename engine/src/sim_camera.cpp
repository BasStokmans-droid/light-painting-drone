#include "lpd/sim_camera.hpp"

#include <cmath>

namespace lpd {

namespace {
double dot(const Vec3& a, const Vec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
}  // namespace

std::optional<PixelPoint> project(const SimCamera& camera, const Vec3& point_m) {
    const Vec3 seen = point_m - camera.position_m;
    const double depth_m = dot(seen, camera.look);
    if (depth_m <= 0.0) return std::nullopt;
    const double right = dot(seen, camera.image_right) / depth_m;
    const double down = dot(seen, camera.image_down) / depth_m;
    // Through the lens a point at distance r from the middle lands at b, where b (1 + bend b^2) =
    // r.
    const double r = std::hypot(right, down);
    double b = r;
    for (int i = 0; i < 20; ++i)
        b -= (b * (1.0 + camera.bend * b * b) - r) / (1.0 + 3.0 * camera.bend * b * b);
    const double squeeze = r > 0.0 ? b / r : 1.0;
    return PixelPoint{camera.fx_px * right * squeeze, camera.fy_px * down * squeeze};
}

}  // namespace lpd
