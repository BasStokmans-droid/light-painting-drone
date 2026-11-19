#include "lpd/position_fusion.hpp"

#include <cmath>

namespace lpd {

namespace {
double distance(const PixelOffset& a, const PixelOffset& b) {
    return std::hypot(a.x_px - b.x_px, a.y_px - b.y_px);
}
}  // namespace

std::optional<PixelOffset> PositionFusion::closest(const std::vector<PixelOffset>& candidates,
                                                   const PixelOffset& near, double max_px) {
    std::optional<PixelOffset> best;
    for (const PixelOffset& candidate : candidates) {
        if (distance(candidate, near) > max_px) continue;
        if (!best || distance(candidate, near) < distance(*best, near)) best = candidate;
    }
    return best;
}

std::optional<PixelOffset> PositionFusion::led_offset() const {
    if (both_seen_ < params_.frames_to_trust) return std::nullopt;
    return offset_;
}

std::optional<FusedPosition> PositionFusion::update(
    const std::optional<PixelOffset>& led, const std::vector<PixelOffset>& drone_candidates) {
    if (led) {
        // Learn the offset from the drone candidate next to the LED, if there is one.
        if (const auto drone = closest(drone_candidates, *led, params_.max_led_gap_px)) {
            const PixelOffset measured{led->x_px - drone->x_px, led->y_px - drone->y_px};
            if (both_seen_ == 0) {
                offset_ = measured;
            } else {
                offset_.x_px += (measured.x_px - offset_.x_px) * params_.learn_rate;
                offset_.y_px += (measured.y_px - offset_.y_px) * params_.learn_rate;
            }
            ++both_seen_;
        }
        last_ = led;
        standing_in_ = 0;
        return FusedPosition{*led, PositionSource::kLed};
    }

    // No LED: the drone stands in, but only with a trusted offset and close to where we last were,
    // so another moving thing (a hand, a curtain) can't take over.
    // Only for a while: without the LED to correct it, following the nearest moving thing frame
    // after frame can wander off. Then it's lost, which means hover, until the LED is back.
    const auto offset = led_offset();
    if (!offset || !last_ || standing_in_ >= params_.max_stand_in_frames) return std::nullopt;
    const PixelOffset expected_centre{last_->x_px - offset->x_px, last_->y_px - offset->y_px};
    const auto drone = closest(drone_candidates, expected_centre, params_.max_jump_px);
    if (!drone) return std::nullopt;
    last_ = PixelOffset{drone->x_px + offset->x_px, drone->y_px + offset->y_px};
    ++standing_in_;
    return FusedPosition{*last_, PositionSource::kDrone};
}

}  // namespace lpd
