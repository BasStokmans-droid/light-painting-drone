#include <gtest/gtest.h>

#include <cmath>
#include <numbers>

#include "lpd/circle_path.hpp"

namespace {

const lpd::CircleParams kCircle;  // 30 cm radius, 20 s lap, 4 s ramps: 24 s in all
const double kTopSpeed = 0.3 * 2.0 * std::numbers::pi / 20.0;

}  // namespace

TEST(CirclePath, StartsAtHomeStandingStill) {
    const auto point = lpd::circle_point(kCircle, 0.0);
    EXPECT_EQ(point.first_m, 0.0);
    EXPECT_EQ(point.second_m, 0.0);
    EXPECT_EQ(point.first_mps, 0.0);
    EXPECT_EQ(point.second_mps, 0.0);
    EXPECT_FALSE(point.done);
}

TEST(CirclePath, StartsBySecondDirection) {
    // Just after the start it moves up (or forward), barely sideways.
    const auto point = lpd::circle_point(kCircle, 1.0);
    EXPECT_GT(point.second_mps, 0.0);
    EXPECT_LT(std::abs(point.first_mps), point.second_mps);
}

TEST(CirclePath, AQuarterRoundIsLeftAndUp) {
    // Full speed from 4 s on; a quarter lap of 5 s later, but the ramp lost 2 s: 7 s.
    const auto point = lpd::circle_point(kCircle, 7.0);
    EXPECT_NEAR(point.first_m, -0.3, 1e-9);
    EXPECT_NEAR(point.second_m, 0.3, 1e-9);
    EXPECT_NEAR(point.first_mps, -kTopSpeed, 1e-9);
    EXPECT_NEAR(point.second_mps, 0.0, 1e-9);
}

TEST(CirclePath, HalfwayIsTheFarSide) {
    const auto point = lpd::circle_point(kCircle, 12.0);
    EXPECT_NEAR(point.first_m, -0.6, 1e-9);
    EXPECT_NEAR(point.second_m, 0.0, 1e-9);
}

TEST(CirclePath, EndsAtHomeAndSaysDone) {
    const auto almost = lpd::circle_point(kCircle, 23.99);
    EXPECT_NEAR(almost.first_m, 0.0, 1e-4);
    EXPECT_NEAR(almost.second_m, 0.0, 1e-4);
    EXPECT_FALSE(almost.done);
    EXPECT_TRUE(lpd::circle_point(kCircle, 24.0).done);
}

TEST(CirclePath, NoJumpsWhereTheRampsMeetTheSteadyPart) {
    for (const double t : {4.0, 20.0}) {
        const auto before = lpd::circle_point(kCircle, t - 1e-6);
        const auto after = lpd::circle_point(kCircle, t + 1e-6);
        EXPECT_NEAR(before.first_m, after.first_m, 1e-5);
        EXPECT_NEAR(before.second_m, after.second_m, 1e-5);
        EXPECT_NEAR(before.first_mps, after.first_mps, 1e-5);
        EXPECT_NEAR(before.second_mps, after.second_mps, 1e-5);
    }
}

TEST(CirclePath, TheSpeedMatchesTheMovement) {
    for (const double t : {2.0, 10.0, 22.0}) {
        const double dt = 1e-5;
        const auto before = lpd::circle_point(kCircle, t - dt);
        const auto after = lpd::circle_point(kCircle, t + dt);
        const auto point = lpd::circle_point(kCircle, t);
        EXPECT_NEAR(point.first_mps, (after.first_m - before.first_m) / (2 * dt), 1e-6);
        EXPECT_NEAR(point.second_mps, (after.second_m - before.second_m) / (2 * dt), 1e-6);
    }
}

TEST(CirclePath, NeverFasterThanTheTopSpeed) {
    for (double t = 0.0; t < 24.0; t += 0.1) {
        const auto point = lpd::circle_point(kCircle, t);
        EXPECT_LE(std::hypot(point.first_mps, point.second_mps), kTopSpeed + 1e-9);
    }
}
