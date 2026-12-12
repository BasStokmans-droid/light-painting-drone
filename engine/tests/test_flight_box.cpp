#include <gtest/gtest.h>

#include "lpd/flight_box.hpp"

TEST(FlightBox, GrowsAroundEveryRecordedPoint) {
    lpd::BoxRecorder recorder;
    EXPECT_FALSE(recorder.box().has_value());
    recorder.add({.right_m = -1.0, .forward_m = 0.5, .up_m = -0.4});
    recorder.add({.right_m = 1.5, .forward_m = -0.8, .up_m = 1.2});
    recorder.add({.right_m = 0.2, .forward_m = 0.1, .up_m = 0.0});  // inside: changes nothing
    const lpd::FlightBox& box = *recorder.box();
    EXPECT_DOUBLE_EQ(box.min.right_m, -1.0);
    EXPECT_DOUBLE_EQ(box.max.right_m, 1.5);
    EXPECT_DOUBLE_EQ(box.min.forward_m, -0.8);
    EXPECT_DOUBLE_EQ(box.max.forward_m, 0.5);
    EXPECT_DOUBLE_EQ(box.min.up_m, -0.4);
    EXPECT_DOUBLE_EQ(box.max.up_m, 1.2);
}

TEST(FlightBox, ContainsKeepsAMarginFromEveryEdge) {
    const lpd::FlightBox box{{-1.0, -1.0, -0.5}, {1.0, 1.0, 0.5}};
    EXPECT_TRUE(box.contains({}));
    EXPECT_TRUE(box.contains({.up_m = 0.4}));
    EXPECT_FALSE(box.contains({.up_m = 0.4}, 0.15));  // 10 cm under the ceiling
    EXPECT_FALSE(box.contains({.right_m = -1.1}));
}

TEST(FlightBox, SurvivesSavingAndLoading) {
    const lpd::FlightBox box{{-1.25, -0.5, -0.75}, {2.0, 0.5, 1.5}};
    const auto loaded = lpd::flight_box_from_text(lpd::flight_box_to_text(box));
    ASSERT_TRUE(loaded.has_value());
    EXPECT_DOUBLE_EQ(loaded->min.right_m, -1.25);
    EXPECT_DOUBLE_EQ(loaded->max.up_m, 1.5);
}

TEST(FlightBox, RefusesAFileWithoutEveryEdgeOrWithHomeOutside) {
    EXPECT_FALSE(lpd::flight_box_from_text("left_m -1\nright_m 1\n").has_value());
    // Home (0, 0, 0) is above the box's top.
    EXPECT_FALSE(lpd::flight_box_from_text(
                     "left_m -1\nright_m 1\nback_m -1\nfront_m 1\nbottom_m -1\ntop_m -0.5\n")
                     .has_value());
}
