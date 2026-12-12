#include <gtest/gtest.h>

#include <cmath>

#include "lpd/response_fit.hpp"
#include "lpd/sim_drone.hpp"

namespace {

// Pushes to the right and back, flown by a simulated drone, as a log sees it.
lpd::ResponseRun flown_by(const lpd::SimDroneParams& params, double seconds = 60.0) {
    constexpr double kStep_s = 0.02;
    lpd::SimDrone drone(params, {}, kStep_s);
    lpd::ResponseRun run;
    for (int i = 0; i < static_cast<int>(seconds / kStep_s); ++i) {
        const double time_s = kStep_s * i;
        const double command = std::fmod(time_s, 6.0) < 2.0   ? 0.15
                               : std::fmod(time_s, 6.0) < 4.0 ? -0.15
                                                              : 0.0;
        run.push_back({time_s, drone.position_m().x, command});
        drone.step({command, 0.0, 0.0});
    }
    return run;
}

}  // namespace

TEST(ResponseFit, FindsTheDelayAndResponseOfASimulatedDrone) {
    const auto fit = lpd::fit_response({flown_by(
        {.command_delay_s = 0.24, .response_time_s = 0.4, .drift_mps = {0.02, 0.0, 0.0}})});
    ASSERT_TRUE(fit.has_value());
    EXPECT_NEAR(fit->delay_s, 0.24, 0.05);
    EXPECT_NEAR(fit->response_s, 0.4, 0.05);
    EXPECT_NEAR(fit->gain, 1.0, 0.02);
    EXPECT_NEAR(fit->drift_mps, 0.02, 0.005);
    EXPECT_NEAR(fit->gust_mps, 0.0, 0.003);
    EXPECT_GT(fit->explained, 0.99);
}

TEST(ResponseFit, SeesHowStrongTheGustsAre) {
    // Ten minutes: a gust lasts about 2 s, so one minute has too few to measure them by.
    const auto fit = lpd::fit_response({flown_by({.command_delay_s = 0.2,
                                                  .response_time_s = 0.35,
                                                  .drift_mps = {},
                                                  .gust_mps = {0.03, 0.0, 0.0}},
                                                 600.0)});
    ASSERT_TRUE(fit.has_value());
    EXPECT_NEAR(fit->gust_mps, 0.03, 0.006);
    EXPECT_NEAR(fit->delay_s + fit->response_s, 0.55, 0.12);
}

TEST(ResponseFit, NeedsEnoughDataAndACommand) {
    EXPECT_FALSE(lpd::fit_response({}).has_value());
    lpd::ResponseRun still;
    for (int i = 0; i < 3000; ++i) still.push_back({0.02 * i, 0.001 * (i % 2), 0.0});
    EXPECT_FALSE(lpd::fit_response({still}).has_value());
}
