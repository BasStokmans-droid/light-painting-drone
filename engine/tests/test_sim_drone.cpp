#include <gtest/gtest.h>

#include "lpd/sim_drone.hpp"

namespace {

constexpr double kStepS = 0.01;

lpd::SimDroneParams calm_air() {
    lpd::SimDroneParams params;
    params.drift_mps = {};
    params.command_delay_s = 0.10;
    return params;
}

void fly(lpd::SimDrone& drone, const lpd::Vec3& command_mps, double seconds) {
    for (int i = 0; i < static_cast<int>(seconds / kStepS); ++i) drone.step(command_mps);
}

}  // namespace

TEST(SimDrone, StaysPutWithoutCommandOrDrift) {
    lpd::SimDrone drone(calm_air(), {0.0, 0.0, 1.0}, kStepS);
    fly(drone, {}, 2.0);
    EXPECT_EQ(drone.position_m(), (lpd::Vec3{0.0, 0.0, 1.0}));
}

TEST(SimDrone, CommandArrivesOnlyAfterTheDelay) {
    lpd::SimDrone drone(calm_air(), {}, kStepS);
    fly(drone, {1.0, 0.0, 0.0}, 0.05);  // half the 0.1 s delay
    EXPECT_EQ(drone.velocity_mps(), lpd::Vec3{});
    fly(drone, {1.0, 0.0, 0.0}, 0.10);
    EXPECT_GT(drone.velocity_mps().x, 0.0);
}

TEST(SimDrone, SpeedSettlesOnTheCommand) {
    lpd::SimDrone drone(calm_air(), {}, kStepS);
    fly(drone, {1.0, 0.0, 0.0}, 3.0);  // ten times the response time
    EXPECT_NEAR(drone.velocity_mps().x, 1.0, 1e-3);
}

TEST(SimDrone, CommandsAreLimitedToMaxSpeed) {
    lpd::SimDrone drone(calm_air(), {}, kStepS);
    fly(drone, {10.0, 0.0, 0.0}, 3.0);
    EXPECT_NEAR(drone.velocity_mps().x, calm_air().max_speed_mps, 1e-3);
}

TEST(SimDrone, DriftPushesItAway) {
    lpd::SimDroneParams params = calm_air();
    params.drift_mps = {0.1, 0.0, 0.0};
    lpd::SimDrone drone(params, {}, kStepS);
    fly(drone, {}, 1.0);
    EXPECT_NEAR(drone.position_m().x, 0.1, 1e-6);
}
