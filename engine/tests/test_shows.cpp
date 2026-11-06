#include <gtest/gtest.h>

#include "lpd/checks.hpp"
#include "lpd/shows.hpp"

namespace {

const lpd::Rgbw kRed{255, 0, 0, 0};

// One straight stroke from (1, 0, 1) to (2, 0, 1), starting the drone at the origin.
lpd::StrokeShow one_line() {
    const std::vector<lpd::Stroke> strokes = {{"Line", {{1.0, 0.0, 1.0}, {2.0, 0.0, 1.0}}, kRed}};
    return lpd::make_stroke_show(strokes, {0.0, 0.0, 1.0},
                                 {.draw_speed_mps = 0.5, .travel_speed_mps = 1.0, .settle_s = 0.5});
}

}  // namespace

TEST(StrokeShow, LightIsOffWhileTravellingToTheStroke) {
    const auto show = one_line().show;
    EXPECT_TRUE(lpd::sample(show, 0.5).color.is_off());  // halfway through the 1 s travel
}

TEST(StrokeShow, LightIsOffWhileSettling) {
    const auto show = one_line().show;
    EXPECT_TRUE(lpd::sample(show, 1.25).color.is_off());  // travel ends at 1 s, settle until 1.5 s
}

TEST(StrokeShow, LightIsOnWhileDrawing) {
    const auto show = one_line().show;
    EXPECT_EQ(lpd::sample(show, 2.0).color, kRed);  // drawing from 1.5 s to 3.5 s
}

TEST(StrokeShow, LightIsOffAfterTheLastStroke) {
    const auto show = one_line().show;
    EXPECT_TRUE(lpd::sample(show, 10.0).color.is_off());
}

TEST(StrokeShow, CueCoversTheTimeTheLightIsOn) {
    const auto cues = one_line().cues;
    ASSERT_EQ(cues.size(), 1u);
    EXPECT_DOUBLE_EQ(cues[0].start_s, 1.5);
    EXPECT_DOUBLE_EQ(cues[0].end_s, 3.5);
}

TEST(Shows, FoxCanBeFlownInTheRoom) {
    const lpd::Limits room{.max_speed_mps = 1.5, .area_min_m = {-2.0, -2.0, 0.3},
                           .area_max_m = {2.0, 2.0, 3.0}};
    EXPECT_TRUE(lpd::check_show(lpd::fox_show().show, room).empty());
}

TEST(Shows, UnknownNameGivesNothing) { EXPECT_FALSE(lpd::find_show("unicorn").has_value()); }
