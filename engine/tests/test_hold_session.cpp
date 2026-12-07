#include <gtest/gtest.h>

#include <numbers>

#include "fake_sensor_drone.hpp"
#include "lpd/hold_session.hpp"

namespace {

const double kTopSpeed = 0.3 * 2.0 * std::numbers::pi / 20.0;  // the circle's cruising speed

// A session with a side sensor, calibrated (as if loaded from a file), in control and holding.
lpd::HoldSession holding(bool with_side = true) {
    lpd::HoldSession session(lpd::HoldSessionParams{.with_side = with_side});
    lpd::Calibration calibration = test::FakeSensorDrone{}.true_calibration();
    if (!with_side) {
        calibration.forward.reset();
        calibration.side_up.reset();
    }
    session.set_calibration(calibration);
    session.take_control();
    return session;
}

}  // namespace

TEST(HoldSession, WithoutACalibrationItOnlyHovers) {
    lpd::HoldSession session;
    session.take_control();
    EXPECT_EQ(session.stage(), lpd::HoldStage::kHovering);
    const auto command = session.update(0.0, lpd::PixelOffset{100.0, 100.0});
    EXPECT_EQ(command.right_mps, 0.0);
    EXPECT_EQ(command.up_mps, 0.0);
    EXPECT_FALSE(session.start_circle(0.0, lpd::CirclePlane::kVertical));
}

TEST(HoldSession, TakingControlHoldsHomeStraightAway) {
    auto session = holding();
    EXPECT_EQ(session.stage(), lpd::HoldStage::kHolding);
    // 20 cm right (-40 px), 10 cm up (-30 px) and 10 cm forward (-37 px): steer back.
    const auto command =
        session.update(0.0, lpd::PixelOffset{-40.0, -30.0}, lpd::PixelOffset{-37.0, -23.0});
    EXPECT_LT(command.right_mps, 0.0);
    EXPECT_LT(command.up_mps, 0.0);
    EXPECT_LT(command.forward_mps, 0.0);
}

TEST(HoldSession, LosingTheSideViewOnlyStopsForwardAndBack) {
    auto session = holding();
    const auto command = session.update(0.0, lpd::PixelOffset{-40.0, -30.0}, std::nullopt);
    EXPECT_EQ(command.forward_mps, 0.0);
    EXPECT_LT(command.right_mps, 0.0);
}

TEST(HoldSession, CalibratesThenHolds) {
    lpd::HoldSession session(lpd::HoldSessionParams{.with_side = true});
    session.take_control();
    test::FakeSensorDrone drone;
    double now_s = 0.0;
    ASSERT_TRUE(session.start_calibration(now_s, drone.front(), drone.side()));
    EXPECT_EQ(session.stage(), lpd::HoldStage::kCalibrating);
    while (session.stage() == lpd::HoldStage::kCalibrating && now_s < 100.0) {
        now_s += 0.02;
        drone.fly(session.update(now_s, drone.front(), drone.side()), 0.02);
    }
    EXPECT_EQ(session.stage(), lpd::HoldStage::kHolding);
    ASSERT_TRUE(session.calibration().has_value());
    EXPECT_NEAR(session.calibration()->right.px_per_m, -200.0, 4.0);
}

TEST(HoldSession, AFailedCalibrationKeepsTheOldOneAndHolds) {
    auto session = holding(false);
    ASSERT_TRUE(session.start_calibration(0.0, lpd::PixelOffset{}, std::nullopt));
    double now_s = 0.0;
    while (session.stage() == lpd::HoldStage::kCalibrating && now_s < 20.0) {
        now_s += 0.02;
        session.update(now_s, std::nullopt, std::nullopt);  // marker lost the whole time
    }
    EXPECT_EQ(session.stage(), lpd::HoldStage::kHolding);
    EXPECT_FALSE(session.calibrator().failure().empty());
    EXPECT_DOUBLE_EQ(session.calibration()->right.px_per_m, -200.0);
}

TEST(HoldSession, DoesNotChaseAMarkerFarFromHome) {
    // 1 m to the left is outside the 80 cm fence: probably another bright spot.
    auto session = holding();
    const auto command = session.update(0.0, lpd::PixelOffset{200.0, 0.0}, lpd::PixelOffset{});
    EXPECT_EQ(command.right_mps, 0.0);
    EXPECT_EQ(command.up_mps, 0.0);
    EXPECT_NE(session.caution().find("front"), std::string::npos);
}

TEST(HoldSession, DoesNotSteerWhenTheSensorsDisagreeOnTheHeight) {
    // From the flight of 2026-12-03: the front sensor jumped to a spot that looked 25 cm below
    // home while the side sensor saw the drone at home height. Trust neither.
    auto session = holding();
    const auto command =
        session.update(0.0, lpd::PixelOffset{0.0, 75.0}, lpd::PixelOffset{0.0, 0.0});
    EXPECT_EQ(command.up_mps, 0.0);
    EXPECT_EQ(command.right_mps, 0.0);
    EXPECT_EQ(command.forward_mps, 0.0);
    EXPECT_NE(session.caution().find("height"), std::string::npos);
}

TEST(HoldSession, AgreeingSensorsStillSteerOnTheHeight) {
    auto session = holding();
    // 25 cm below home in both.
    const auto command =
        session.update(0.0, lpd::PixelOffset{0.0, 75.0}, lpd::PixelOffset{0.0, 57.5});
    EXPECT_GT(command.up_mps, 0.0);
    EXPECT_TRUE(session.caution().empty());
}

TEST(HoldSession, FollowsAnUprightCircle) {
    auto session = holding();
    ASSERT_TRUE(session.start_circle(10.0, lpd::CirclePlane::kVertical));
    EXPECT_EQ(session.stage(), lpd::HoldStage::kCircling);
    // 7 s in, the point is a quarter of the way round: 30 cm left and 30 cm up, moving left at
    // full speed. The drone is exactly there in both sensors, so it only needs the point's speed.
    const auto command =
        session.update(17.0, lpd::PixelOffset{60.0, -90.0}, lpd::PixelOffset{0.0, -69.0});
    EXPECT_NEAR(command.right_mps, -kTopSpeed, 1e-9);
    EXPECT_NEAR(command.up_mps, 0.0, 1e-9);
    EXPECT_EQ(command.forward_mps, 0.0);
}

TEST(HoldSession, AFlatCircleNeedsTheSideSensor) {
    auto session = holding(false);
    EXPECT_FALSE(session.start_circle(10.0, lpd::CirclePlane::kHorizontal));
    EXPECT_EQ(session.stage(), lpd::HoldStage::kHolding);
}

TEST(HoldSession, FollowsAFlatCircleWithTheSideSensor) {
    auto session = holding();
    ASSERT_TRUE(session.start_circle(20.0, lpd::CirclePlane::kHorizontal));
    // A quarter round: 30 cm left and 30 cm forward, at home height.
    const auto command =
        session.update(27.0, lpd::PixelOffset{60.0, 0.0}, lpd::PixelOffset{-111.0, 0.0});
    EXPECT_NEAR(command.right_mps, -kTopSpeed, 1e-9);
    EXPECT_NEAR(command.forward_mps, 0.0, 1e-9);
    EXPECT_EQ(command.up_mps, 0.0);
}

TEST(HoldSession, LosingTheMarkerStopsTheCircle) {
    auto session = holding();
    session.start_circle(10.0, lpd::CirclePlane::kVertical);
    session.update(12.0, std::nullopt, lpd::PixelOffset{});
    EXPECT_EQ(session.stage(), lpd::HoldStage::kHolding);
}

TEST(HoldSession, HoldsAgainAfterOneLap) {
    auto session = holding();
    session.start_circle(10.0, lpd::CirclePlane::kVertical);
    session.update(33.9, lpd::PixelOffset{}, lpd::PixelOffset{});
    EXPECT_EQ(session.stage(), lpd::HoldStage::kCircling);
    session.update(34.1, lpd::PixelOffset{}, lpd::PixelOffset{});
    EXPECT_EQ(session.stage(), lpd::HoldStage::kHolding);
}

TEST(HoldSession, StopCircleHoldsHome) {
    auto session = holding();
    session.start_circle(10.0, lpd::CirclePlane::kVertical);
    session.stop_circle();
    EXPECT_EQ(session.stage(), lpd::HoldStage::kHolding);
}

TEST(HoldSession, SaysWhyTheCircleEnded) {
    auto session = holding();
    session.start_circle(10.0, lpd::CirclePlane::kVertical);
    session.update(12.0, std::nullopt, lpd::PixelOffset{});
    EXPECT_EQ(session.circle_end(), "circle stopped: the front sensor lost the marker");
    session.start_circle(20.0, lpd::CirclePlane::kVertical);
    session.update(44.1, lpd::PixelOffset{}, lpd::PixelOffset{});
    EXPECT_EQ(session.circle_end(), "circle done");
    session.start_circle(50.0, lpd::CirclePlane::kVertical);
    session.stop_circle();
    EXPECT_EQ(session.circle_end(), "circle stopped with X");
}

TEST(HoldSession, AllowsForPerspectiveFarFromHome) {
    // From the circles of 2026-12-03: 60 cm left of home, closer to the side sensor, the side
    // sensor saw the drone 15 cm higher than the front sensor did. That is perspective.
    auto session = holding();
    session.update(0.0, lpd::PixelOffset{120.0, 0.0}, lpd::PixelOffset{0.0, -34.5});
    EXPECT_TRUE(session.caution().empty());
    EXPECT_EQ(session.front_trust(), lpd::SensorTrust::kTrusted);
}

TEST(HoldSession, RefusesAMarkerThatJumps) {
    auto session = holding();
    session.update(0.0, lpd::PixelOffset{}, lpd::PixelOffset{});
    // One frame later the front marker is 100 px away: 50 cm in 0.02 s.
    const auto command = session.update(0.02, lpd::PixelOffset{100.0, 0.0}, lpd::PixelOffset{});
    EXPECT_EQ(command.right_mps, 0.0);
    EXPECT_EQ(session.front_trust(), lpd::SensorTrust::kJumped);
    EXPECT_EQ(session.side_trust(), lpd::SensorTrust::kTrusted);
    EXPECT_NE(session.caution().find("jumped"), std::string::npos);
}

TEST(HoldSession, FindsTheMarkerAgainAfterTheDroneDrifted) {
    // The marker is lost for 2 s while the drone drifts right at 0.15 m/s (30 px/s): when it is
    // seen again 60 px away, that is believable.
    auto session = holding();
    session.update(0.0, lpd::PixelOffset{}, lpd::PixelOffset{});
    session.update(1.0, std::nullopt, lpd::PixelOffset{});
    const auto command = session.update(2.0, lpd::PixelOffset{-60.0, 0.0}, lpd::PixelOffset{});
    EXPECT_EQ(session.front_trust(), lpd::SensorTrust::kTrusted);
    EXPECT_LT(command.right_mps, 0.0);  // and it steers back
}

TEST(HoldSession, ASpotRefusedByAnotherCheckIsNotRemembered) {
    // From the flight of 2026-12-03: the jump check accepted another spot, remembered it, and
    // then refused the real marker for 10 s. Now a spot refused by the height check (here 25 cm
    // below home in the front sensor only) is not remembered, and the real marker still counts.
    auto session = holding();
    session.update(0.0, lpd::PixelOffset{}, lpd::PixelOffset{});
    session.update(1.5, lpd::PixelOffset{0.0, 75.0}, lpd::PixelOffset{});
    EXPECT_EQ(session.front_trust(), lpd::SensorTrust::kHeightDisagrees);
    session.update(1.7, lpd::PixelOffset{0.0, 2.0}, lpd::PixelOffset{});
    EXPECT_EQ(session.front_trust(), lpd::SensorTrust::kTrusted);
}

TEST(HoldSession, TakingControlStartsTheJumpCheckFresh) {
    // The remote flew the drone 50 cm left while the code had handed back control.
    auto session = holding();
    session.update(0.0, lpd::PixelOffset{}, lpd::PixelOffset{});
    session.take_control();
    session.update(0.5, lpd::PixelOffset{100.0, 0.0}, lpd::PixelOffset{});
    EXPECT_EQ(session.front_trust(), lpd::SensorTrust::kTrusted);
}

TEST(HoldSession, HoldsADroneFlownAwayAt20CmPerSecond) {
    // Pushed right at 0.2 m/s for 1 s (gusts, a slow reaction): every frame stays trusted.
    auto session = holding();
    test::FakeSensorDrone drone;
    double now_s = 0.0;
    for (int frame = 0; frame < 50; ++frame) {
        now_s += 0.02;
        drone.right_m += 0.2 * 0.02;
        session.update(now_s, drone.front(), drone.side());
        ASSERT_EQ(session.front_trust(), lpd::SensorTrust::kTrusted) << "at " << now_s << " s";
    }
}

TEST(HoldSession, TheCalibrationIgnoresAMarkerThatJumps) {
    // Halfway through the calibration the front sensor jumps 100 px for a moment (another spot):
    // the calibration does not see it, and still measures the right scales.
    lpd::HoldSession session(lpd::HoldSessionParams{.with_side = true});
    session.take_control();
    test::FakeSensorDrone drone;
    double now_s = 0.0;
    ASSERT_TRUE(session.start_calibration(now_s, drone.front(), drone.side()));
    bool saw_the_jump = false;
    while (session.stage() == lpd::HoldStage::kCalibrating && now_s < 100.0) {
        now_s += 0.02;
        auto front = drone.front();
        const bool jumped = now_s > 10.0 && now_s < 10.2;
        if (jumped) front.x_px += 100.0;
        drone.fly(session.update(now_s, front, drone.side()), 0.02);
        if (jumped) saw_the_jump = session.front_trust() == lpd::SensorTrust::kJumped;
    }
    EXPECT_TRUE(saw_the_jump);
    ASSERT_TRUE(session.calibration().has_value()) << session.calibrator().failure();
    EXPECT_NEAR(session.calibration()->right.px_per_m, -200.0, 4.0);
}
