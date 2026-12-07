#include <gtest/gtest.h>

#include <cmath>
#include <deque>
#include <functional>

#include "lpd/dark_predictor.hpp"
#include "lpd/sim_drone.hpp"

namespace {

// What happened when the LED came back after a dark stretch, in pixels.
struct Reacquire {
    double guess_error_px = 0.0;      // the predictor's guess against what the camera saw
    double last_seen_error_px = 0.0;  // just keeping the last position seen, for comparison
};

// Flies the simulated drone for 3 s with the given sideways command, watched by a camera with
// 0.14 s of delay at -400 px per metre. The LED is dark from 1.5 s to 2.5 s.
Reacquire fly_through_the_dark(const lpd::SimDroneParams& drone_params,
                               const std::function<double(double)>& command_mps, bool jitter) {
    const double dt = 0.02;
    const double px_per_m = -400.0;
    lpd::SimDrone drone(drone_params, {}, dt);
    std::deque<double> camera(7, 0.0);
    lpd::DarkPredictor predictor;
    double last_seen_px = 0.0;
    for (int step = 0; step <= 150; ++step) {
        const double t = step * dt;
        const double command = command_mps(t);
        drone.step({command, 0.0, 0.0});
        camera.push_back(px_per_m * drone.position_m().x);
        double seen_px = camera.front();
        camera.pop_front();
        if (jitter) seen_px += step % 2 == 0 ? 1.0 : -1.0;  // the tracker's position wobbles
        const lpd::PixelVelocity command_px_s{command * px_per_m, 0.0};
        if (t >= 2.5) {  // back in view: how good was the guess?
            predictor.update(t, std::nullopt, command_px_s);
            return {.guess_error_px = std::abs(predictor.position()->x_px - seen_px),
                    .last_seen_error_px = std::abs(last_seen_px - seen_px)};
        }
        const bool dark = t >= 1.5;
        predictor.update(t, dark ? std::nullopt : std::optional{lpd::PixelOffset{seen_px, 0.0}},
                         command_px_s);
        if (!dark) last_seen_px = seen_px;
    }
    return {};
}

double steady_right(double) { return 0.15; }

// Right until 1.8 s, in the dark, then back left: like moving to the start of the next stroke.
double turn_in_the_dark(double t) { return t < 1.8 ? 0.15 : -0.15; }

}  // namespace

TEST(DarkPredictor, GuessesNothingBeforeItHasSeenTheLed) {
    lpd::DarkPredictor predictor;
    predictor.update(0.0, std::nullopt, {});
    EXPECT_FALSE(predictor.position().has_value());
}

TEST(DarkPredictor, ShowsWhatTheCameraSees) {
    lpd::DarkPredictor predictor;
    predictor.update(0.0, lpd::PixelOffset{12.0, -3.0}, {});
    EXPECT_FALSE(predictor.guessing());
    EXPECT_DOUBLE_EQ(predictor.position()->x_px, 12.0);
}

TEST(DarkPredictor, FollowsADroneThatKeepsMovingInTheDark) {
    const auto result = fly_through_the_dark({.drift_mps = {}}, steady_right, false);
    EXPECT_GT(result.last_seen_error_px, 50.0);  // 0.15 m/s for 1 s is 60 px
    EXPECT_LT(result.guess_error_px, 5.0);
}

TEST(DarkPredictor, FollowsATurnInTheDarkFromTheCommands) {
    const auto result = fly_through_the_dark({.drift_mps = {}}, turn_in_the_dark, false);
    EXPECT_LT(result.guess_error_px, 5.0);
}

TEST(DarkPredictor, StaysCloseWhenTheDroneIsSlowerThanAssumedAndTheTrackerWobbles) {
    const lpd::SimDroneParams sluggish{
        .command_delay_s = 0.25, .response_time_s = 0.5, .drift_mps = {0.03, 0.0, 0.0}};
    const auto result = fly_through_the_dark(sluggish, turn_in_the_dark, true);
    // A model that is wrong on purpose: the guess is off by about 25 px (6 cm), but keeping the
    // last position seen would be off by about 60. The claim is "clearly better", not "exact".
    EXPECT_LT(result.guess_error_px, result.last_seen_error_px / 2.0);
}
