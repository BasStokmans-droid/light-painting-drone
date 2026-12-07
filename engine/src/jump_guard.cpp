#include "lpd/jump_guard.hpp"

#include <algorithm>
#include <cmath>

namespace lpd {

bool JumpGuard::plausible(double now_s, double x_px, double y_px) const {
    if (!last_) return true;
    const double allowed_px = std::min(
        params_.max_jump_px + params_.drift_px_s * (now_s - last_->time_s), params_.max_allowed_px);
    return std::hypot(x_px - last_->x_px, y_px - last_->y_px) <= allowed_px;
}

}  // namespace lpd
