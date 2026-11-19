#include "lpd/led_lock.hpp"

#include <cmath>

namespace lpd {

namespace {

double distance(const LedDetection& led, const PixelOffset& point) {
    return std::hypot(led.x_px - point.x_px, led.y_px - point.y_px);
}

// Was this spot already bright before the drone came? Then it's a lamp, not the LED.
bool bright_in_the_room(const LedDetection& led, const cv::Mat& room, int level) {
    if (room.empty()) return false;
    const int x = static_cast<int>(led.x_px);
    const int y = static_cast<int>(led.y_px);
    if (x < 0 || y < 0 || x >= room.cols || y >= room.rows) return false;
    return room.at<unsigned char>(y, x) >= level;
}

// Is there a light above this spot, close enough sideways? Then this spot is its reflection on the
// floor (y grows downwards, so "above" is a smaller y). A lamp from the empty room doesn't count as
// that light: a ceiling lamp above the LED must not make the LED look like a reflection.
bool reflection_of_another(const LedDetection& spot, const std::vector<LedDetection>& all,
                           const cv::Mat& room, const LedLockParams& params) {
    for (const LedDetection& other : all) {
        if (bright_in_the_room(other, room, params.room_bright_level)) continue;
        const double below_px = spot.y_px - other.y_px;
        if (below_px > 10.0 && below_px < params.reflection_reach_px &&
            std::abs(spot.x_px - other.x_px) < params.reflection_column_px) {
            return true;
        }
    }
    return false;
}

}  // namespace

std::optional<LedDetection> LedLock::pick(const std::vector<LedDetection>& candidates,
                                          const cv::Mat& room,
                                          const std::optional<PixelOffset>& expected) {
    // Where to look: close to where the LED just was; after a dark stretch, near where it's
    // expected to come back; with neither, anywhere (the brightest spot wins).
    std::optional<PixelOffset> near;
    double max_px = 0.0;
    if (last_ && unseen_frames_ == 0) {
        near = last_;
        max_px = params_.max_jump_px;
    } else if (expected) {
        near = expected;
        max_px = params_.reacquire_px;
    } else if (last_ && unseen_frames_ < params_.frames_to_unlock) {
        near = last_;
        max_px = params_.reacquire_px;
    }

    std::optional<LedDetection> best;
    for (const LedDetection& candidate : candidates) {
        if (bright_in_the_room(candidate, room, params_.room_bright_level)) continue;
        if (reflection_of_another(candidate, candidates, room, params_)) continue;
        if (near && distance(candidate, *near) > max_px) continue;
        if (!best) {
            best = candidate;  // candidates come brightest first
        } else if (near && distance(candidate, *near) < distance(*best, *near)) {
            best = candidate;
        }
    }

    if (best) {
        last_ = PixelOffset{best->x_px, best->y_px};
        unseen_frames_ = 0;
    } else {
        ++unseen_frames_;
    }
    return best;
}

}  // namespace lpd
