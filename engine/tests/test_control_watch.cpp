#include <gtest/gtest.h>

#include "lpd/control_watch.hpp"

namespace {

// Runs the watch at 50 rounds a second from from_s to to_s; returns when it stopped, or -1.
double run(lpd::ControlWatch& watch, double from_s, double to_s, std::optional<bool> code_steers,
           bool front_sees, bool side_sees) {
    for (double t = from_s; t < to_s; t += 0.02)
        if (!watch.check(t, code_steers, front_sees, side_sees).empty()) return t;
    return -1.0;
}

}  // namespace

TEST(ControlWatch, KeepsSteeringWhileAllIsWell) {
    lpd::ControlWatch watch;
    watch.start(10.0);
    EXPECT_LT(run(watch, 10.0, 200.0, true, true, true), 0.0);
}

TEST(ControlWatch, ABlindSensorGivesTheDroneBackAfterFiveSeconds) {
    for (const bool front : {true, false}) {
        lpd::ControlWatch watch;
        watch.start(0.0);
        EXPECT_LT(run(watch, 0.0, 20.0, true, true, true), 0.0);
        EXPECT_NEAR(run(watch, 20.0, 40.0, true, !front, front), 25.0, 0.1);
    }
}

TEST(ControlWatch, AShortLossIsFine) {
    lpd::ControlWatch watch;
    watch.start(0.0);
    EXPECT_LT(run(watch, 0.0, 4.5, true, false, true), 0.0);
    EXPECT_LT(run(watch, 4.5, 5.0, true, true, true), 0.0);
    EXPECT_LT(run(watch, 5.0, 9.5, true, false, true), 0.0);
}

TEST(ControlWatch, SeesThatTheRemoteTookOver) {
    lpd::ControlWatch watch;
    watch.start(0.0);
    // The tablet needs a moment to switch: its first reports still say no.
    EXPECT_LT(run(watch, 0.0, 1.0, false, true, true), 0.0);
    EXPECT_LT(run(watch, 1.0, 5.0, true, true, true), 0.0);
    EXPECT_EQ(watch.check(5.0, false, true, true), "the remote took over");
}

TEST(ControlWatch, ASilentTabletIsNoticed) {
    lpd::ControlWatch watch;
    watch.start(0.0);  // the first flight of 2026-12-13: nobody at that address
    EXPECT_NEAR(run(watch, 0.0, 10.0, std::nullopt, true, true), 3.0, 0.1);
    watch.start(20.0);
    EXPECT_LT(run(watch, 20.0, 25.0, true, true, true), 0.0);
    EXPECT_NEAR(run(watch, 25.0, 40.0, std::nullopt, true, true), 28.0, 0.1);
}
