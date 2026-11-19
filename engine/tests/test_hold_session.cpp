#include <gtest/gtest.h>

#include "lpd/hold_session.hpp"

namespace {

// Plays a good nudge to the right: from home, 30 cm right showed as 120 px left in the picture.
void nudge_right(lpd::HoldSession& session) {
    session.start_nudge(0.0, {});
    session.update(2.0, lpd::PixelOffset{});
    session.update(4.0, lpd::PixelOffset{-120.0, 3.0});
}

}  // namespace

TEST(HoldSession, StartsHovering) {
    lpd::HoldSession session;
    EXPECT_EQ(session.stage(), lpd::HoldStage::kHovering);
    const auto command = session.update(0.0, lpd::PixelOffset{});
    EXPECT_EQ(command.right_mps, 0.0);
    EXPECT_EQ(command.up_mps, 0.0);
}

TEST(HoldSession, NudgesRightThenSettles) {
    lpd::HoldSession session;
    session.start_nudge(0.0, {});
    EXPECT_EQ(session.update(1.0, lpd::PixelOffset{}).right_mps, 0.15);
    EXPECT_EQ(session.update(2.0, lpd::PixelOffset{}).right_mps, 0.0);
    EXPECT_EQ(session.stage(), lpd::HoldStage::kSettlingRight);
}

TEST(HoldSession, AfterAGoodRightNudgeItNudgesUp) {
    lpd::HoldSession session;
    nudge_right(session);
    EXPECT_EQ(session.stage(), lpd::HoldStage::kNudgingUp);
    EXPECT_DOUBLE_EQ(session.right_scale()->px_per_m, -400.0);
    EXPECT_EQ(session.update(5.0, lpd::PixelOffset{-120.0, 3.0}).up_mps, 0.15);
}

TEST(HoldSession, HoldsAfterTwoGoodNudges) {
    lpd::HoldSession session;
    nudge_right(session);
    session.update(6.0, lpd::PixelOffset{-120.0, 3.0});
    session.update(8.0, lpd::PixelOffset{-118.0, -87.0});  // 30 cm up showed as 90 px up
    EXPECT_EQ(session.stage(), lpd::HoldStage::kHolding);
    EXPECT_DOUBLE_EQ(session.up_scale()->px_per_m, -300.0);
    // Now 30 cm right of home and 30 cm above it: steer left and down.
    const auto command = session.update(8.1, lpd::PixelOffset{-118.0, -87.0});
    EXPECT_LT(command.right_mps, 0.0);
    EXPECT_LT(command.up_mps, 0.0);
}

TEST(HoldSession, RefusesAfterARightNudgeThatBarelyMoved) {
    lpd::HoldSession session;
    session.start_nudge(0.0, {});
    session.update(2.0, lpd::PixelOffset{});
    session.update(4.0, lpd::PixelOffset{-4.0, 1.0});
    EXPECT_EQ(session.stage(), lpd::HoldStage::kRefused);
    EXPECT_EQ(session.update(5.0, lpd::PixelOffset{-100.0, 0.0}).right_mps, 0.0);
}

TEST(HoldSession, RefusesAnUpNudgeThatMovedSideways) {
    lpd::HoldSession session;
    nudge_right(session);
    session.update(6.0, lpd::PixelOffset{-120.0, 3.0});
    session.update(8.0, lpd::PixelOffset{-60.0, 0.0});
    EXPECT_EQ(session.stage(), lpd::HoldStage::kRefused);
}

TEST(HoldSession, HoversWhenTheLedIsLost) {
    lpd::HoldSession session;
    nudge_right(session);
    session.update(6.0, lpd::PixelOffset{-120.0, 3.0});
    session.update(8.0, lpd::PixelOffset{-118.0, -87.0});
    const auto command = session.update(8.1, std::nullopt);
    EXPECT_EQ(command.right_mps, 0.0);
    EXPECT_EQ(command.up_mps, 0.0);
}
