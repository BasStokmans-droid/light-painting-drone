#include "lpd/motion_detector.hpp"

#include <algorithm>
#include <opencv2/imgproc.hpp>
#include <utility>

namespace lpd {

cv::Mat MotionDetector::room() const {
    cv::Mat room;
    if (!background_.empty()) background_.convertTo(room, CV_8U);
    return room;
}

void MotionDetector::start_learning() {
    learning_ = true;
    learned_frames_ = 0;
}

std::vector<PixelOffset> MotionDetector::find(const cv::Mat& bgr_frame) {
    cv::Mat gray;
    cv::cvtColor(bgr_frame, gray, cv::COLOR_BGR2GRAY);
    cv::GaussianBlur(gray, gray, {5, 5}, 0);  // camera noise is not movement

    if (learning_) {
        if (learned_frames_ == 0 || background_.size() != gray.size()) {
            gray.convertTo(background_, CV_32F);
            learned_frames_ = 0;
        } else {
            // A running average: frame n counts for 1/n, so all learned frames count equally.
            cv::accumulateWeighted(gray, background_, 1.0 / (learned_frames_ + 1));
        }
        if (++learned_frames_ >= params_.frames_to_learn) learning_ = false;
        return {};
    }
    if (!ready() || background_.size() != gray.size()) return {};

    cv::Mat difference;
    cv::subtract(room(), gray, difference);  // only darker than the room; brighter becomes 0
    cv::Mat changed;
    cv::threshold(difference, changed, params_.difference_threshold, 255, cv::THRESH_BINARY);
    const cv::Mat round = cv::getStructuringElement(
        cv::MORPH_ELLIPSE, {params_.merge_radius_px, params_.merge_radius_px});
    cv::dilate(changed, changed, round);

    cv::Mat labels, stats, centroids;
    const int count = cv::connectedComponentsWithStats(changed, labels, stats, centroids);
    std::vector<std::pair<int, PixelOffset>> found;  // area, centre
    for (int i = 1; i < count; ++i) {                // 0 is everything that did not change
        const int area = stats.at<int>(i, cv::CC_STAT_AREA);
        if (area < params_.min_area_px || area > params_.max_area_px) continue;
        found.push_back({area, {centroids.at<double>(i, 0), centroids.at<double>(i, 1)}});
    }
    std::sort(found.begin(), found.end(),
              [](const auto& a, const auto& b) { return a.first > b.first; });
    std::vector<PixelOffset> centres;
    for (const auto& [area, centre] : found) centres.push_back(centre);
    return centres;
}

}  // namespace lpd
