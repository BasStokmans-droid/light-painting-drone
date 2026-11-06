#include <gtest/gtest.h>

#include "lpd/controller.hpp"

TEST(Controller, OnThePlanItFliesThePlannedVelocity) {
    const lpd::ControllerParams params;
    const lpd::Vec3 here{1.0, 0.0, 1.0};
    EXPECT_EQ(lpd::velocity_command(params, here, {0.5, 0.0, 0.0}, here),
              (lpd::Vec3{0.5, 0.0, 0.0}));
}

TEST(Controller, SteersBackTowardThePlan) {
    const lpd::ControllerParams params{.gain_per_s = 2.0, .max_speed_mps = 5.0};
    // The drone is 0.1 m left of where it should be, so it gets 0.2 m/s to the right.
    const auto command = lpd::velocity_command(params, {0.0, 0.0, 1.0}, {}, {-0.1, 0.0, 1.0});
    EXPECT_NEAR(command.x, 0.2, 1e-12);
}

TEST(Controller, NeverCommandsMoreThanMaxSpeed) {
    const lpd::ControllerParams params{.gain_per_s = 2.0, .max_speed_mps = 1.0};
    const auto command = lpd::velocity_command(params, {10.0, 0.0, 0.0}, {}, {});
    EXPECT_NEAR(lpd::length(command), 1.0, 1e-12);
}
