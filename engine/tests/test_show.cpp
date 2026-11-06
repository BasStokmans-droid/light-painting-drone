#include <gtest/gtest.h>

#include "lpd/show.hpp"

namespace {

// A two-point show: from (0,0,1) to (2,0,1) in 2 seconds, so 1 m/s to the right.
lpd::Show straight_line() {
    return {{{0.0, {0.0, 0.0, 1.0}, {255, 0, 0, 0}}, {2.0, {2.0, 0.0, 1.0}, {0, 255, 0, 0}}}};
}

}  // namespace

TEST(Sample, HalfwayInTimeIsHalfwayInSpace) {
    const auto s = lpd::sample(straight_line(), 1.0);
    EXPECT_DOUBLE_EQ(s.position_m.x, 1.0);
    EXPECT_DOUBLE_EQ(s.velocity_mps.x, 1.0);
}

TEST(Sample, UsesTheColourOfTheSegmentStart) {
    EXPECT_EQ(lpd::sample(straight_line(), 1.0).color, (lpd::Rgbw{255, 0, 0, 0}));
}

TEST(Sample, BeforeStartHoldsFirstPointStandingStill) {
    const auto s = lpd::sample(straight_line(), -1.0);
    EXPECT_EQ(s.position_m, (lpd::Vec3{0.0, 0.0, 1.0}));
    EXPECT_EQ(s.velocity_mps, lpd::Vec3{});
}

TEST(Sample, AfterEndHoldsLastPointStandingStill) {
    const auto s = lpd::sample(straight_line(), 5.0);
    EXPECT_EQ(s.position_m, (lpd::Vec3{2.0, 0.0, 1.0}));
    EXPECT_EQ(s.velocity_mps, lpd::Vec3{});
}

TEST(CircleShow, StartsAndEndsOnTheRightHandSide) {
    const auto show = lpd::make_circle_show({0.0, 0.0, 1.5}, 1.0, 8.0, {}, 100);
    EXPECT_NEAR(show.waypoints.front().position_m.x, 1.0, 1e-9);
    EXPECT_NEAR(show.waypoints.back().position_m.x, 1.0, 1e-9);
    EXPECT_NEAR(show.waypoints.back().position_m.z, 1.5, 1e-9);
}

TEST(CircleShow, LastsTheRequestedTime) {
    EXPECT_DOUBLE_EQ(lpd::make_circle_show({}, 1.0, 8.0, {}, 100).duration_s(), 8.0);
}
