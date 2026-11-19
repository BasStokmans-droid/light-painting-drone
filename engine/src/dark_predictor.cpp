#include "lpd/dark_predictor.hpp"

namespace lpd {

// The command the drone is acting on now: the newest one sent at least one delay ago.
PixelVelocity DarkPredictor::arrived_command(double now_s) const {
    PixelVelocity arrived;
    for (const SentCommand& sent : sent_) {
        if (sent.time_s > now_s - params_.delay_s) break;
        arrived = sent.command;
    }
    return arrived;
}

void DarkPredictor::update(double now_s, const std::optional<PixelOffset>& seen,
                           const PixelVelocity& command) {
    const double dt = last_time_s_ ? now_s - *last_time_s_ : 0.0;
    last_time_s_ = now_s;
    sent_.push_back({now_s, command});
    // Keep only what can still arrive, plus the one the drone is acting on now.
    while (sent_.size() > 1 && sent_[1].time_s <= now_s - params_.delay_s) sent_.pop_front();

    // Predict: the speed closes part of the gap to the arrived command (inertia, like SimDrone).
    const PixelVelocity arrived = arrived_command(now_s);
    const double follow = dt / (params_.response_time_s + dt);
    velocity_.x_px_s += (arrived.x_px_s - velocity_.x_px_s) * follow;
    velocity_.y_px_s += (arrived.y_px_s - velocity_.y_px_s) * follow;

    if (seen) {
        // Correct: nudge the speed toward what the camera measured since the last frame.
        if (position_ && !guessing_ && dt > 0.0) {
            const double trust = dt / (params_.smoothing_s + dt);
            velocity_.x_px_s += ((seen->x_px - position_->x_px) / dt - velocity_.x_px_s) * trust;
            velocity_.y_px_s += ((seen->y_px - position_->y_px) / dt - velocity_.y_px_s) * trust;
        }
        position_ = seen;
        guessing_ = false;
        return;
    }
    if (!position_) return;  // never seen: nothing to guess from
    position_->x_px += velocity_.x_px_s * dt;
    position_->y_px += velocity_.y_px_s * dt;
    guessing_ = true;
}

}  // namespace lpd
