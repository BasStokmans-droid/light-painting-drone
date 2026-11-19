#pragma once

#include <opencv2/core.hpp>
#include <optional>
#include <vector>

#include "lpd/home_point.hpp"
#include "lpd/led_tracker.hpp"

namespace lpd {

struct LedLockParams {
    int room_bright_level = 200;  // 0-255: already this bright in the empty room means a lamp
    double max_jump_px = 60;      // the LED moves less than this between frames
    double reacquire_px = 150;    // after a dark stretch: how far from the expected place it may be
    int frames_to_unlock = 90;    // about 3 s unseen: forget where it was, take the brightest again
    double reflection_column_px =
        60;  // a spot this close sideways, below another, is its reflection
    double reflection_reach_px = 450;  // how far below its light a floor reflection can be
};

// Decides which bright spot is the LED, frame after frame. In a dim room there are several: the
// LED itself, its reflection on the floor, a lamp. Lamps are recognised because they were already
// bright in the empty room. A reflection on the floor is always below its light, so of two spots
// roughly above each other the lower one is skipped. And once locked onto the LED, the choice can
// only move a little per frame, so a spot further away can't take over.
class LedLock {
  public:
    explicit LedLock(const LedLockParams& params = {}) : params_(params) {}

    // Every frame: the bright spots (brightest first), the empty room in grey if it was learned,
    // and where the LED is expected after a dark stretch (the drone or the guess), if known.
    std::optional<LedDetection> pick(const std::vector<LedDetection>& candidates,
                                     const cv::Mat& room,
                                     const std::optional<PixelOffset>& expected);

  private:
    LedLockParams params_;
    std::optional<PixelOffset> last_;  // where the LED was last seen
    int unseen_frames_ = 0;
};

}  // namespace lpd
