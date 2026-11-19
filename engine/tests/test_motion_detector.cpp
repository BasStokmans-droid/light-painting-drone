#include <gtest/gtest.h>

#include <opencv2/imgproc.hpp>

#include "lpd/motion_detector.hpp"

namespace {

// A dim, grey, empty room.
cv::Mat empty_room() { return cv::Mat(480, 640, CV_8UC3, cv::Scalar(60, 60, 60)); }

// The room with a dark drone-sized shape in it, centred at (x, y).
cv::Mat with_drone(int x, int y) {
    cv::Mat frame = empty_room();
    cv::rectangle(frame, {x - 30, y - 15}, {x + 30, y + 15}, cv::Scalar(20, 20, 20), cv::FILLED);
    return frame;
}

lpd::MotionDetector learned_detector() {
    lpd::MotionDetector detector;
    detector.start_learning();
    while (detector.learning()) detector.find(empty_room());
    return detector;
}

}  // namespace

TEST(MotionDetector, FindsNothingBeforeItHasLearnedTheRoom) {
    lpd::MotionDetector detector;
    EXPECT_TRUE(detector.find(with_drone(300, 200)).empty());
}

TEST(MotionDetector, FindsNothingInTheEmptyRoom) {
    auto detector = learned_detector();
    EXPECT_TRUE(detector.ready());
    EXPECT_TRUE(detector.find(empty_room()).empty());
}

TEST(MotionDetector, FindsTheDroneWhereItIs) {
    auto detector = learned_detector();
    const auto found = detector.find(with_drone(300, 200));
    ASSERT_EQ(found.size(), 1u);
    EXPECT_NEAR(found[0].x_px, 300.0, 1.0);
    EXPECT_NEAR(found[0].y_px, 200.0, 1.0);
}

TEST(MotionDetector, IgnoresSpecksOfNoise) {
    auto detector = learned_detector();
    cv::Mat frame = empty_room();
    cv::rectangle(frame, {100, 100}, {102, 102}, cv::Scalar(200, 200, 200), cv::FILLED);
    EXPECT_TRUE(detector.find(frame).empty());
}

TEST(MotionDetector, IgnoresTheWholeRoomGettingABitBrighter) {
    auto detector = learned_detector();
    EXPECT_TRUE(detector.find(cv::Mat(480, 640, CV_8UC3, cv::Scalar(75, 75, 75))).empty());
}

TEST(MotionDetector, IgnoresThePatchTheLedLightsUp) {
    auto detector = learned_detector();
    cv::Mat frame = empty_room();
    cv::circle(frame, {320, 400}, 60, cv::Scalar(140, 140, 140), cv::FILLED);  // lit floor
    EXPECT_TRUE(detector.find(frame).empty());
}

TEST(MotionDetector, ListsTheBiggestThingFirst) {
    auto detector = learned_detector();
    cv::Mat frame = with_drone(300, 200);
    cv::rectangle(frame, {500, 400}, {515, 415}, cv::Scalar(20, 20, 20), cv::FILLED);
    const auto found = detector.find(frame);
    ASSERT_EQ(found.size(), 2u);
    EXPECT_NEAR(found[0].x_px, 300.0, 1.0);
}
