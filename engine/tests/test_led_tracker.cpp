#include <gtest/gtest.h>

#include <opencv2/imgproc.hpp>

#include "lpd/led_tracker.hpp"

namespace {

const cv::Scalar kWhite{255, 255, 255};

cv::Mat dark_frame() { return cv::Mat(720, 1280, CV_8UC3, cv::Scalar{15, 15, 15}); }

}  // namespace

TEST(FindLed, DarkFrameHasNoLed) { EXPECT_FALSE(lpd::find_led(dark_frame()).has_value()); }

TEST(FindLed, EmptyFrameHasNoLed) { EXPECT_FALSE(lpd::find_led(cv::Mat{}).has_value()); }

TEST(FindLed, FindsTheCentreOfOneLight) {
    cv::Mat frame = dark_frame();
    cv::circle(frame, {400, 300}, 10, kWhite, cv::FILLED);
    const auto led = lpd::find_led(frame);
    ASSERT_TRUE(led.has_value());
    EXPECT_NEAR(led->x_px, 400.0, 0.5);
    EXPECT_NEAR(led->y_px, 300.0, 0.5);
}

TEST(FindLed, PureRedLightIsFound) {
    cv::Mat frame = dark_frame();
    cv::circle(frame, {800, 200}, 10, cv::Scalar{0, 0, 255}, cv::FILLED);
    EXPECT_TRUE(lpd::find_led(frame).has_value());
}

TEST(FindLed, SeparateLedsOfTheStripCountAsOneLight) {
    cv::Mat frame = dark_frame();
    for (int i = 0; i < 8; ++i) cv::circle(frame, {500 + i * 20, 400}, 4, kWhite, cv::FILLED);
    const auto led = lpd::find_led(frame);
    ASSERT_TRUE(led.has_value());
    EXPECT_NEAR(led->x_px, 570.0, 0.5);
    EXPECT_NEAR(led->y_px, 400.0, 0.5);
}

TEST(FindLed, SingleHotPixelIsIgnored) {
    cv::Mat frame = dark_frame();
    frame.at<cv::Vec3b>(100, 100) = {255, 255, 255};
    EXPECT_FALSE(lpd::find_led(frame).has_value());
}

TEST(FindLed, BrightestOfTwoLightsWins) {
    cv::Mat frame = dark_frame();
    cv::circle(frame, {200, 200}, 5, kWhite, cv::FILLED);
    cv::circle(frame, {900, 500}, 15, kWhite, cv::FILLED);
    const auto led = lpd::find_led(frame);
    ASSERT_TRUE(led.has_value());
    EXPECT_NEAR(led->x_px, 900.0, 0.5);
}

TEST(FindLed, HugeBrightAreaIsNotAnLed) {
    cv::Mat frame = dark_frame();
    cv::rectangle(frame, cv::Rect{100, 100, 500, 500}, kWhite, cv::FILLED);
    EXPECT_FALSE(lpd::find_led(frame).has_value());
}
