#include <gtest/gtest.h>

#include "lpd/jump_guard.hpp"

namespace {

// Checks a position and remembers it if it passed, as a caller without other checks would.
bool check(lpd::JumpGuard& guard, double now_s, double x_px, double y_px) {
    if (!guard.plausible(now_s, x_px, y_px)) return false;
    guard.trust(now_s, x_px, y_px);
    return true;
}

}  // namespace

TEST(JumpGuard, TrustsTheFirstPositionAndSmallMoves) {
    lpd::JumpGuard guard;
    EXPECT_TRUE(check(guard, 0.0, 500.0, 400.0));
    EXPECT_TRUE(check(guard, 0.02, 502.0, 401.0));
}

TEST(JumpGuard, RefusesAJumpToAnotherSpot) {
    // From the flight of 2026-12-03: 40 px up in one frame, then 90 px sideways.
    lpd::JumpGuard guard;
    check(guard, 0.0, 546.6, 480.2);
    EXPECT_FALSE(check(guard, 0.03, 545.5, 441.1));
    EXPECT_FALSE(check(guard, 0.12, 453.8, 454.9));
}

TEST(JumpGuard, TrustsTheMarkerAgainWhenItComesBack) {
    lpd::JumpGuard guard;
    check(guard, 0.0, 546.6, 480.2);
    check(guard, 0.03, 453.8, 454.9);  // refused
    EXPECT_TRUE(check(guard, 0.5, 547.0, 480.0));
}

TEST(JumpGuard, FindsADroneThatReallyDrifted) {
    // From the flight of 2026-12-03: not trusted for 5 s while the drone drifted 169 px.
    lpd::JumpGuard guard;
    check(guard, 0.0, 500.0, 400.0);
    EXPECT_FALSE(check(guard, 0.1, 540.0, 400.0));
    EXPECT_TRUE(check(guard, 2.0, 540.0, 400.0));
    lpd::JumpGuard later;
    check(later, 0.0, 500.0, 400.0);
    EXPECT_TRUE(check(later, 5.0, 500.0, 400.0 + 145.0));
}

TEST(JumpGuard, NeverAcceptsAFarSpotHoweverLongItWaits) {
    // From the same flight: after 11.7 s it accepted a spot 365 px away. Now 150 px is the limit.
    lpd::JumpGuard guard;
    check(guard, 0.0, 505.2, 472.4);
    EXPECT_FALSE(check(guard, 11.7, 157.1, 363.1));
    EXPECT_FALSE(check(guard, 60.0, 157.1, 363.1));
}

TEST(JumpGuard, OnlyRemembersWhatTheCallerTrusts) {
    // A position that passed this check but not the others (outside the fence) is not
    // remembered, so the real marker nearby is still trusted afterwards.
    lpd::JumpGuard guard;
    guard.trust(0.0, 500.0, 400.0);
    EXPECT_TRUE(guard.plausible(3.0, 640.0, 400.0));  // not trusted by the caller
    EXPECT_TRUE(guard.plausible(3.2, 505.0, 400.0));
}

TEST(JumpGuard, ResetTrustsTheNextPosition) {
    lpd::JumpGuard guard;
    guard.trust(0.0, 500.0, 400.0);
    guard.reset();
    EXPECT_TRUE(guard.plausible(0.02, 100.0, 100.0));
}
