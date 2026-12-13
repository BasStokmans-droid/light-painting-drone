#include <gtest/gtest.h>

#include <numbers>

#include "fake_sensor_drone.hpp"
#include "lpd/flight_space.hpp"
#include "lpd/hold_session.hpp"
#include "lpd/rift_sim.hpp"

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

// Holds at home for one frame, then starts a circle: a circle only starts near home.
bool start_at_home(lpd::HoldSession& session, double now_s, lpd::CirclePlane plane) {
    session.update(now_s, lpd::PixelOffset{}, lpd::PixelOffset{});
    return session.start_circle(now_s, plane);
}

// The same, then a straight line of 60 cm to the left in 10 s.
void fly_left(lpd::HoldSession& session, double now_s) {
    session.update(now_s, lpd::PixelOffset{}, lpd::PixelOffset{});
    ASSERT_TRUE(session.start_path(now_s, *lpd::path_from_text("0 0 0 0\n10 -0.6 0 0\n")));
}

}  // namespace

TEST(HoldSession, WithoutACalibrationItOnlyHovers) {
    lpd::HoldSession session;
    session.take_control();
    EXPECT_EQ(session.stage(), lpd::HoldStage::kHovering);
    const auto command = session.update(0.0, lpd::PixelOffset{100.0, 100.0});
    EXPECT_EQ(command.right_mps, 0.0);
    EXPECT_EQ(command.up_mps, 0.0);
    EXPECT_FALSE(start_at_home(session, 0.0, lpd::CirclePlane::kVertical));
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
    ASSERT_TRUE(start_at_home(session, 10.0, lpd::CirclePlane::kVertical));
    EXPECT_EQ(session.stage(), lpd::HoldStage::kFollowing);
    // 7 s in, the point is a quarter of the way round: 30 cm left and 30 cm up, moving left at
    // full speed. The drone is exactly there in both sensors, so it only needs the point's speed.
    const auto command =
        session.update(17.0, lpd::PixelOffset{60.0, -90.0}, lpd::PixelOffset{0.0, -69.0});
    EXPECT_NEAR(command.right_mps, -kTopSpeed, 0.002);
    EXPECT_NEAR(command.up_mps, 0.0, 0.002);
    EXPECT_EQ(command.forward_mps, 0.0);
}

TEST(HoldSession, AFlatCircleNeedsTheSideSensor) {
    auto session = holding(false);
    EXPECT_FALSE(start_at_home(session, 10.0, lpd::CirclePlane::kHorizontal));
    EXPECT_EQ(session.stage(), lpd::HoldStage::kHolding);
}

TEST(HoldSession, FollowsAFlatCircleWithTheSideSensor) {
    auto session = holding();
    ASSERT_TRUE(start_at_home(session, 20.0, lpd::CirclePlane::kHorizontal));
    // A quarter round: 30 cm left and 30 cm forward, at home height.
    const auto command =
        session.update(27.0, lpd::PixelOffset{60.0, 0.0}, lpd::PixelOffset{-111.0, 0.0});
    EXPECT_NEAR(command.right_mps, -kTopSpeed, 0.002);
    EXPECT_NEAR(command.forward_mps, 0.0, 0.002);
    EXPECT_EQ(command.up_mps, 0.0);
}

TEST(HoldSession, ALitLineHardlyWaitsForTheDrone) {
    // 10 s to the left while the drone stays 6 cm behind the point: that is steady enough to draw,
    // but in the dark the path waits until the drone is back.
    const auto seconds_for = [](const char* path) {
        auto session = holding();
        session.update(10.0, lpd::PixelOffset{}, lpd::PixelOffset{});
        EXPECT_TRUE(session.start_path(10.0, *lpd::path_from_text(path)));
        double now_s = 10.0;
        while (session.stage() == lpd::HoldStage::kFollowing && now_s < 100.0) {
            now_s += 0.03;
            const double left_m = std::max(0.0, 0.06 * session.path_time_s() - 0.055);
            session.update(now_s, lpd::PixelOffset{200.0 * left_m, 0.0}, lpd::PixelOffset{});
        }
        return now_s - 10.0;
    };
    EXPECT_NEAR(seconds_for("0 0 0 0 0 0 0 255\n10 -0.6 0 0 0 0 0 255\n"), 10.0, 0.2);
    EXPECT_GT(seconds_for("0 0 0 0\n10 -0.6 0 0\n"), 15.0);
}

TEST(HoldSession, LosingTheMarkerForLongStopsTheCircle) {
    auto session = holding();
    start_at_home(session, 10.0, lpd::CirclePlane::kVertical);
    session.update(16.5, std::nullopt, lpd::PixelOffset{});  // lost longer than 1 + 5 s
    EXPECT_EQ(session.stage(), lpd::HoldStage::kHolding);
}

TEST(HoldSession, HoldsAgainAfterOneLap) {
    auto session = holding();
    start_at_home(session, 10.0, lpd::CirclePlane::kVertical);
    session.update(33.9, lpd::PixelOffset{}, lpd::PixelOffset{});
    EXPECT_EQ(session.stage(), lpd::HoldStage::kFollowing);
    session.update(34.1, lpd::PixelOffset{}, lpd::PixelOffset{});
    EXPECT_EQ(session.stage(), lpd::HoldStage::kHolding);
}

TEST(HoldSession, StopCircleHoldsHome) {
    auto session = holding();
    start_at_home(session, 10.0, lpd::CirclePlane::kVertical);
    session.stop_path();
    EXPECT_EQ(session.stage(), lpd::HoldStage::kHolding);
}

TEST(HoldSession, SaysWhyTheCircleEnded) {
    auto session = holding();
    start_at_home(session, 10.0, lpd::CirclePlane::kVertical);
    session.update(16.5, std::nullopt, lpd::PixelOffset{});
    EXPECT_EQ(session.path_end(), "circle stopped: the front sensor lost the marker");
    start_at_home(session, 20.0, lpd::CirclePlane::kVertical);
    session.update(44.1, lpd::PixelOffset{}, lpd::PixelOffset{});
    EXPECT_EQ(session.path_end(), "circle done");
    start_at_home(session, 50.0, lpd::CirclePlane::kVertical);
    session.stop_path();
    EXPECT_EQ(session.path_end(), "circle stopped with X");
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

TEST(HoldSession, ACircleOnlyStartsNearHome) {
    // 30 cm right of home (-60 px): too far from home to fly a circle through it.
    auto session = holding();
    session.update(0.0, lpd::PixelOffset{-60.0, 0.0}, lpd::PixelOffset{});
    EXPECT_FALSE(session.start_circle(0.0, lpd::CirclePlane::kVertical));
    // And not without having seen the drone at all since taking control.
    auto fresh = holding();
    EXPECT_FALSE(fresh.start_circle(0.0, lpd::CirclePlane::kVertical));
}

TEST(HoldSession, ABriefLossFliesTheCirclesOwnSpeed) {
    auto session = holding();
    start_at_home(session, 10.0, lpd::CirclePlane::kVertical);
    // 3 s in, the front sensor loses the marker for half a second: still circling, at the
    // point's own speed. The side sensor sees the drone at the height it should have.
    session.update(13.0, lpd::PixelOffset{}, lpd::PixelOffset{});
    const auto point = lpd::circle_point({}, 3.5);
    const double side_up_px_per_m = test::FakeSensorDrone{}.true_calibration().side_up->px_per_m;
    const auto command = session.update(13.5, std::nullopt,
                                        lpd::PixelOffset{0.0, point.second_m * side_up_px_per_m});
    EXPECT_EQ(session.stage(), lpd::HoldStage::kFollowing);
    EXPECT_NEAR(command.right_mps, point.first_mps, 0.002);
    EXPECT_NEAR(command.up_mps, point.second_mps, 0.002);
}

TEST(HoldSession, ALongerLossPausesTheCircle) {
    auto session = holding();
    start_at_home(session, 10.0, lpd::CirclePlane::kVertical);
    session.update(13.0, lpd::PixelOffset{}, lpd::PixelOffset{});
    // Lost from 13 s to 16 s: after 1 s the circle waits, and the drone stands still.
    lpd::HoldCommand last;
    for (double t = 13.02; t < 16.0; t += 0.02) last = session.update(t, std::nullopt, {});
    EXPECT_EQ(session.stage(), lpd::HoldStage::kFollowing);
    EXPECT_NEAR(last.right_mps, 0.0, 0.001);
    EXPECT_NEAR(last.up_mps, 0.0, 0.001);
    // Back: the circle goes on from about 4 s in (1 s of coasting), not from 6 s.
    const auto at_4s = lpd::circle_point({}, 4.0);
    const auto command =
        session.update(16.0, lpd::PixelOffset{at_4s.first_m * -200.0, at_4s.second_m * -300.0}, {});
    EXPECT_NEAR(command.right_mps, at_4s.first_mps, 0.01);
}

TEST(HoldSession, FliesBothCirclesInTheSimulatedRoom) {
    // The room of 2026-12-03 without gusts, noise or losses, calibrated with C: both circles
    // fly to the end and stay close to their path.
    lpd::RiftSimParams room;
    room.drone.gust_mps = {};
    room.noise_px = 0.0;
    room.front_losses_per_s = room.side_losses_per_s = 0.0;
    lpd::RiftSim sim(room);
    lpd::HoldSession session(lpd::HoldSessionParams{.with_side = true});
    session.take_control();
    const auto fly = [&](double seconds) {
        const double end_s = sim.time_s() + seconds;
        while (sim.time_s() < end_s)
            sim.step(session.update(sim.time_s(), sim.front(), sim.side()));
    };
    ASSERT_TRUE(session.start_calibration(sim.time_s(), sim.front(), sim.side()));
    fly(100.0);
    ASSERT_TRUE(session.calibration().has_value()) << session.calibrator().failure();
    for (const auto plane : {lpd::CirclePlane::kVertical, lpd::CirclePlane::kHorizontal}) {
        fly(5.0);
        ASSERT_TRUE(session.start_circle(sim.time_s(), plane));
        double worst_m = 0.0;
        while (session.stage() == lpd::HoldStage::kFollowing) {
            sim.step(session.update(sim.time_s(), sim.front(), sim.side()));
            const auto& at = sim.position_m();
            const double second = plane == lpd::CirclePlane::kVertical ? at.z : at.y;
            // Off the circle itself, not off its clock: the path waits for the drone.
            const double radius_m = lpd::CircleParams{}.radius_m;
            worst_m = std::max(worst_m, std::abs(std::hypot(at.x + radius_m, second) - radius_m));
        }
        EXPECT_EQ(session.path_end(), "circle done");
        EXPECT_LT(worst_m, 0.08);
    }
}

TEST(HoldSession, ACircleThatDoesNotFitTheFlightBoxDoesNotStart) {
    // The upright circle reaches 60 cm left of home: with 10 cm to spare, it needs 70 cm.
    auto session = holding();
    session.set_box({{-0.5, -1.0, -1.0}, {1.0, 1.0, 1.0}});
    EXPECT_FALSE(start_at_home(session, 10.0, lpd::CirclePlane::kVertical));
    EXPECT_EQ(session.path_end(),
              "circle not started: home is 20 cm too close to the right wall for it");
    session.set_box({{-0.8, -1.0, -1.0}, {1.0, 1.0, 1.0}});
    EXPECT_TRUE(start_at_home(session, 20.0, lpd::CirclePlane::kVertical));
}

TEST(HoldSession, NeverSteersTowardsAFlightBoxEdge) {
    // Halfway a line to the left the point moves on. At 26 cm left of home the drone would
    // follow it, but with the box's left edge at 35 cm it is within 10 cm of it: no more left.
    const lpd::PixelOffset at_26cm_left{52.0, 0.0};
    auto free = holding();
    fly_left(free, 10.0);
    EXPECT_LT(free.update(14.5, at_26cm_left, lpd::PixelOffset{}).right_mps, 0.0);
    auto boxed = holding();
    fly_left(boxed, 10.0);
    boxed.set_box({{-0.35, -1.0, -1.0}, {1.0, 1.0, 1.0}});
    EXPECT_EQ(boxed.update(14.5, at_26cm_left, lpd::PixelOffset{}).right_mps, 0.0);
}

// A straight line 20 cm right and back, at 5 cm/s.
lpd::Show there_and_back() {
    return *lpd::path_from_text("# time_s right_m forward_m up_m\n0 0 0 0\n4 0.2 0 0\n8 0 0 0\n");
}

TEST(HoldSession, FliesAPathAndHoldsAfterwards) {
    auto session = holding();
    session.update(10.0, lpd::PixelOffset{}, lpd::PixelOffset{});
    ASSERT_TRUE(session.start_path(10.0, there_and_back()));
    EXPECT_EQ(session.stage(), lpd::HoldStage::kFollowing);
    // 2 s in, the point is 10 cm right and moving right at 5 cm/s; the drone is there.
    const auto command = session.update(12.0, lpd::PixelOffset{-20.0, 0.0}, lpd::PixelOffset{});
    EXPECT_NEAR(command.right_mps, 0.05, 1e-9);
    session.update(18.1, lpd::PixelOffset{}, lpd::PixelOffset{});
    EXPECT_EQ(session.stage(), lpd::HoldStage::kHolding);
    EXPECT_EQ(session.path_end(), "path done");
}

TEST(HoldSession, RefusesAPathThatIsTooFastOrStartsAwayFromHome) {
    auto session = holding();
    session.update(10.0, lpd::PixelOffset{}, lpd::PixelOffset{});
    EXPECT_FALSE(session.start_path(10.0, *lpd::path_from_text("0 0 0 0\n1 0.5 0 0\n")));
    EXPECT_EQ(session.path_end(), "path not started: it asks for 50 cm/s at 0.0 s, more than 15");
    EXPECT_FALSE(session.start_path(10.0, *lpd::path_from_text("0 0.5 0 0\n10 0 0 0\n")));
    EXPECT_EQ(session.path_end(), "path not started: the path does not start at home");
}

TEST(HoldSession, APathForwardNeedsTheSideSensor) {
    auto session = holding(false);
    session.update(10.0, lpd::PixelOffset{}, std::nullopt);
    EXPECT_FALSE(session.start_path(10.0, *lpd::path_from_text("0 0 0 0\n4 0 0.2 0\n")));
    EXPECT_EQ(session.path_end(),
              "path not started: it moves forward and back, which needs the side sensor "
              "calibrated");
}

TEST(PathText, ReadsPointsAndSkipsNotes) {
    const auto path = lpd::path_from_text("# a note\n\n0 0 0 0\n2.5 -0.1 0.2 0.3\n");
    ASSERT_TRUE(path.has_value());
    ASSERT_EQ(path->waypoints.size(), 2u);
    EXPECT_DOUBLE_EQ(path->waypoints[1].time_s, 2.5);
    EXPECT_DOUBLE_EQ(path->waypoints[1].position_m.x, -0.1);
    EXPECT_DOUBLE_EQ(path->waypoints[1].position_m.y, 0.2);
    EXPECT_DOUBLE_EQ(path->waypoints[1].position_m.z, 0.3);
    EXPECT_FALSE(lpd::path_from_text("0 0 0\n").has_value());
}

TEST(HoldSession, TheCalibrationStaysInsideTheFlightBox) {
    // The first calibration move goes right; the box's right edge is 8 cm from home, within
    // the 10 cm margin already: no speed right.
    auto session = holding();
    session.set_box({{-1.0, -1.0, -1.0}, {0.08, 1.0, 1.0}});
    ASSERT_TRUE(session.start_calibration(0.0, lpd::PixelOffset{}, lpd::PixelOffset{}));
    EXPECT_EQ(session.update(0.1, lpd::PixelOffset{}, lpd::PixelOffset{}).right_mps, 0.0);
    // A move cut short would measure a wrong scale, so it stops and keeps the old calibration.
    EXPECT_EQ(session.stage(), lpd::HoldStage::kHolding);
    EXPECT_EQ(session.calibrator().failure(),
              "a wall cut a move short: put home farther from the walls");
}

TEST(HoldSession, BelievesWhereBothSensorsTogetherPutTheDrone) {
    // 26 cm left of home by the front picture alone, which would be too close to the wall, but
    // both sensors together say the wall is still 35 cm away: it may steer on.
    const lpd::PixelOffset at_26cm_left{52.0, 0.0};
    auto session = holding();
    fly_left(session, 10.0);
    session.set_box({{-0.35, -1.0, -1.0}, {1.0, 1.0, 1.0}});
    session.set_place(lpd::BoxPoint{});
    EXPECT_LT(session.update(14.5, at_26cm_left, lpd::PixelOffset{}).right_mps, 0.0);
}

TEST(HoldSession, PushesBackInFromBeyondAWall) {
    auto session = holding();
    start_at_home(session, 10.0, lpd::CirclePlane::kVertical);
    session.set_box({{-1.0, -1.0, -1.0}, {1.0, 1.0, 1.0}});
    const auto right_at = [&](double now_s, const lpd::BoxPoint& place) {
        session.set_place(place);
        return session.update(now_s, lpd::PixelOffset{}, lpd::PixelOffset{}).right_mps;
    };
    EXPECT_NEAR(right_at(10.1, {1.2, 0.0, 0.0}), -0.15, 1e-9);  // past the wall: back, at most
    EXPECT_NEAR(right_at(10.2, {-1.2, 0.0, 0.0}), 0.15, 1e-9);  // and from the other side
    EXPECT_NEAR(right_at(10.3, {5.0, 0.0, 0.0}), 0.0, 1e-3);    // that far outside isn't the drone
}

TEST(HoldSession, TheWallsReplaceTheFenceAroundHome) {
    // 1 m from home: past the fence, but inside the marked space.
    auto session = holding();
    session.set_box({{-2.0, -2.0, -2.0}, {2.0, 2.0, 2.0}});
    session.set_place(lpd::BoxPoint{1.0, 0.0, 0.0});
    for (double now_s = 10.0; now_s < 12.0; now_s += 0.1)
        session.update(now_s, lpd::PixelOffset{-200.0, 0.0}, lpd::PixelOffset{});
    EXPECT_TRUE(session.caution().empty()) << session.caution();
}

TEST(HoldSession, ThePathSwitchesTheLightJustBeforeItsPoints) {
    auto session = holding();
    session.update(10.0, lpd::PixelOffset{}, lpd::PixelOffset{});
    const auto path = lpd::path_from_text("0 0 0 0 0 0 0 0\n1 0 0 0 255 0 0 9\n3 0 0 0 0 0 0 0\n");
    ASSERT_TRUE(path && path->has_light());
    ASSERT_TRUE(session.start_path(10.0, *path)) << session.path_end();
    const auto light_at = [&](double now_s) {
        session.update(now_s, lpd::PixelOffset{}, lpd::PixelOffset{});
        return session.path_light();
    };
    EXPECT_TRUE(light_at(10.8).is_off());
    // A colour needs a moment to reach the light.
    EXPECT_EQ(light_at(10.98), (lpd::Rgbw{.r = 255, .w = 9}));
    EXPECT_TRUE(light_at(13.1).is_off());  // the path is done: dark
}

TEST(HoldSession, AStoppedPathSaysHowFarItCame) {
    auto session = holding();
    session.update(10.0, lpd::PixelOffset{}, lpd::PixelOffset{});
    // Waits at home for 20 s: nothing to fall behind on.
    const auto path = lpd::path_from_text("0 0 0 0 0 0 0 0\n20 0 0 0 0 0 0 0\n");
    ASSERT_TRUE(path && session.start_path(10.0, *path)) << session.path_end();
    for (double now_s = 10.0; now_s <= 18.0; now_s += 0.02)
        session.update(now_s, lpd::PixelOffset{}, lpd::PixelOffset{});
    session.stop_path();
    EXPECT_NEAR(session.path_time_s(), 8.0, 0.05);
    // And what is left of it can be flown from home.
    EXPECT_TRUE(session.start_path(18.0, lpd::rest_of(*path, session.path_time_s())))
        << session.path_end();
    EXPECT_EQ(session.stage(), lpd::HoldStage::kFollowing);
}

TEST(HoldSession, ThePathWaitsForADroneThatStaysBehind) {
    // The point goes 10 cm/s to the right for 5 s, but the drone stays at home.
    auto session = holding();
    session.update(10.0, lpd::PixelOffset{}, lpd::PixelOffset{});
    ASSERT_TRUE(session.start_path(10.0, *lpd::path_from_text("0 0 0 0\n5 0.5 0 0\n")));
    for (double now_s = 10.02; now_s < 17.0; now_s += 0.02)
        session.update(now_s, lpd::PixelOffset{}, lpd::PixelOffset{});
    EXPECT_EQ(session.stage(), lpd::HoldStage::kFollowing);  // by the clock it would be done
}
