#include "lpd/led_tracker.hpp"

#include <algorithm>
#include <cstdint>
#include <opencv2/imgproc.hpp>
#include <vector>

namespace lpd {

namespace {

// Each pixel's strongest channel. Ordinary greyscale would make a pure red or blue LED look dim.
cv::Mat strongest_channel(const cv::Mat& bgr_frame) {
    std::vector<cv::Mat> channels;
    cv::split(bgr_frame, channels);
    cv::Mat result = channels[0];
    for (std::size_t i = 1; i < channels.size(); ++i) cv::max(result, channels[i], result);
    return result;
}

struct Candidate {
    double sum_x = 0.0;
    double sum_y = 0.0;
    double total_brightness = 0.0;
    int area_px = 0;
};

}  // namespace

std::vector<LedDetection> find_led_candidates(const cv::Mat& bgr_frame,
                                              const TrackerConfig& config) {
    if (bgr_frame.empty() || bgr_frame.type() != CV_8UC3) return {};

    const cv::Mat brightness = strongest_channel(bgr_frame);
    cv::Mat bright;
    cv::threshold(brightness, bright, config.brightness_threshold - 1, 255, cv::THRESH_BINARY);

    // Grow the bright areas so the strip's separate LEDs join into one region.
    const int diameter = 2 * config.merge_radius_px + 1;
    const cv::Mat kernel = cv::getStructuringElement(cv::MORPH_ELLIPSE, {diameter, diameter});
    cv::Mat merged;
    cv::dilate(bright, merged, kernel);

    cv::Mat labels;
    const int label_count = cv::connectedComponents(merged, labels, 8, CV_32S);
    if (label_count <= 1) return {};  // label 0 is the background

    // Only the originally bright pixels count; the growing step was just for grouping.
    std::vector<Candidate> candidates(static_cast<std::size_t>(label_count));
    for (int y = 0; y < bright.rows; ++y) {
        const auto* bright_row = bright.ptr<std::uint8_t>(y);
        const auto* brightness_row = brightness.ptr<std::uint8_t>(y);
        const auto* label_row = labels.ptr<std::int32_t>(y);
        for (int x = 0; x < bright.cols; ++x) {
            if (bright_row[x] == 0) continue;
            auto& candidate = candidates[static_cast<std::size_t>(label_row[x])];
            const double weight = brightness_row[x];
            candidate.sum_x += weight * x;
            candidate.sum_y += weight * y;
            candidate.total_brightness += weight;
            ++candidate.area_px;
        }
    }

    std::vector<const Candidate*> passed;
    for (std::size_t i = 1; i < candidates.size(); ++i) {
        const Candidate& candidate = candidates[i];
        if (candidate.area_px < config.min_area_px || candidate.area_px > config.max_area_px)
            continue;
        passed.push_back(&candidate);
    }
    std::sort(passed.begin(), passed.end(), [](const Candidate* a, const Candidate* b) {
        return a->total_brightness > b->total_brightness;
    });
    std::vector<LedDetection> found;
    for (const Candidate* candidate : passed) {
        found.push_back({candidate->sum_x / candidate->total_brightness,
                         candidate->sum_y / candidate->total_brightness, candidate->area_px});
    }
    return found;
}

std::optional<LedDetection> find_led(const cv::Mat& bgr_frame, const TrackerConfig& config) {
    const auto candidates = find_led_candidates(bgr_frame, config);
    if (candidates.empty()) return std::nullopt;
    return candidates.front();
}

}  // namespace lpd
