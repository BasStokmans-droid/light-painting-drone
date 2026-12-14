#include <gtest/gtest.h>

#include <cmath>
#include <iostream>
#include <utility>
#include <vector>

#include "lpd/flight_space.hpp"
#include "lpd/hold_session.hpp"
#include "lpd/real_room.hpp"
#include "lpd/rift_sim.hpp"

namespace {

// A real, crooked room, marked by flying to its corners on 2026-12-12, and that flight's
// calibration.
const std::vector<lpd::SpaceCorner> kRealRoom = *lpd::corners_from_text(
    "corner 900.3 793.7 415.7 807.2\ncorner 508.5 704.7 442.5 660.5\n"
    "corner 635.7 609 691.6 644\ncorner 912.1 636.4 847 766.9\n"
    "corner 1249.3 242.7 289.4 295.4\ncorner 394.1 243.9 444.5 352.1\n"
    "corner 662 304.2 731.5 354.6\ncorner 1041 338.5 891.4 373.1\n");
const lpd::Calibration kRealCalibration{.right = {-270.5},
                                        .up = {-221.5},
                                        .forward = lpd::AxisScale{-207.5},
                                        .side_up = lpd::AxisScale{-216.2}};

lpd::LedDetection at(double x_px, double y_px) { return {.x_px = x_px, .y_px = y_px}; }

// No gusts, noise or lost markers: the code's own error only.
lpd::RiftSimParams calm() {
    lpd::RiftSimParams params;
    params.drone.gust_mps = {};
    params.noise_px = 0.0;
    params.front_losses_per_s = params.side_losses_per_s = 0.0;
    return params;
}

// A simulated room around home, with every corner up to 8 cm out of place: home is closest to
// the left wall (60 cm), as in the flight that went wrong.
std::vector<lpd::SpaceCorner> crooked_room(const lpd::RiftSim& sim) {
    const std::vector<lpd::Vec3> corners_m{
        {-1.10, 0.72, -0.62}, {0.60, 0.65, -0.60}, {0.66, -0.92, -0.58}, {-1.05, -0.88, -0.65},
        {-1.14, 0.70, 0.92},  {0.63, 0.74, 0.98},  {0.60, -0.85, 1.00},  {-1.12, -0.94, 0.95}};
    std::vector<lpd::SpaceCorner> corners;
    for (const lpd::Vec3& corner_m : corners_m) corners.push_back(sim.corner_at(corner_m));
    return corners;
}

const lpd::Calibration kSimCalibration{.right = {-270.5},
                                       .up = {-318.2},
                                       .forward = lpd::AxisScale{-289.3},
                                       .side_up = lpd::AxisScale{-266.8}};

}  // namespace

TEST(FlightSpace, TheHomeThatWasRefusedWasInsideTheRealRoom) {
    // The home of 2026-12-12 at which the drone bounced against a wall that wasn't there.
    const auto space =
        lpd::space_around_home(kRealRoom, kRealCalibration, at(614.6, 519.6), at(553.3, 550.0));
    ASSERT_TRUE(space.has_value());
    EXPECT_NEAR(space->home.left, 0.84, 0.05);
    EXPECT_NEAR(space->home.up, 0.39, 0.05);
    EXPECT_TRUE(space->walls.contains({}, 0.15));
}

TEST(FlightSpace, EveryCornerIsWhereItWasMarked) {
    for (std::size_t i = 0; i < kRealRoom.size(); ++i) {
        const auto place = lpd::place_in_space(kRealRoom, kRealRoom[i].front, kRealRoom[i].side);
        ASSERT_TRUE(place.has_value());
        EXPECT_NEAR(place->left, i % 4 == 1 || i % 4 == 2 ? 1.0 : 0.0, 0.01);
        EXPECT_NEAR(place->back, i % 4 >= 2 ? 1.0 : 0.0, 0.01);
        EXPECT_NEAR(place->up, i >= 4 ? 1.0 : 0.0, 0.01);
    }
}

TEST(FlightSpace, MeasuresMetresFromHomeInASimulatedRoom) {
    const lpd::RiftSim sim(calm());
    const auto corners = crooked_room(sim);
    const auto home = sim.corner_at({});
    const auto space = lpd::space_around_home(corners, kSimCalibration, home.front, home.side);
    ASSERT_TRUE(space.has_value());
    for (const double x : {-0.6, -0.3, 0.0, 0.3})
        for (const double y : {-0.3, 0.0, 0.3})
            for (const double z : {-0.3, 0.0, 0.3}) {
                const auto seen = sim.corner_at({x, y, z});
                const auto place = lpd::place_in_space(corners, seen.front, seen.side);
                ASSERT_TRUE(place.has_value());
                const auto found = space->from_home(*place);
                // Within the 15 cm the drone keeps from every wall.
                EXPECT_NEAR(found.right_m, x, 0.12) << x << " " << y << " " << z;
                EXPECT_NEAR(found.forward_m, y, 0.12) << x << " " << y << " " << z;
                EXPECT_NEAR(found.up_m, z, 0.12) << x << " " << y << " " << z;
            }
}

TEST(FlightSpace, NamesTheNearestWall) {
    const lpd::FlightBox walls{{-1.0, -0.9, -0.8}, {0.6, 0.7, 1.0}};
    EXPECT_STREQ(lpd::nearest_wall(walls, {}).name, "left wall");
    EXPECT_DOUBLE_EQ(lpd::nearest_wall(walls, {}).distance_m, 0.6);
    EXPECT_STREQ(lpd::nearest_wall(walls, {0.0, 0.0, 0.9}).name, "ceiling");
}

TEST(FlightSpace, RefusesAMarkerThatDoesNotFitBothPictures) {
    // As if the side sensor followed a lamp, or was moved after marking.
    EXPECT_FALSE(lpd::place_in_space(kRealRoom, at(614.6, 519.6), at(553.3, 250.0)).has_value());
}

TEST(FlightSpace, RefusesCornersWithoutRoomBetweenThem) {
    auto corners = kRealRoom;
    corners.pop_back();
    EXPECT_FALSE(lpd::is_space(corners));
    auto flat = kRealRoom;  // the high round marked at the same height as the low one
    for (std::size_t i = 0; i < 4; ++i) flat[i + 4] = flat[i];
    EXPECT_FALSE(lpd::is_space(flat));
    auto crossed = kRealRoom;  // the high round in another order than the low one
    std::swap(crossed[5], crossed[7]);
    EXPECT_FALSE(lpd::is_space(crossed));
}

TEST(FlightSpace, SurvivesSavingAndRefusesAnIncompleteFile) {
    const auto loaded = lpd::corners_from_text(lpd::corners_to_text(kRealRoom));
    ASSERT_TRUE(loaded.has_value());
    EXPECT_DOUBLE_EQ(loaded->at(3).side.y_px, 766.9);
    EXPECT_FALSE(lpd::corners_from_text("corner 400 700 200 650\n").has_value());
    EXPECT_FALSE(lpd::corners_from_text("front_x_px 100 900\n").has_value());
}

// The whole flight as on 2026-12-12, simulated: calibrate, hold and fly the square, with home near
// the left wall of a crooked room.
TEST(FlightSpace, CalibratesAndFliesTheSquareNearAWallOfACrookedRoom) {
    lpd::RiftSim sim(calm());
    const auto corners = crooked_room(sim);
    const auto home = sim.corner_at({});
    lpd::HoldSession session({.with_side = true});
    session.set_calibration(kSimCalibration);
    const auto fly = [&](double seconds, lpd::HoldStage while_in) {
        for (const double end_s = sim.time_s() + seconds; sim.time_s() < end_s;) {
            const auto space =
                lpd::space_around_home(corners, *session.calibration(), home.front, home.side);
            ASSERT_TRUE(space.has_value());
            session.set_box(space->walls);
            const auto seen = sim.corner_at(sim.position_m());
            const auto place = lpd::place_in_space(corners, seen.front, seen.side);
            ASSERT_TRUE(place.has_value());
            session.set_place(space->from_home(*place));
            sim.step(session.update(sim.time_s(), sim.front(), sim.side()));
            if (session.stage() != while_in) return;
        }
    };
    session.take_control();
    fly(5.0, lpd::HoldStage::kHolding);
    ASSERT_TRUE(session.start_calibration(sim.time_s(), sim.front(), sim.side()));
    fly(120.0, lpd::HoldStage::kCalibrating);
    ASSERT_TRUE(session.calibrator().result().has_value()) << session.calibrator().failure();
    fly(5.0, lpd::HoldStage::kHolding);
    const auto square = lpd::path_from_text(
        "0 0 0 0\n2.5 0 0 0.2\n8.5 -0.4 0 0.2\n14.5 -0.4 0 -0.2\n20.5 0 0 -0.2\n24 0 0 0\n");
    ASSERT_TRUE(session.start_path(sim.time_s(), *square)) << session.path_end();
    fly(40.0, lpd::HoldStage::kFollowing);
    EXPECT_EQ(session.path_end(), "path done");
    EXPECT_LT(std::abs(sim.position_m().x), 0.1);
}

TEST(FlightSpace, TheCopiedRoomLooksLikeTheRealOne) {
    // Both simulated sensors see the corners where the real ones did.
    const lpd::RiftSim sim(lpd::room_of_12_dec().sensors());
    const auto corners_m = lpd::room_of_12_dec().corners_m;
    for (std::size_t i = 0; i < corners_m.size(); ++i) {
        const auto seen = sim.corner_at(corners_m[i]);  // from the middle of the picture
        EXPECT_NEAR(seen.front.x_px + 640.0, kRealRoom[i].front.x_px, 6.0) << "corner " << i + 1;
        EXPECT_NEAR(seen.front.y_px + 480.0, kRealRoom[i].front.y_px, 6.0) << "corner " << i + 1;
        EXPECT_NEAR(seen.side.x_px + 640.0, kRealRoom[i].side.x_px, 6.0) << "corner " << i + 1;
        EXPECT_NEAR(seen.side.y_px + 480.0, kRealRoom[i].side.y_px, 6.0) << "corner " << i + 1;
    }
}

TEST(FlightSpace, PutsThePathInTheMiddleOfTheSpace) {
    const auto square = *lpd::path_from_text("0 0 0 0\n2 0 0 0.2\n6 -0.4 0 0.2\n10 -0.4 0 -0.2\n");
    const auto space =
        lpd::space_around_home(kRealRoom, kRealCalibration, at(614.6, 519.6), at(553.3, 550.0));
    ASSERT_TRUE(space.has_value());
    const auto home = lpd::roomiest_home(kRealRoom, *space, square, 0.15);
    ASSERT_TRUE(home.has_value());
    const auto place = lpd::place_in_space(kRealRoom, home->front, home->side);
    ASSERT_TRUE(place.has_value());
    // The middle of the square, 20 cm right (seen from the front) of its start, is in the middle.
    EXPECT_NEAR(place->left - 0.2 / space->size.right_m, 0.5, 0.02);
    EXPECT_NEAR(place->back, 0.5, 0.05);
    EXPECT_NEAR(place->up, 0.5, 0.05);
    const auto too_big = *lpd::path_from_text("0 0 0 0\n30 -3 0 0\n");
    EXPECT_FALSE(lpd::roomiest_home(kRealRoom, *space, too_big, 0.15).has_value());
}

TEST(FlightSpace, ALevelLineStaysLevelThoughTheSensorsStandCrooked) {
    // In the copy of the real room the front sensor is tilted: without correcting for it, a line
    // of 60 cm to the left ends about 9 cm too high or low.
    lpd::RiftSimParams room = lpd::room_of_12_dec().sensors();
    room.drone.gust_mps = {};
    room.noise_px = 0.0;
    room.front_losses_per_s = room.side_losses_per_s = 0.0;
    lpd::RiftSim sim(room);
    lpd::HoldSession session({.with_side = true});
    session.take_control();
    ASSERT_TRUE(session.start_calibration(sim.time_s(), sim.front(), sim.side()));
    const auto fly = [&](double seconds, lpd::HoldStage while_in) {
        for (const double end_s = sim.time_s() + seconds;
             sim.time_s() < end_s && session.stage() == while_in;)
            sim.step(session.update(sim.time_s(), sim.front(), sim.side()));
    };
    fly(120.0, lpd::HoldStage::kCalibrating);
    ASSERT_TRUE(session.calibration().has_value()) << session.calibrator().failure();
    const auto again = lpd::calibration_from_text(lpd::calibration_to_text(*session.calibration()));
    ASSERT_TRUE(again.has_value());
    EXPECT_NEAR(again->leaks.right_in_up, session.calibration()->leaks.right_in_up, 0.01);
    fly(6.0, lpd::HoldStage::kHolding);
    ASSERT_TRUE(session.start_path(sim.time_s(),
                                   *lpd::path_from_text("0 0 0 0\n8 -0.6 0 0\n20 -0.6 0 0\n")))
        << session.path_end();
    const lpd::Vec3 from = sim.position_m();
    fly(18.0, lpd::HoldStage::kFollowing);
    const lpd::Vec3 to = sim.position_m();
    EXPECT_LT(to.x - from.x, -0.45);
    EXPECT_NEAR(to.z, from.z, 0.045);
    EXPECT_NEAR(to.y, from.y, 0.045);
}

// The corners of the room of 13 December, as its simulated sensors see them, knowing where they
// are.
std::vector<lpd::SpaceCorner> placed_corners() {
    const lpd::RealRoom room = lpd::room_of_13_dec();
    const lpd::RiftSim sim(room.sensors());
    const lpd::Calibration calibration = {.right = {-317.4}, .forward = lpd::AxisScale{-316.2}};
    std::vector<lpd::SpaceCorner> corners;
    for (const lpd::Vec3& at_m : room.corners_m) {
        corners.push_back(sim.corner_at(at_m));
        corners.back().at_m = at_m;
        corners.back().front_farther = lpd::front_farther(calibration, 728.1, at_m.y);
        corners.back().side_farther = lpd::side_farther(calibration, 728.1, at_m.x);
    }
    return corners;
}

TEST(FlightSpace, FindsTheMiddleOfAWall) {
    // Halfway along a wall is not halfway in the picture: the far half looks smaller. Without the
    // distances of the corners a drone at the middle of the left wall seems to have 9 cm to go.
    const auto corners = placed_corners();
    const auto& at = lpd::room_of_13_dec().corners_m;
    const lpd::Vec3 wall_m = (at[1] + at[2] + at[5] + at[6]) / 4.0;
    const auto seen = lpd::RiftSim(lpd::room_of_13_dec().sensors()).corner_at(wall_m);
    const auto place = lpd::place_in_space(corners, seen.front, seen.side);
    ASSERT_TRUE(place.has_value());
    EXPECT_NEAR(place->left, 1.0, 0.05);
    EXPECT_NEAR(place->back, 0.5, 0.05);
    EXPECT_NEAR(place->up, 0.5, 0.05);
}

TEST(FlightSpace, FillsASpaceWithSlantedWalls) {
    // As wide at the bottom as at the top, where this room has 40 cm more.
    const auto corners = placed_corners();
    const auto path =
        *lpd::path_from_text("0 0 0 0\n2 -0.2 0 0\n3 -0.2 0 0\n4 -0.2 0 -0.1\n6 0 0 -0.1\n");
    const auto fit = lpd::biggest_fit(corners, path, 0.15);
    ASSERT_TRUE(fit.has_value());
    EXPECT_GT(0.2 * fit->times, 0.9);
    const lpd::Show big = lpd::enlarged(path, fit->times);
    const auto home = lpd::place_in_space(corners, fit->home.front, fit->home.side);
    ASSERT_TRUE(home.has_value());
    // Every point of it is at least the margin from where the walls are at its own height.
    const auto& at = lpd::room_of_13_dec().corners_m;
    const auto spot = [&](double left, double back, double up) {
        const auto low = (at[0] * (1 - left) + at[1] * left) * (1 - back) +
                         (at[3] * (1 - left) + at[2] * left) * back;
        const auto high = (at[4] * (1 - left) + at[5] * left) * (1 - back) +
                          (at[7] * (1 - left) + at[6] * left) * back;
        return low * (1 - up) + high * up;
    };
    const lpd::Vec3 home_m = spot(home->left, home->back, home->up);
    for (const lpd::Waypoint& point : big.waypoints) {
        const lpd::Vec3 place_m = home_m + point.position_m;
        const double up =
            (place_m.z - spot(0.5, 0.5, 0.0).z) / (spot(0.5, 0.5, 1.0).z - spot(0.5, 0.5, 0.0).z);
        EXPECT_GT(place_m.x - spot(0.0, home->back, up).x, 0.13);
        EXPECT_GT(spot(1.0, home->back, up).x - place_m.x, 0.13);
    }
    // As fast as before, and the second of waiting stays a second.
    EXPECT_NEAR(big.waypoints[1].time_s, 2.0 * fit->times, 1e-9);
    EXPECT_NEAR(big.waypoints[2].time_s - big.waypoints[1].time_s, 1.0, 1e-9);
}

TEST(FlightSpace, ALineTowardsTheFrontSensorStaysLevel) {
    // In the room of 13 December, from home at the front and high: a line of 1 m to the back. Close
    // to the front sensor the height looks bigger. Without correcting for that, and without taking
    // the calibration along to the new home, the line ends 12 cm or more too high or low.
    lpd::RiftSimParams room = lpd::room_of_13_dec().sensors();
    room.start_m = {};
    room.drone.gust_mps = {};
    room.noise_px = 0.0;
    room.front_losses_per_s = room.side_losses_per_s = 0.0;
    lpd::RiftSim sim(room);
    lpd::HoldSession session({.with_side = true, .focal_px = 728.1});
    lpd::PixelOffset front_home;
    lpd::PixelOffset side_home;
    const auto from = [](const std::optional<lpd::PixelOffset>& seen,
                         const lpd::PixelOffset& home) {
        return lpd::PixelOffset{seen->x_px - home.x_px, seen->y_px - home.y_px};
    };
    const auto fly = [&](double seconds, lpd::HoldStage while_in) {
        for (const double end_s = sim.time_s() + seconds;
             sim.time_s() < end_s && session.stage() == while_in;)
            sim.step(session.update(sim.time_s(), from(sim.front(), front_home),
                                    from(sim.side(), side_home)));
    };
    session.take_control();
    ASSERT_TRUE(session.start_calibration(sim.time_s(), sim.front(), sim.side()));
    fly(120.0, lpd::HoldStage::kCalibrating);
    ASSERT_TRUE(session.calibrator().result().has_value()) << session.calibrator().failure();
    const auto corner = sim.corner_at({0.0, 0.5, 0.35});
    const auto middle = sim.corner_at({});
    front_home = {corner.front.x_px - middle.front.x_px, corner.front.y_px - middle.front.y_px};
    side_home = {corner.side.x_px - middle.side.x_px, corner.side.y_px - middle.side.y_px};
    session.home_moved(front_home, side_home);
    fly(15.0, lpd::HoldStage::kHolding);
    const lpd::Vec3 start = sim.position_m();
    ASSERT_TRUE(
        session.start_path(sim.time_s(), *lpd::path_from_text("0 0 0 0\n10 0 -1 0\n30 0 -1 0\n")))
        << session.path_end();
    fly(28.0, lpd::HoldStage::kFollowing);
    const lpd::Vec3 end = sim.position_m();
    EXPECT_NEAR(end.y - start.y, -1.0, 0.12);
    EXPECT_NEAR(end.z, start.z, 0.06);
    EXPECT_NEAR(end.x, start.x, 0.06);
    std::cout << "moved " << end.x - start.x << " " << end.y - start.y << " " << end.z - start.z
              << "\n";
}

TEST(FlightSpace, ADriftingDroneStillCalibratesAndHoldsHome) {
    // As on 2026-12-13: while the code steered, the drone drifted 5 cm/s to its left. Holding home
    // it stayed 7 cm beside it, and every calibration was refused: left went twice as far as right.
    const auto try_it = [](double learn_per_s2) {
        lpd::RiftSimParams room = lpd::room_of_13_dec().sensors();
        room.start_m = {};
        room.drone.gust_mps = {};
        room.drone.drift_mps = {-0.055, 0.0, 0.0};
        room.noise_px = 0.0;
        room.front_losses_per_s = room.side_losses_per_s = 0.0;
        lpd::RiftSim sim(room);
        lpd::HoldSession session({.learn_per_s2 = learn_per_s2, .with_side = true});
        session.set_calibration(kRealCalibration);
        session.take_control();
        const auto home_front = *sim.front();
        const auto home_side = *sim.side();
        const auto fly = [&](double seconds) {
            for (const double end_s = sim.time_s() + seconds; sim.time_s() < end_s;)
                sim.step(session.update(sim.time_s(),
                                        lpd::PixelOffset{sim.front()->x_px - home_front.x_px,
                                                         sim.front()->y_px - home_front.y_px},
                                        lpd::PixelOffset{sim.side()->x_px - home_side.x_px,
                                                         sim.side()->y_px - home_side.y_px}));
        };
        fly(30.0);
        const double off_m = std::abs(sim.position_m().x);
        EXPECT_TRUE(
            session.start_calibration(sim.time_s(), lpd::PixelOffset{}, lpd::PixelOffset{}));
        fly(60.0);
        return std::pair{off_m, session.calibrator().result().has_value()};
    };
    const auto [off_before_m, calibrated_before] = try_it(0.0);
    EXPECT_GT(off_before_m, 0.05);
    EXPECT_FALSE(calibrated_before);
    const auto [off_m, calibrated] = try_it(lpd::HoldSessionParams{}.learn_per_s2);
    EXPECT_LT(off_m, 0.015);
    EXPECT_TRUE(calibrated);
}

TEST(FlightSpace, WithTheFrontSensorBlindTheSideSensorKeepsTheHeight) {
    // As on 2026-12-13: the front sensor lost the marker for good while holding home, and the
    // drone rose 29 cm while the side sensor watched.
    lpd::RiftSimParams room = lpd::room_of_13_dec().sensors();
    room.start_m = {};
    room.drone.gust_mps = {};
    room.drone.drift_mps = {0.0, 0.0, 0.04};
    room.noise_px = 0.0;
    room.front_losses_per_s = room.side_losses_per_s = 0.0;
    lpd::RiftSim sim(room);
    lpd::HoldSession session({.with_side = true});
    session.set_calibration(kRealCalibration);
    session.take_control();
    const auto home_side = *sim.side();
    while (sim.time_s() < 20.0)
        sim.step(session.update(sim.time_s(), std::nullopt,
                                lpd::PixelOffset{sim.side()->x_px - home_side.x_px,
                                                 sim.side()->y_px - home_side.y_px}));
    EXPECT_LT(std::abs(sim.position_m().z), 0.06);
}

TEST(FlightSpace, APathThatStoppedGoesOnWhereItStopped) {
    constexpr lpd::Rgbw kRed{.r = 255};
    // 1 m to the left in 10 s, dark, and then 1 m up in 10 s with the light on.
    const lpd::Show path{{{0.0, {}, lpd::kLedOff},
                          {10.0, {-1.0, 0.0, 0.0}, kRed},
                          {20.0, {-1.0, 0.0, 1.0}, lpd::kLedOff}}};
    const lpd::Show rest = lpd::rest_of(path, 15.5);  // stopped halfway up, half a second later
    EXPECT_EQ(lpd::length(rest.waypoints.front().position_m), 0.0);  // from home
    const lpd::Waypoint& join = rest.waypoints[2];
    EXPECT_NEAR(join.position_m.x, -1.0, 1e-9);
    EXPECT_NEAR(join.position_m.z, 0.5, 1e-9);
    EXPECT_TRUE(lpd::sample(rest, join.time_s - 0.01).color.is_off());  // dark on the way
    EXPECT_EQ(lpd::sample(rest, join.time_s + 0.01).color.r, 255);
    EXPECT_NEAR(rest.duration_s() - join.time_s, 5.0, 1e-9);  // as fast as before
    EXPECT_NEAR(rest.waypoints.back().position_m.z, 1.0, 1e-9);
}

TEST(FlightSpace, TheNoseMayPointAtTheSideSensor) {
    // The real room with the drone turned a quarter to its left: the sensors swap roles, and the
    // one beside it is now on its right. What was forward is right, what was left is forward.
    const auto turned = [](const lpd::Vec3& v) { return lpd::Vec3{v.y, -v.x, v.z}; };
    const auto turned_camera = [&](lpd::SimCamera camera) {
        camera.position_m = turned(camera.position_m);
        camera.look = turned(camera.look);
        camera.image_right = turned(camera.image_right);
        camera.image_down = turned(camera.image_down);
        return camera;
    };
    const lpd::RealRoom room = lpd::room_of_13_dec();
    lpd::RiftSimParams sensors = room.sensors();
    sensors.front_camera = turned_camera(room.side);
    sensors.side_camera = turned_camera(room.front);
    sensors.front_losses_per_s = sensors.side_losses_per_s = 0.0;
    sensors.drone.gust_mps = {};
    lpd::RiftSim sim(sensors);
    lpd::HoldSession session({.with_side = true, .focal_px = 728.1});
    session.take_control();
    ASSERT_TRUE(session.start_calibration(sim.time_s(), sim.front(), sim.side()));
    const auto fly = [&](double seconds, lpd::HoldStage while_in) {
        for (const double end_s = sim.time_s() + seconds;
             sim.time_s() < end_s && session.stage() == while_in;)
            sim.step(session.update(sim.time_s(), sim.front(), sim.side()));
    };
    fly(120.0, lpd::HoldStage::kCalibrating);
    ASSERT_TRUE(session.calibration().has_value()) << session.calibrator().failure();
    EXPECT_LT(session.calibration()->right.px_per_m, 0.0);
    EXPECT_GT(session.calibration()->forward->px_per_m, 0.0);
    fly(6.0, lpd::HoldStage::kHolding);
    ASSERT_TRUE(session.start_path(
        sim.time_s(),
        *lpd::path_from_text("0 0 0 0\n8 -0.5 0 0\n16 -0.5 -0.3 0\n26 -0.5 -0.3 0\n")))
        << session.path_end();
    const lpd::Vec3 from = sim.position_m();
    fly(25.0, lpd::HoldStage::kFollowing);
    const lpd::Vec3 to = sim.position_m();
    EXPECT_NEAR(to.x - from.x, -0.5, 0.08);
    EXPECT_NEAR(to.y - from.y, -0.3, 0.08);
    EXPECT_NEAR(to.z, from.z, 0.05);
}

TEST(FlightSpace, ShrinksAPathUntilItStaysFarEnoughFromTheWalls) {
    const lpd::FlightBox walls{.min = {-0.5, -0.5, -0.5}, .max = {0.5, 0.5, 0.5}};
    // 42 cm back, with 10 cm to keep: 2 cm too far.
    const auto path = *lpd::path_from_text("0 0 0 0\n5 0 -0.42 0\n");
    const double back_m = lpd::shrunk_to_fit(path, walls, 0.10).waypoints.back().position_m.y;
    EXPECT_GE(back_m, -0.40);
    EXPECT_LT(back_m, -0.38);
    // One that fits stays as it is.
    const auto small = *lpd::path_from_text("0 0 0 0\n5 0 -0.39 0\n");
    EXPECT_EQ(lpd::shrunk_to_fit(small, walls, 0.10).waypoints.back().position_m.y, -0.39);
}
