#include "lpd/jump_guard.hpp"

#include <cmath>

namespace lpd {

bool JumpGuard::accept(double now_s, double x_px, double y_px) {
    if (last_) {
        const double allowed_px =
            params_.max_jump_px + params_.drift_px_s * (now_s - last_->time_s);
        if (std::hypot(x_px - last_->x_px, y_px - last_->y_px) > allowed_px) return false;
    }
    last_ = Trusted{now_s, x_px, y_px};
    return true;
}

}  // namespace lpd
