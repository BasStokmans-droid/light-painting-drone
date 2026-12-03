#include <gtest/gtest.h>

#include <cmath>

#include "fake_sensor_drone.hpp"
#include "lpd/calibration.hpp"

namespace {

constexpr double kStep_s = 0.02;  // 50 frames a second

// Runs a calibration on the fake drone until it stops. Returns how long it took.
double run(lpd::Calibrator& calibrator, test::FakeSensorDrone& drone, bool with_side) {
    double now_s = 0.0;
    const auto side = [&]() -> std::optional<lpd::PixelOffset> {
        if (with_side) return drone.side();
        return std::nullopt;
    };
    EXPECT_TRUE(calibrator.start(now_s, drone.front(), side()));
    while (calibrator.running() && now_s < 200.0) {
        now_s += kStep_s;
        drone.fly(calibrator.update(now_s, drone.front(), side()), kStep_s);
    }
    return now_s;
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

TEST(Calibration, EndsBackAtHome) {
    test::FakeSensorDrone drone;
    lpd::Calibrator calibrator({}, true);
    const double took_s = run(calibrator, drone, true);
    EXPECT_NEAR(drone.right_m, 0.0, 0.01);
    EXPECT_NEAR(drone.up_m, 0.0, 0.01);
    EXPECT_NEAR(drone.forward_m, 0.0, 0.01);
    // 3 directions, 4 moves each, 2 s moving and 2 s settling: 48 s.
    EXPECT_NEAR(took_s, 48.0, 1.0);
}

TEST(Calibration, WithoutASideSensorOnlyRightAndUp) {
    test::FakeSensorDrone drone;
    lpd::Calibrator calibrator({}, false);
    const double took_s = run(calibrator, drone, false);
    ASSERT_TRUE(calibrator.result().has_value()) << calibrator.failure();
    EXPECT_FALSE(calibrator.result()->forward.has_value());
    EXPECT_NEAR(took_s, 32.0, 1.0);
}

TEST(Calibration, RefusesAMoveThatDidNotShowUp) {
    test::FakeSensorDrone drone;
    drone.right_response = 0.0;
    lpd::Calibrator calibrator({}, true);
    run(calibrator, drone, true);
    EXPECT_FALSE(calibrator.result().has_value());
    EXPECT_NE(calibrator.failure().find("right"), std::string::npos);
}

TEST(Calibration, RefusesMovesThatMeasureTooDifferently) {
    // The sensor's scale changes halfway (it was following another spot): the four right moves
    // can't agree.
    test::FakeSensorDrone drone;
    lpd::Calibrator calibrator({}, false);
    double now_s = 0.0;
    ASSERT_TRUE(calibrator.start(now_s, drone.front(), std::nullopt));
    while (calibrator.running() && now_s < 200.0) {
        now_s += kStep_s;
        drone.right_px_per_m = now_s < 8.0 ? -200.0 : -400.0;
        drone.fly(calibrator.update(now_s, drone.front(), std::nullopt), kStep_s);
    }
    EXPECT_FALSE(calibrator.result().has_value());
    EXPECT_FALSE(calibrator.failure().empty());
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
