#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <deque>

#include "lpd/axis_hold.hpp"
#include "lpd/sim_drone.hpp"

TEST(AxisHold, MeasuresTheScaleFromANudge) {
    const auto scale = lpd::measure_scale(0.3, -120.0, 5.0);
    ASSERT_TRUE(scale.has_value());
    EXPECT_DOUBLE_EQ(scale->px_per_m, -400.0);
}

TEST(AxisHold, MeasuresAnUpwardNudge) {
    // Up is y in the picture, and y grows downwards: 30 cm up showed as 90 px up.
    const auto scale = lpd::measure_scale(0.3, -90.0, 4.0);
    ASSERT_TRUE(scale.has_value());
    EXPECT_DOUBLE_EQ(scale->px_per_m, -300.0);
}

TEST(AxisHold, RefusesANudgeThatBarelyMoved) {
    EXPECT_FALSE(lpd::measure_scale(0.3, 5.0, 0.0).has_value());
}

TEST(AxisHold, RefusesANudgeThatMovedMostlyAcross) {
    EXPECT_FALSE(lpd::measure_scale(0.3, 20.0, 40.0).has_value());
}

TEST(AxisHold, SteersBackTowardHome) {
    const lpd::HoldParams params;
    const lpd::AxisScale scale{-400.0};
    // 40 px to the right in the picture is 10 cm to the drone's left, so it goes right.
    EXPECT_NEAR(lpd::hold_speed(params, scale, 40.0), 0.08, 1e-12);
}

TEST(AxisHold, StaysStillCloseToHome) { EXPECT_EQ(lpd::hold_speed({}, {-400.0}, 8.0), 0.0); }

TEST(AxisHold, NeverFasterThanTheLimit) {
    EXPECT_NEAR(lpd::hold_speed({}, {-400.0}, 400.0), 0.2, 1e-12);
}

namespace {

// Flies the hold in the simulator for 10 s, starting 30 cm right of home. The camera adds 0.14 s
// of delay on top of the drone's own.
struct SimResult {
    double final_m = 0.0;
    double lowest_m = 0.0;  // how far it got to the left: below zero means it overshot home
};

SimResult fly_hold(const lpd::SimDroneParams& drone_params) {
    const double dt = 0.02;
    const lpd::AxisScale scale{-400.0};
    lpd::SimDrone drone(drone_params, {0.3, 0.0, 1.0}, dt);
    std::deque<double> camera(7, scale.px_per_m * 0.3);
    SimResult result{.final_m = 0.3, .lowest_m = 0.3};
    for (int step = 0; step < 500; ++step) {
        camera.push_back(scale.px_per_m * drone.position_m().x);
        const double seen_px = camera.front();
        camera.pop_front();
        drone.step({lpd::hold_speed({}, scale, seen_px), 0.0, 0.0});
        result.lowest_m = std::min(result.lowest_m, drone.position_m().x);
    }
    result.final_m = drone.position_m().x;
    return result;
}

}  // namespace

TEST(AxisHold, WithoutWindItSettlesAtHome) {
    const auto result = fly_hold({.drift_mps = {}});
    EXPECT_LT(std::abs(result.final_m), 0.04);
    EXPECT_GT(result.lowest_m, -0.03);  // no swinging past home
}

TEST(AxisHold, InSteadyWindItStopsShortOfHome) {
    // Wind of 5 cm/s against a gain of 0.8 per second: it balances 0.05 / 0.8 = 6 cm from home.
    const auto result = fly_hold({.drift_mps = {0.05, 0.0, 0.0}});
    EXPECT_NEAR(result.final_m, 0.0625, 0.01);
    EXPECT_GT(result.lowest_m, -0.03);
}

TEST(AxisHold, OnAMovingTargetItFliesTheTargetsSpeed) {
    // The target is 10 cm right of home, moving right at 5 cm/s; the drone is right there
    // (10 cm right shows as 40 px left).
    EXPECT_NEAR(lpd::track_speed({}, {-400.0}, -40.0, 0.1, 0.05), 0.05, 1e-12);
}

TEST(AxisHold, BehindAMovingTargetItCatchesUp) {
    // The drone is still at home, the target 10 cm right: target speed plus 8 cm/s correction.
    EXPECT_NEAR(lpd::track_speed({}, {-400.0}, 0.0, 0.1, 0.05), 0.13, 1e-12);
}

TEST(AxisHold, TrackingNeverFasterThanTheLimit) {
    EXPECT_NEAR(lpd::track_speed({}, {-400.0}, 0.0, 1.0, 0.1), 0.2, 1e-12);
}
