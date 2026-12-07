#pragma once

#include <opencv2/core.hpp>
#include <vector>

#include "lpd/home_point.hpp"

namespace lpd {

struct MotionParams {
    int difference_threshold = 25;  // 0-255: how much brighter or darker than the empty room counts
    int min_area_px = 150;          // smaller spots are noise
    int max_area_px = 100000;       // bigger means the room's light changed, not that a drone came
    int merge_radius_px = 9;        // the drone's arms, body and propellers count as one thing
    int frames_to_learn = 30;       // about 1 s: the average of these is the empty room
};

// Finds the drone as "what is different from the empty room", so it works without the LED, as long
// as there is some light. First it learns the room: an average of a second of frames, taken with
// the drone out of the picture. Then that background stays fixed. Learning it all the time would
// slowly make a hovering drone part of the room, and it would disappear.
class MotionDetector {
  public:
    explicit MotionDetector(const MotionParams& params = {}) : params_(params) {}

    // The next frames become the empty room. Keep the drone out of the picture meanwhile.
    void start_learning();
    bool learning() const { return learning_; }
    bool ready() const { return !learning_ && learned_frames_ >= params_.frames_to_learn; }

    // The centres of everything that differs from the empty room, biggest first. Empty while it
    // is still learning, or before it has learned.
    std::vector<PixelOffset> find(const cv::Mat& bgr_frame);

  private:
    MotionParams params_;
    cv::Mat background_;  // the room's average brightness, as decimal numbers
    int learned_frames_ = 0;
    bool learning_ = false;
};

}  // namespace lpd
