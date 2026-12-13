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
    // Without the lights that stay on: they can not be the marker, and one right next to it would
    // hide its blinks.
    const auto pixel = [&](int x, int y) {
        const auto i = static_cast<std::size_t>(y) * kWidth + static_cast<std::size_t>(x);
        return std::max(0, static_cast<int>(frame[i]) - std::min(steady_[i], darkest_[i]));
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

void MarkerTracker::start_following(double x, double y, double time_s) {
    lock_start_s_ = last_seen_s_ = time_s;
    seen_x_ = state_.x = x;
    seen_y_ = state_.y = y;
    vx_ = vy_ = 0.0;
    on_contrast_ = 0.0;
    blink_start_s_ = pending_start_s_ = -1.0;  // its timing is learned again from the next blink
    in_blink_ = blink_went_dark_ = false;
    confirmed_blinks_ = missed_blinks_ = 0;
    state_.confirmed = false;
    state_.status = MarkerStatus::dark;  // until a picture shows it
}

void MarkerTracker::drop(double time_s, bool not_blinking) {
    state_.status = MarkerStatus::searching;
    state_.confirmed = false;
    ++state_.losses;
    if (not_blinking) {  // a lamp: the finder skips this place for a while
        ++state_.rejected;
        avoid_.push_back({seen_x_, seen_y_, time_s + kAvoidS});
    }
}

// The finder, skipping the places of rejected lamps.
BeaconSpot MarkerTracker::find(double time_s) {
    last_search_s_ = time_s;
    std::erase_if(avoid_, [&](const Avoid& a) { return a.until_s < time_s; });
    std::vector<BeaconFinder::Point> skip;
    for (const Avoid& a : avoid_) skip.push_back({a.x, a.y});
    return finder_.find(skip);
}

void MarkerTracker::add_frame(const std::vector<unsigned char>& frame, double time_s) {
    finder_.add_frame(frame, time_s);
    debug_ = Debug{};

    // The darkest every pixel has been in the last 3 to 6 seconds. The marker goes dark 4 times a
    // second, so what is left is the light that stays on.
    if (time_s - steady_start_s_ > kSteadyS) {
        steady_ = darkest_;
        darkest_ = frame;
        steady_start_s_ = time_s;
    }
    std::ranges::transform(darkest_, frame, darkest_.begin(),
                           [](unsigned char a, unsigned char b) { return std::min(a, b); });

    // 1. Find: while not following anything, let the finder search ten times a second.
    if (state_.status == MarkerStatus::searching) {
        if (time_s - last_search_s_ < kSearchEveryS) return;
        const BeaconSpot spot = find(time_s);
        if (!spot.found) return;
        start_following(spot.x, spot.y, time_s);
    } else if (time_s - last_search_s_ >= kRecheckS) {
        // Following, but does something blink higher up? Then this is its light on the floor.
        const BeaconSpot spot = find(time_s);
        if (spot.found && spot.y < state_.y - kAboveFloor) start_following(spot.x, spot.y, time_s);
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
    debug_.radius = radius;

    // Is one of its blinks due now? (Starting a little early: the timing is known to about 15 ms.)
    const bool expected_dark =
        blink_start_s_ >= 0.0 && std::fmod(time_s - blink_start_s_ + kBlinkEarlyS, kBlinkPeriodS) <
                                     kBlinkDarkS + kBlinkEarlyS;
    debug_.expected_dark = expected_dark;

    if (expected_dark) {
        // A blink is due. The position isn't moved now, so nothing else can take over, but we do
        // look whether the spot really went dark: a lamp wouldn't.
        Look check;
        const double bright_enough = std::max<double>(kMinContrast, 0.5 * on_contrast_);
        const bool still_bright =
            look(frame, px, py, kNearRadius, check) && check.contrast >= bright_enough;
        if (!still_bright) blink_went_dark_ = true;
        in_blink_ = true;
        debug_.look_contrast = check.contrast;
        state_.x = px;
        state_.y = py;
        state_.contrast = 0.0;
        state_.status = MarkerStatus::dark;
    } else {
        if (in_blink_) {
            // A blink has just ended: did it go dark, as the marker does?
            if (blink_went_dark_) {
                ++confirmed_blinks_;
                missed_blinks_ = 0;
            } else {
                ++missed_blinks_;
            }
            in_blink_ = blink_went_dark_ = false;
        }

        // First look close to the prediction. Nothing there, and gone for less than a blink lasts?
        // Then it is most likely a blink we didn't know the timing of yet: don't go looking
        // further, or the nearest other bright spot would be taken for it. Only when it has been
        // gone longer than that is the bigger circle searched (it may have moved while unseen).
        Look found;
        const double near_radius = kNearRadius + 0.25 * speed * unseen_s;
        bool seen = look(frame, px, py, near_radius, found) && found.contrast >= kMinContrast;
        // A confirmed marker never jumps to another spot: a faint one can be missing from a few
        // pictures, and the nearest speck was then taken for it. If it stays away it is lost, and
        // the finder only takes what blinks.
        if (!seen && !state_.confirmed && unseen_s > kBlinkDarkS + 0.02) {
            seen = look(frame, px, py, radius, found) && found.contrast >= kMinContrast;
            // Found again, but away from where it should be: it may be something else (a lamp
            // nearby). It has to prove it blinks again before it counts.
            if (seen) confirmed_blinks_ = 0;
        }
        debug_.look_contrast = seen ? found.contrast : 0.0;
        if (!seen && was_seen) {
            // Gone dark when no blink was due. It went dark between the last picture that showed
            // it and this one: the middle of the two is the best guess of when.
            const double start = 0.5 * (last_seen_s_ + time_s);
            if (blink_start_s_ < 0.0) {
                blink_start_s_ = start;  // the first blink: now we know its timing
            } else {
                // Timing known, yet dark at another moment: hidden, blurred, or the timing is off.
                // Only move the timing when two such moments in a row are whole blinks apart.
                if (pending_start_s_ >= 0.0) {
                    const double apart = std::fmod(start - pending_start_s_, kBlinkPeriodS);
                    if (std::min(apart, kBlinkPeriodS - apart) < 0.03) {
                        blink_start_s_ = start;
                        missed_blinks_ = 0;
                    }
                }
                pending_start_s_ = start;
            }
        }
        if (seen) {
            const double since = time_s - last_seen_s_;
            if (since > 0.0 && since < kMaxDarkS) {
                // Its speed, smoothed over time and not per picture: two pictures can arrive almost
                // together, and then a pixel of noise looks like hundreds of pixels a second. On
                // 2026-12-13 that put the marker outside the picture after a blink.
                vx_ += (found.x - seen_x_ - vx_ * since) / (since + kSmoothS);
                vy_ += (found.y - seen_y_ - vy_ * since) / (since + kSmoothS);
            }
            on_contrast_ =
                on_contrast_ == 0.0 ? found.contrast : 0.9 * on_contrast_ + 0.1 * found.contrast;
            seen_x_ = state_.x = found.x;
            seen_y_ = state_.y = found.y;
            state_.contrast = found.contrast;
            last_seen_s_ = time_s;
            state_.status = MarkerStatus::seen;
        } else {
            state_.x = px;
            state_.y = py;
            state_.contrast = 0.0;
            state_.status = MarkerStatus::dark;
        }
    }
    if (confirmed_blinks_ >= kBlinksToConfirm) state_.confirmed = true;

    // Lost: not seen for too long. Rejected: never dark at all, or bright through several blinks.
    // A confirmed marker gets more blinks: it has shown it is the marker, and a blink can be
    // missed for other reasons (a lost picture, other infrared light next to it).
    const int max_missed = state_.confirmed ? kMaxMissedBlinksConfirmed : kMaxMissedBlinks;
    if (time_s - last_seen_s_ > kMaxDarkS) {
        drop(time_s, false);
    } else if ((blink_start_s_ < 0.0 && time_s - lock_start_s_ > kMaxNoBlinkS) ||
               missed_blinks_ >= max_missed) {
        drop(time_s, true);
    }
    state_.locked_s = state_.status == MarkerStatus::searching ? 0.0 : time_s - lock_start_s_;
}

}  // namespace rift
