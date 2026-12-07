#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>

#include "fake_sensor_drone.hpp"
#include "lpd/calibration.hpp"

namespace {

constexpr double kStep_s = 0.02;  // 50 frames a second

struct FlightResult {
    double took_s = 0.0;
    double farthest_m = 0.0;  // the farthest from home in any one direction
};

// Runs a calibration on the fake drone until it stops.
FlightResult run(lpd::Calibrator& calibrator, test::FakeSensorDrone& drone, bool with_side) {
    FlightResult result;
    double now_s = 0.0;
    const auto side = [&]() -> std::optional<lpd::PixelOffset> {
        if (with_side) return drone.side();
        return std::nullopt;
    };
    EXPECT_TRUE(calibrator.start(now_s, drone.front(), side()));
    while (calibrator.running() && now_s < 200.0) {
        now_s += kStep_s;
        drone.fly(calibrator.update(now_s, drone.front(), side()), kStep_s);
        result.farthest_m = std::max({result.farthest_m, std::abs(drone.right_m),
                                      std::abs(drone.up_m), std::abs(drone.forward_m)});
    }
    result.took_s = now_s;
    return result;
}

}  // namespace

TEST(Calibration, LearnsHowBothSensorsSeeEveryDirection) {
    test::FakeSensorDrone drone;
    lpd::Calibrator calibrator({}, true);
    run(calibrator, drone, true);
    ASSERT_TRUE(calibrator.result().has_value()) << calibrator.failure();
    const auto& result = *calibrator.result();
    // One frame more or less of moving makes about 1% difference.
    EXPECT_NEAR(result.right.px_per_m, -200.0, 4.0);
    EXPECT_NEAR(result.up.px_per_m, -300.0, 6.0);
    ASSERT_TRUE(result.forward.has_value());
    EXPECT_NEAR(result.forward->px_per_m, -370.0, 8.0);
    ASSERT_TRUE(result.side_up.has_value());
    EXPECT_NEAR(result.side_up->px_per_m, -230.0, 5.0);
}

TEST(Calibration, StaysNearHomeAndEndsThere) {
    test::FakeSensorDrone drone;
    lpd::Calibrator calibrator({}, true);
    const FlightResult result = run(calibrator, drone, true);
    EXPECT_LE(result.farthest_m, 0.35);  // one 30 cm move at a time
    EXPECT_NEAR(drone.right_m, 0.0, 0.05);
    EXPECT_NEAR(drone.up_m, 0.0, 0.05);
    EXPECT_NEAR(drone.forward_m, 0.0, 0.05);
    EXPECT_LT(result.took_s, 60.0);
}

TEST(Calibration, ASteadyDriftCancelsOut) {
    // Pushed right at 2 cm/s, as the drone drifted in the flight of 2026-12-03: the right move
    // looks bigger and the left move smaller, but their average is right, and holding the
    // directions already measured keeps it near home.
    test::FakeSensorDrone drone;
    drone.drift_right_mps = 0.02;
    lpd::Calibrator calibrator({}, true);
    const FlightResult result = run(calibrator, drone, true);
    ASSERT_TRUE(calibrator.result().has_value()) << calibrator.failure();
    EXPECT_NEAR(calibrator.result()->right.px_per_m, -200.0, 10.0);
    EXPECT_LE(result.farthest_m, 0.45);
}

TEST(Calibration, WithoutASideSensorOnlyRightAndUp) {
    test::FakeSensorDrone drone;
    lpd::Calibrator calibrator({}, false);
    run(calibrator, drone, false);
    ASSERT_TRUE(calibrator.result().has_value()) << calibrator.failure();
    EXPECT_FALSE(calibrator.result()->forward.has_value());
}

TEST(Calibration, RefusesAMoveThatDidNotShowUp) {
    test::FakeSensorDrone drone;
    drone.right_response = 0.0;
    lpd::Calibrator calibrator({}, true);
    run(calibrator, drone, true);
    EXPECT_FALSE(calibrator.result().has_value());
    EXPECT_NE(calibrator.failure().find("right"), std::string::npos);
}

TEST(Calibration, RefusesWhenRightAndLeftMeasureTooDifferently) {
    // The sensor's scale doubles after the right move (it was following another spot).
    test::FakeSensorDrone drone;
    lpd::Calibrator calibrator({}, false);
    double now_s = 0.0;
    ASSERT_TRUE(calibrator.start(now_s, drone.front(), std::nullopt));
    while (calibrator.running() && now_s < 200.0) {
        now_s += kStep_s;
        drone.right_px_per_m = now_s < 4.5 ? -200.0 : -400.0;
        drone.fly(calibrator.update(now_s, drone.front(), std::nullopt), kStep_s);
    }
    EXPECT_FALSE(calibrator.result().has_value());
    EXPECT_NE(calibrator.failure().find("too differently"), std::string::npos);
}

TEST(Calibration, GivesUpWhenItCannotGetBackHome) {
    // After the right move the drone stops answering right and left.
    test::FakeSensorDrone drone;
    lpd::Calibrator calibrator({}, false);
    double now_s = 0.0;
    ASSERT_TRUE(calibrator.start(now_s, drone.front(), std::nullopt));
    while (calibrator.running() && now_s < 200.0) {
        now_s += kStep_s;
        if (now_s > 3.0) drone.right_response = 0.0;
        drone.fly(calibrator.update(now_s, drone.front(), std::nullopt), kStep_s);
    }
    EXPECT_NE(calibrator.failure().find("back home"), std::string::npos);
    EXPECT_NEAR(now_s, 14.0, 0.2);  // 2 s out, 2 s measuring, 10 s trying to get home
}

TEST(Calibration, GivesUpWhenTheMarkerStaysLost) {
    test::FakeSensorDrone drone;
    lpd::Calibrator calibrator({}, false);
    ASSERT_TRUE(calibrator.start(0.0, drone.front(), std::nullopt));
    double now_s = 0.0;
    while (calibrator.running() && now_s < 20.0) {
        now_s += kStep_s;
        calibrator.update(now_s, std::nullopt, std::nullopt);
    }
    EXPECT_FALSE(calibrator.running());
    EXPECT_NE(calibrator.failure().find("lost"), std::string::npos);
    EXPECT_NEAR(now_s, 6.0, 0.1);  // 2 s move, 2 s settle, 2 s waiting for the marker
}

TEST(Calibration, NeedsTheSideSensorToStartWithOne) {
    lpd::Calibrator calibrator({}, true);
    EXPECT_FALSE(calibrator.start(0.0, lpd::PixelOffset{}, std::nullopt));
}

TEST(Calibration, SavesAndLoadsAsText) {
    const lpd::Calibration calibration = test::FakeSensorDrone{}.true_calibration();
    const auto loaded = lpd::calibration_from_text(lpd::calibration_to_text(calibration));
    ASSERT_TRUE(loaded.has_value());
    EXPECT_DOUBLE_EQ(loaded->right.px_per_m, -200.0);
    EXPECT_DOUBLE_EQ(loaded->up.px_per_m, -300.0);
    EXPECT_DOUBLE_EQ(loaded->forward->px_per_m, -370.0);
    EXPECT_DOUBLE_EQ(loaded->side_up->px_per_m, -230.0);
}

TEST(Calibration, RefusesIncompleteOrZeroText) {
    EXPECT_FALSE(lpd::calibration_from_text("right_px_per_m -200\n").has_value());
    EXPECT_FALSE(lpd::calibration_from_text("right_px_per_m 0\nup_px_per_m -300\n").has_value());
    EXPECT_FALSE(lpd::calibration_from_text("").has_value());
}
