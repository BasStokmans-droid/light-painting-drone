#include <gtest/gtest.h>

#include "lpd/hold_session.hpp"

TEST(HoldSession, StartsHovering) {
    lpd::HoldSession session;
    EXPECT_EQ(session.stage(), lpd::HoldStage::kHovering);
    EXPECT_EQ(session.update(0.0, lpd::PixelOffset{}), 0.0);
}

TEST(HoldSession, NudgesRightThenSettles) {
    lpd::HoldSession session;
    session.start_nudge(0.0, {});
    EXPECT_EQ(session.update(1.0, lpd::PixelOffset{}), 0.15);
    EXPECT_EQ(session.update(2.0, lpd::PixelOffset{}), 0.0);
    EXPECT_EQ(session.stage(), lpd::HoldStage::kSettling);
}

TEST(HoldSession, HoldsAfterAGoodNudge) {
    lpd::HoldSession session;
    session.start_nudge(0.0, {});
    session.update(2.0, lpd::PixelOffset{});
    session.update(4.0, lpd::PixelOffset{-120.0, 3.0});  // 30 cm right showed as 120 px left
    EXPECT_EQ(session.stage(), lpd::HoldStage::kHolding);
    EXPECT_DOUBLE_EQ(session.scale()->px_per_m_right, -400.0);
    EXPECT_LT(session.update(4.2, lpd::PixelOffset{-120.0, 3.0}), 0.0);  // back to the left
}

TEST(HoldSession, RefusesAfterANudgeThatBarelyMoved) {
    lpd::HoldSession session;
    session.start_nudge(0.0, {});
    session.update(2.0, lpd::PixelOffset{});
    session.update(4.0, lpd::PixelOffset{-4.0, 1.0});
    EXPECT_EQ(session.stage(), lpd::HoldStage::kRefused);
    EXPECT_EQ(session.update(5.0, lpd::PixelOffset{-100.0, 0.0}), 0.0);
}

TEST(HoldSession, HoversWhenTheLedIsLost) {
    lpd::HoldSession session;
    session.start_nudge(0.0, {});
    session.update(2.0, lpd::PixelOffset{});
    session.update(4.0, lpd::PixelOffset{-120.0, 3.0});
    EXPECT_EQ(session.update(4.1, std::nullopt), 0.0);
}
