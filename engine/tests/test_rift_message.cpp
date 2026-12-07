#include <gtest/gtest.h>

#include "lpd/rift_message.hpp"

TEST(RiftMessage, ReadsASeenMarker) {
    const auto sighting = lpd::parse_rift_message("rift WMTD305C4000QQ seen 1 612.5 433.0");
    ASSERT_TRUE(sighting.has_value());
    EXPECT_EQ(sighting->serial, "WMTD305C4000QQ");
    EXPECT_FALSE(sighting->searching);
    EXPECT_FALSE(sighting->dark);
    EXPECT_TRUE(sighting->confirmed);
    EXPECT_DOUBLE_EQ(sighting->x_px, 612.5);
    EXPECT_DOUBLE_EQ(sighting->y_px, 433.0);
    EXPECT_TRUE(sighting->usable());
}

TEST(RiftMessage, ABlinkKeepsThePositionUsable) {
    const auto sighting = lpd::parse_rift_message("rift EE dark 1 10 20");
    ASSERT_TRUE(sighting.has_value());
    EXPECT_TRUE(sighting->dark);
    EXPECT_TRUE(sighting->usable());
}

TEST(RiftMessage, NotUsableUntilConfirmed) {
    const auto sighting = lpd::parse_rift_message("rift EE seen 0 10 20");
    ASSERT_TRUE(sighting.has_value());
    EXPECT_FALSE(sighting->usable());
}

TEST(RiftMessage, NotUsableWhileSearching) {
    const auto sighting = lpd::parse_rift_message("rift EE search 0 0 0");
    ASSERT_TRUE(sighting.has_value());
    EXPECT_TRUE(sighting->searching);
    EXPECT_FALSE(sighting->usable());
}

TEST(RiftMessage, RefusesOtherMessages) {
    EXPECT_FALSE(lpd::parse_rift_message("v 0.1 0 0 0").has_value());
    EXPECT_FALSE(lpd::parse_rift_message("rift EE seen 1 10").has_value());
    EXPECT_FALSE(lpd::parse_rift_message("rift EE lost 1 10 20").has_value());
    EXPECT_FALSE(lpd::parse_rift_message("").has_value());
}
