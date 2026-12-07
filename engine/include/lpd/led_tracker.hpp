#pragma once

#include <opencv2/core.hpp>
#include <optional>
#include <vector>

namespace lpd {

struct TrackerConfig {
    int brightness_threshold = 180;  // 0-255: a pixel counts as LED light from this level up
    int min_area_px = 6;             // smaller spots are sensor noise
    int max_area_px = 60000;         // larger areas are a lamp or a window, not the LED
    int merge_radius_px = 25;  // the strip's separate LEDs closer than this count as one light
};

struct LedDetection {
    double x_px = 0.0;  // brightness-weighted centre of the light, in image pixels
    double y_px = 0.0;
    int area_px = 0;  // number of bright pixels
};

// Every bright spot in one BGR camera frame that passes the size checks, brightest first. In a dim
// room there can be more than one: the LED, its reflection on the floor, a lamp.
std::vector<LedDetection> find_led_candidates(const cv::Mat& bgr_frame,
                                              const TrackerConfig& config = {});

// Finds the LED light in one BGR camera frame: the brightest candidate. Returns nothing if no light
// passes the checks. Pure image processing with no camera involved, so it can be tested on
// generated images.
std::optional<LedDetection> find_led(const cv::Mat& bgr_frame, const TrackerConfig& config = {});

}  // namespace lpd
