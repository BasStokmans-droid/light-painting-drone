#include <gtest/gtest.h>

#include "lpd/led_lock.hpp"

namespace {

const lpd::LedDetection kLed{500.0, 300.0, 200};
const lpd::LedDetection kFloorReflection{510.0, 620.0, 900};  // below the LED, and bigger
const lpd::LedDetection kLamp{940.0, 30.0, 400};

// An empty room that was dark everywhere, except for a lamp in the top right corner.
cv::Mat room_with_lamp() {
    cv::Mat room(720, 1280, CV_8UC1, cv::Scalar(40));
    room(cv::Rect(900, 0, 80, 70)).setTo(255);
    return room;
}

}  // namespace

TEST(LedLock, TakesTheBrightestSpotWhenItKnowsNothingYet) {
    lpd::LedLock lock;
    const auto led = lock.pick({kLamp, {100.0, 100.0, 200}}, {}, std::nullopt);
    ASSERT_TRUE(led.has_value());
    EXPECT_DOUBLE_EQ(led->x_px, 940.0);
}

TEST(LedLock, SkipsTheReflectionBelowTheLedEvenWhenItIsBrighter) {
    // The drone on the floor: its reflection is right below the LED, and the brighter of the two.
    lpd::LedLock lock;
    const auto led = lock.pick({{675.0, 657.0, 900}, {678.0, 598.0, 300}}, {}, std::nullopt);
    ASSERT_TRUE(led.has_value());
    EXPECT_DOUBLE_EQ(led->y_px, 598.0);
}

TEST(LedLock, SkipsALampThatWasAlreadyBrightInTheEmptyRoom) {
    lpd::LedLock lock;
    const auto led = lock.pick({kLamp, kLed}, room_with_lamp(), std::nullopt);
    ASSERT_TRUE(led.has_value());
    EXPECT_DOUBLE_EQ(led->x_px, 500.0);
}

TEST(LedLock, ALampAboveTheLedDoesNotMakeTheLedLookLikeAReflection) {
    lpd::LedLock lock;
    const lpd::LedDetection led_below_lamp{930.0, 300.0, 200};
    const auto led = lock.pick({kLamp, led_below_lamp}, room_with_lamp(), std::nullopt);
    ASSERT_TRUE(led.has_value());
    EXPECT_DOUBLE_EQ(led->y_px, 300.0);
}

TEST(LedLock, StaysOnTheLedWhenTheReflectionIsBrighter) {
    lpd::LedLock lock;
    lock.pick({kLed}, {}, std::nullopt);  // locked onto the LED
    const auto led = lock.pick({kFloorReflection, {503.0, 302.0, 200}}, {}, std::nullopt);
    ASSERT_TRUE(led.has_value());
    EXPECT_DOUBLE_EQ(led->x_px, 503.0);
}

TEST(LedLock, DoesNotJumpToTheReflectionWhenTheLedIsGone) {
    lpd::LedLock lock;
    lock.pick({kLed}, {}, std::nullopt);
    EXPECT_FALSE(lock.pick({kFloorReflection}, {}, std::nullopt).has_value());
}

TEST(LedLock, AfterADarkStretchPicksTheSpotNearWhereTheDroneIs) {
    lpd::LedLock lock;
    lock.pick({kLed}, {}, std::nullopt);
    for (int i = 0; i < 30; ++i) lock.pick({}, {}, std::nullopt);  // light off for a second
    // The drone moved to (600, 320) meanwhile. The light comes back on, with its reflection.
    const auto led =
        lock.pick({{610.0, 640.0, 900}, {600.0, 320.0, 200}}, {}, lpd::PixelOffset{595.0, 318.0});
    ASSERT_TRUE(led.has_value());
    EXPECT_DOUBLE_EQ(led->x_px, 600.0);
}

TEST(LedLock, ForgetsAfterLongEnoughUnseen) {
    lpd::LedLock lock;
    lock.pick({kLed}, {}, std::nullopt);
    for (int i = 0; i < 90; ++i) lock.pick({}, {}, std::nullopt);
    const auto led = lock.pick({{100.0, 100.0, 200}}, {}, std::nullopt);
    ASSERT_TRUE(led.has_value());  // far from the old place, but it was gone too long to care
    EXPECT_DOUBLE_EQ(led->x_px, 100.0);
}
