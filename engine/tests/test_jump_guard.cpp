#include <gtest/gtest.h>

#include "lpd/jump_guard.hpp"

TEST(JumpGuard, TrustsTheFirstPositionAndSmallMoves) {
    lpd::JumpGuard guard;
    EXPECT_TRUE(guard.accept(0.0, 500.0, 400.0));
    EXPECT_TRUE(guard.accept(0.02, 502.0, 401.0));
}

TEST(JumpGuard, RefusesAJumpToAnotherSpot) {
    // From the flight of 2026-12-03: 40 px up in one frame, then 90 px sideways.
    lpd::JumpGuard guard;
    guard.accept(0.0, 546.6, 480.2);
    EXPECT_FALSE(guard.accept(0.03, 545.5, 441.1));
    EXPECT_FALSE(guard.accept(0.12, 453.8, 454.9));
}

TEST(JumpGuard, TrustsTheMarkerAgainWhenItComesBack) {
    lpd::JumpGuard guard;
    guard.accept(0.0, 546.6, 480.2);
    guard.accept(0.03, 453.8, 454.9);  // refused
    EXPECT_TRUE(guard.accept(0.5, 547.0, 480.0));
}

TEST(JumpGuard, FindsADroneThatReallyDrifted) {
    // Not trusted for 2 s while the drone drifted 40 px: 15 + 2 x 30 px is allowed by then.
    lpd::JumpGuard guard;
    guard.accept(0.0, 500.0, 400.0);
    EXPECT_FALSE(guard.accept(0.1, 540.0, 400.0));
    EXPECT_TRUE(guard.accept(2.0, 540.0, 400.0));
}
