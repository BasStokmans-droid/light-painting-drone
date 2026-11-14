#include <gtest/gtest.h>

#include "lpd/home_point.hpp"

TEST(HomePoint, StartsUnset) {
    const lpd::HomePoint home;
    EXPECT_FALSE(home.is_set());
    EXPECT_FALSE(home.offset_of({100.0, 100.0, 10}).has_value());
}

TEST(HomePoint, OffsetIsMeasuredFromHome) {
    lpd::HomePoint home;
    home.set({400.0, 300.0, 20});
    const auto offset = home.offset_of({430.0, 290.0, 20});
    ASSERT_TRUE(offset.has_value());
    EXPECT_DOUBLE_EQ(offset->x_px, 30.0);
    EXPECT_DOUBLE_EQ(offset->y_px, -10.0);
}

TEST(HomePoint, SettingAgainMovesHome) {
    lpd::HomePoint home;
    home.set({400.0, 300.0, 20});
    home.set({500.0, 300.0, 20});
    EXPECT_DOUBLE_EQ(home.offset_of({500.0, 300.0, 20})->x_px, 0.0);
}
