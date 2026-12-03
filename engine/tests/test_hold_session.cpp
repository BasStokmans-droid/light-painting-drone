#include <gtest/gtest.h>

#include <numbers>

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

namespace {

// A session with a side camera, after good right and up nudges, at 8 s. The side camera saw the
// up nudge as 60 px up and hardly any sideways movement.
lpd::HoldSession after_right_and_up_with_side_camera() {
    lpd::HoldSession session(lpd::HoldSessionParams{.with_forward = true});
    session.start_nudge(0.0, {});
    session.update(2.0, lpd::PixelOffset{}, lpd::PixelOffset{});
    session.update(4.0, lpd::PixelOffset{-120.0, 3.0}, lpd::PixelOffset{2.0, 1.0});
    session.update(6.0, lpd::PixelOffset{-120.0, 3.0}, lpd::PixelOffset{2.0, 1.0});
    session.update(8.0, lpd::PixelOffset{-118.0, -87.0}, lpd::PixelOffset{3.0, -60.0});
    return session;
}

// Then the forward nudge: 2 s forward, and at 12 s settled, with the given positions.
void nudge_forward(lpd::HoldSession& session, lpd::PixelOffset front, lpd::PixelOffset side) {
    session.update(10.0, lpd::PixelOffset{-118.0, -87.0}, lpd::PixelOffset{3.0, -60.0});
    session.update(12.0, front, side);
}

}  // namespace

TEST(HoldSession, WithASideCameraItAlsoNudgesForward) {
    auto session = after_right_and_up_with_side_camera();
    EXPECT_EQ(session.stage(), lpd::HoldStage::kNudgingForward);
    const auto command =
        session.update(9.0, lpd::PixelOffset{-118.0, -87.0}, lpd::PixelOffset{3.0, -60.0});
    EXPECT_EQ(command.forward_mps, 0.15);
    EXPECT_EQ(command.right_mps, 0.0);
}

TEST(HoldSession, HoldsInEveryDirectionAfterThreeGoodNudges) {
    auto session = after_right_and_up_with_side_camera();
    // 30 cm forward showed as 150 px left in the side camera; the front camera saw 3 px sideways.
    nudge_forward(session, {-115.0, -87.0}, {-147.0, -58.0});
    EXPECT_EQ(session.stage(), lpd::HoldStage::kHolding);
    EXPECT_DOUBLE_EQ(session.forward_scale()->px_per_m, -500.0);
    const auto command =
        session.update(12.1, lpd::PixelOffset{-115.0, -87.0}, lpd::PixelOffset{-147.0, -58.0});
    EXPECT_LT(command.forward_mps, 0.0);  // 30 cm forward of home: back
    EXPECT_LT(command.right_mps, 0.0);
    EXPECT_LT(command.up_mps, 0.0);
}

TEST(HoldSession, RefusesAForwardNudgeTheSideCameraBarelySaw) {
    auto session = after_right_and_up_with_side_camera();
    nudge_forward(session, {-118.0, -87.0}, {5.0, -59.0});
    EXPECT_EQ(session.stage(), lpd::HoldStage::kRefused);
}

TEST(HoldSession, RefusesAForwardNudgeThatWentSideways) {
    auto session = after_right_and_up_with_side_camera();
    // The front camera saw 100 px sideways, more than the 40 px the side camera saw forward.
    nudge_forward(session, {-218.0, -87.0}, {-37.0, -60.0});
    EXPECT_EQ(session.stage(), lpd::HoldStage::kRefused);
}

TEST(HoldSession, LosingTheSideViewOnlyStopsForwardAndBack) {
    auto session = after_right_and_up_with_side_camera();
    nudge_forward(session, {-115.0, -87.0}, {-147.0, -58.0});
    const auto command = session.update(12.1, lpd::PixelOffset{-115.0, -87.0}, std::nullopt);
    EXPECT_EQ(command.forward_mps, 0.0);
    EXPECT_LT(command.right_mps, 0.0);  // the front camera still sees it, so it still steers
}

namespace {

// A session holding home with the front camera only, from 8 s on: right is -400 px/m, up is
// -300 px/m.
lpd::HoldSession holding_front_only() {
    lpd::HoldSession session;
    nudge_right(session);
    session.update(6.0, lpd::PixelOffset{-120.0, 3.0});
    session.update(8.0, lpd::PixelOffset{-118.0, -87.0});
    return session;
}

}  // namespace

TEST(HoldSession, CirclesOnlyFromHolding) {
    lpd::HoldSession session;
    EXPECT_FALSE(session.start_circle(0.0, lpd::CirclePlane::kVertical));
    EXPECT_EQ(session.stage(), lpd::HoldStage::kHovering);
}

TEST(HoldSession, FollowsAnUprightCircle) {
    auto session = holding_front_only();
    ASSERT_TRUE(session.start_circle(10.0, lpd::CirclePlane::kVertical));
    EXPECT_EQ(session.stage(), lpd::HoldStage::kCircling);
    // 7 s in, the point is a quarter of the way round: 30 cm left and 30 cm up, moving left at
    // full speed. The drone is exactly there (left is +x and up is -y in the picture), so it only
    // needs the point's own speed.
    const auto command = session.update(17.0, lpd::PixelOffset{120.0, -90.0});
    EXPECT_NEAR(command.right_mps, -0.3 * 2.0 * std::numbers::pi / 20.0, 1e-9);
    EXPECT_NEAR(command.up_mps, 0.0, 1e-9);
    EXPECT_EQ(command.forward_mps, 0.0);
}

TEST(HoldSession, AFlatCircleNeedsTheSideCamera) {
    auto session = holding_front_only();
    EXPECT_FALSE(session.start_circle(10.0, lpd::CirclePlane::kHorizontal));
    EXPECT_EQ(session.stage(), lpd::HoldStage::kHolding);
}

TEST(HoldSession, FollowsAFlatCircleWithTheSideCamera) {
    auto session = after_right_and_up_with_side_camera();
    nudge_forward(session, {-115.0, -87.0}, {-147.0, -58.0});
    ASSERT_TRUE(session.start_circle(20.0, lpd::CirclePlane::kHorizontal));
    // A quarter round: 30 cm left (120 px right in the front camera) and 30 cm forward (150 px
    // left in the side camera), at home height.
    const auto command =
        session.update(27.0, lpd::PixelOffset{120.0, 0.0}, lpd::PixelOffset{-150.0, 0.0});
    EXPECT_NEAR(command.right_mps, -0.3 * 2.0 * std::numbers::pi / 20.0, 1e-9);
    EXPECT_NEAR(command.forward_mps, 0.0, 1e-9);
    EXPECT_EQ(command.up_mps, 0.0);  // holding height
}

TEST(HoldSession, LosingTheLedStopsTheCircle) {
    auto session = holding_front_only();
    session.start_circle(10.0, lpd::CirclePlane::kVertical);
    session.update(12.0, std::nullopt);
    EXPECT_EQ(session.stage(), lpd::HoldStage::kHolding);
}

TEST(HoldSession, HoldsAgainAfterOneLap) {
    auto session = holding_front_only();
    session.start_circle(10.0, lpd::CirclePlane::kVertical);
    session.update(33.9, lpd::PixelOffset{});
    EXPECT_EQ(session.stage(), lpd::HoldStage::kCircling);
    session.update(34.1, lpd::PixelOffset{});
    EXPECT_EQ(session.stage(), lpd::HoldStage::kHolding);
}

TEST(HoldSession, StopCircleHoldsHome) {
    auto session = holding_front_only();
    session.start_circle(10.0, lpd::CirclePlane::kVertical);
    session.stop_circle();
    EXPECT_EQ(session.stage(), lpd::HoldStage::kHolding);
}
