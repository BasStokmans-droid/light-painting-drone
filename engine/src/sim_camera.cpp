#include "lpd/sim_camera.hpp"

namespace lpd {

namespace {
double dot(const Vec3& a, const Vec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
}  // namespace

std::optional<PixelPoint> project(const SimCamera& camera, const Vec3& point_m) {
    const Vec3 seen = point_m - camera.position_m;
    const double depth_m = dot(seen, camera.look);
    if (depth_m <= 0.0) return std::nullopt;
    return PixelPoint{camera.fx_px * dot(seen, camera.image_right) / depth_m,
                      camera.fy_px * dot(seen, camera.image_down) / depth_m};
}

}  // namespace lpd
