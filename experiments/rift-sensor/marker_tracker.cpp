#include "marker_tracker.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace rift {

bool MarkerTracker::look(const std::vector<unsigned char>& frame, double cx, double cy,
                         double radius, Look& found) const {
    const int left = std::max(0, static_cast<int>(cx - radius));
    const int right = std::min(kWidth - 1, static_cast<int>(cx + radius));
    const int top = std::max(0, static_cast<int>(cy - radius));
    const int bottom = std::min(kHeight - 1, static_cast<int>(cy + radius));
    if (left > right || top > bottom) return false;
    const auto pixel = [&](int x, int y) {
        return static_cast<int>(
            frame[static_cast<std::size_t>(y) * kWidth + static_cast<std::size_t>(x)]);
    };

    // The surroundings: the middle value (median) of the circle's pixels. A few bright pixels of
    // the marker hardly move it, unlike an average.
    std::array<int, 256> count{};
    int total = 0;
    for (int y = top; y <= bottom; ++y) {
        for (int x = left; x <= right; ++x) {
            if ((x - cx) * (x - cx) + (y - cy) * (y - cy) > radius * radius) continue;
            ++count[static_cast<std::size_t>(pixel(x, y))];
            ++total;
        }
    }
    if (total == 0) return false;
    int background = 0;
    for (int seen = 0; background < 255; ++background) {
        seen += count[static_cast<std::size_t>(background)];
        if (2 * seen >= total) break;
    }

    // Bright enough to be the marker: at least kMinContrast above the surroundings, and once we
    // know how bright it usually is, at least half that. Much brighter pixels (a lamp at the edge
    // of the circle) are skipped.
    const int bright_enough =
        background + std::max(static_cast<int>(kMinContrast), static_cast<int>(0.5 * on_contrast_));
    const int too_bright =
        on_contrast_ > 0.0 ? background + static_cast<int>(2.5 * on_contrast_) + 20 : 256;
    const auto fits = [&](int v) { return v >= bright_enough && v < too_bright; };

    // Of those, the pixel nearest to where the marker should be: when another bright spot is in
    // the circle too, the one closest to the prediction is the marker, even if the other is
    // brighter.
    double nearest = -1.0;
    int near_x = 0;
    int near_y = 0;
    for (int y = top; y <= bottom; ++y) {
        for (int x = left; x <= right; ++x) {
            const double d = (x - cx) * (x - cx) + (y - cy) * (y - cy);
            if (d > radius * radius || !fits(pixel(x, y))) continue;
            if (nearest < 0.0 || d < nearest) {
                nearest = d;
                near_x = x;
                near_y = y;
            }
        }
    }
    if (nearest < 0.0) return false;

    // The spot around that pixel: its brightest pixel, and its centre (the middle of its pixels
    // that are at least halfway up to the brightest, each counted by how much brighter it is).
    constexpr int kSpot = 20;  // pixels around the nearest one that can belong to the spot
    const int spot_left = std::max(0, near_x - kSpot);
    const int spot_right = std::min(kWidth - 1, near_x + kSpot);
    const int spot_top = std::max(0, near_y - kSpot);
    const int spot_bottom = std::min(kHeight - 1, near_y + kSpot);
    int best = 0;
    for (int y = spot_top; y <= spot_bottom; ++y)
        for (int x = spot_left; x <= spot_right; ++x)
            if (pixel(x, y) < too_bright) best = std::max(best, pixel(x, y));
    const int half = background + (best - background) / 2;
    double sum = 0.0;
    double sum_x = 0.0;
    double sum_y = 0.0;
    for (int y = spot_top; y <= spot_bottom; ++y) {
        for (int x = spot_left; x <= spot_right; ++x) {
            const int v = pixel(x, y);
            if (v < half || v >= too_bright) continue;
            const double w = v - background;
            sum += w;
            sum_x += w * x;
            sum_y += w * y;
        }
    }
    found.contrast = best - background;
    found.x = sum > 0.0 ? sum_x / sum : near_x;
    found.y = sum > 0.0 ? sum_y / sum : near_y;
    return true;
}

void MarkerTracker::add_frame(const std::vector<unsigned char>& frame, double time_s) {
    finder_.add_frame(frame, time_s);

    // 1. Find: while not following anything, let the finder search ten times a second.
    if (state_.status == MarkerStatus::searching) {
        if (time_s - last_search_s_ < kSearchEveryS) return;
        last_search_s_ = time_s;
        const BeaconSpot spot = finder_.find();
        if (!spot.found) return;
        lock_start_s_ = last_seen_s_ = last_blink_s_ = time_s;
        seen_x_ = state_.x = spot.x;
        seen_y_ = state_.y = spot.y;
        vx_ = vy_ = 0.0;
        on_contrast_ = 0.0;
        blink_start_s_ = -1.0;  // its blink timing is learned again from the next blink
        state_.status = MarkerStatus::dark;  // until this picture shows it
    }
    const bool was_seen = state_.status == MarkerStatus::seen;

    // 2. Follow: where should it be now? From where it was last seen, moving as it was moving.
    const double unseen_s = time_s - last_seen_s_;
    const double px = seen_x_ + vx_ * unseen_s;
    const double py = seen_y_ + vy_ * unseen_s;
    // The longer it is unseen and the faster it moved, the less sure the prediction: a bigger
    // circle. It grows even when it stood still, because it may have started moving while dark.
    const double speed = std::hypot(vx_, vy_);
    const double radius =
        std::min(kMaxRadius, kSearchRadius + (0.5 * speed + kSurpriseSpeed) * unseen_s);

    // Is this one of its dark moments? It blinks every 250 ms, so after one blink we know when the
    // next ones come. During them it isn't looked for at all: whatever else is bright in the circle
    // then gets no chance to be taken for it.
    // (A little before the expected start too, since the timing is only known to about 15 ms.)
    const bool expected_dark =
        blink_start_s_ >= 0.0 && std::fmod(time_s - blink_start_s_ + kBlinkEarlyS, kBlinkPeriodS) <
                                     kBlinkDarkS + kBlinkEarlyS;

    Look found;
    const bool seen =
        !expected_dark && look(frame, px, py, radius, found) && found.contrast >= kMinContrast;
    // Gone dark when it wasn't expected to: a blink started (or it was hidden). It started between
    // the last picture that showed it and this one: the middle of the two is the best guess.
    if (!seen && !expected_dark && was_seen) blink_start_s_ = 0.5 * (last_seen_s_ + time_s);
    if (seen) {
        const double since = time_s - last_seen_s_;
        if (since > 0.0 && since < kMaxDarkS) {
            // Its speed: how far it moved since it was last seen, smoothed a little.
            vx_ = 0.5 * vx_ + 0.5 * (found.x - seen_x_) / since;
            vy_ = 0.5 * vy_ + 0.5 * (found.y - seen_y_) / since;
        }
        on_contrast_ =
            on_contrast_ == 0.0 ? found.contrast : 0.9 * on_contrast_ + 0.1 * found.contrast;
        seen_x_ = state_.x = found.x;
        seen_y_ = state_.y = found.y;
        state_.contrast = found.contrast;
        last_seen_s_ = time_s;
        state_.status = MarkerStatus::seen;
    } else {
        last_blink_s_ = time_s;  // not visible: a dark moment
        state_.x = px;
        state_.y = py;
        state_.contrast = 0.0;
        state_.status = MarkerStatus::dark;
    }

    // Lost: not seen for too long, or seen all the time without a single blink (a lamp).
    if (time_s - last_seen_s_ > kMaxDarkS || time_s - last_blink_s_ > kMaxNoBlinkS) {
        state_.status = MarkerStatus::searching;
        ++state_.losses;
    }
    state_.locked_s = state_.status == MarkerStatus::searching ? 0.0 : time_s - lock_start_s_;
}

}  // namespace rift
