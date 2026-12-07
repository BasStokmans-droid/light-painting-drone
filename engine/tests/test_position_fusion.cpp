#include <gtest/gtest.h>

#include "lpd/position_fusion.hpp"

namespace {

// The LED sits 20 px right of and 10 px above the drone's centre. Plays `frames` frames in which
// the camera sees both, with the drone at (500, 300).
lpd::PositionFusion seen_together(int frames) {
    lpd::PositionFusion fusion;
    for (int i = 0; i < frames; ++i)
        fusion.update(lpd::PixelOffset{520.0, 290.0}, {{500.0, 300.0}});
    return fusion;
}

}  // namespace

TEST(PositionFusion, UsesTheLedWhenItIsSeen) {
    lpd::PositionFusion fusion;
    const auto position = fusion.update(lpd::PixelOffset{100.0, 50.0}, {{80.0, 60.0}});
    ASSERT_TRUE(position.has_value());
    EXPECT_EQ(position->source, lpd::PositionSource::kLed);
    EXPECT_DOUBLE_EQ(position->point.x_px, 100.0);
}

TEST(PositionFusion, LearnsWhereTheLedSitsOnTheDrone) {
    const auto fusion = seen_together(20);
    ASSERT_TRUE(fusion.led_offset().has_value());
    EXPECT_NEAR(fusion.led_offset()->x_px, 20.0, 1e-9);
    EXPECT_NEAR(fusion.led_offset()->y_px, -10.0, 1e-9);
}

TEST(PositionFusion, WithTheLedOutTheDroneStandsInWithoutAJump) {
    auto fusion = seen_together(20);
    // LED out; the drone has moved 5 px right. The answer is where its LED would be.
    const auto position = fusion.update(std::nullopt, {{505.0, 300.0}});
    ASSERT_TRUE(position.has_value());
    EXPECT_EQ(position->source, lpd::PositionSource::kDrone);
    EXPECT_NEAR(position->point.x_px, 525.0, 1e-9);
    EXPECT_NEAR(position->point.y_px, 290.0, 1e-9);
}

TEST(PositionFusion, DoesNotTrustTheDroneBeforeTheOffsetIsLearned) {
    auto fusion = seen_together(3);
    EXPECT_FALSE(fusion.update(std::nullopt, {{500.0, 300.0}}).has_value());
}

TEST(PositionFusion, IgnoresOtherMovingThingsFarAway) {
    auto fusion = seen_together(20);
    // A hand moves at the edge of the picture: too far from where the drone was.
    EXPECT_FALSE(fusion.update(std::nullopt, {{100.0, 600.0}}).has_value());
}

TEST(PositionFusion, PicksTheCandidateClosestToTheDrone) {
    auto fusion = seen_together(20);
    const auto position = fusion.update(std::nullopt, {{100.0, 600.0}, {498.0, 302.0}});
    ASSERT_TRUE(position.has_value());
    EXPECT_NEAR(position->point.x_px, 518.0, 1e-9);
}

TEST(PositionFusion, GivesUpAfterStandingInForTooLong) {
    auto fusion = seen_together(20);
    for (int i = 0; i < 60; ++i) EXPECT_TRUE(fusion.update(std::nullopt, {{500.0, 300.0}}));
    EXPECT_FALSE(fusion.update(std::nullopt, {{500.0, 300.0}}).has_value());
    fusion.update(lpd::PixelOffset{520.0, 290.0}, {{500.0, 300.0}});  // the LED is back
    EXPECT_TRUE(fusion.update(std::nullopt, {{500.0, 300.0}}).has_value());
}

TEST(PositionFusion, DoesNotLearnFromACandidateFarFromTheLed) {
    lpd::PositionFusion fusion;
    for (int i = 0; i < 20; ++i) fusion.update(lpd::PixelOffset{520.0, 290.0}, {{100.0, 600.0}});
    EXPECT_FALSE(fusion.led_offset().has_value());
}
