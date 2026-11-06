#include <gtest/gtest.h>

#include "lpd/checks.hpp"

namespace {

const lpd::Limits kRoom{.max_speed_mps = 1.5, .area_min_m = {-2.0, -2.0, 0.3},
                        .area_max_m = {2.0, 2.0, 3.0}};

}  // namespace

TEST(CheckShow, CircleWithinLimitsPasses) {
    const auto show = lpd::make_circle_show({0.0, 0.0, 1.5}, 1.0, 8.0, {}, 200);
    EXPECT_TRUE(lpd::check_show(show, kRoom).empty());
}

TEST(CheckShow, TooFastIsReported) {
    // The same circle in 1 second: 2*pi m/s, far above 1.5 m/s.
    const auto show = lpd::make_circle_show({0.0, 0.0, 1.5}, 1.0, 1.0, {}, 200);
    EXPECT_FALSE(lpd::check_show(show, kRoom).empty());
}

TEST(CheckShow, OutsideTheAreaIsReported) {
    // Centre at 2 m high with a 1.5 m radius goes up to 3.5 m, above the 3 m ceiling.
    const auto show = lpd::make_circle_show({0.0, 0.0, 2.0}, 1.5, 20.0, {}, 200);
    EXPECT_FALSE(lpd::check_show(show, kRoom).empty());
}

TEST(CheckShow, TimeMustMoveForward) {
    const lpd::Show show{{{1.0, {0.0, 0.0, 1.0}, {}}, {1.0, {0.1, 0.0, 1.0}, {}}}};
    EXPECT_FALSE(lpd::check_show(show, kRoom).empty());
}

TEST(CheckShow, NeedsAtLeastTwoWaypoints) {
    EXPECT_FALSE(lpd::check_show(lpd::Show{}, kRoom).empty());
}
