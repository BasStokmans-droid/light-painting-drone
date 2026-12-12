#include <gtest/gtest.h>

#include <cmath>

#include "lpd/recorded_box.hpp"

namespace {

// 200 px per metre right (seen mirrored), 300 up (pixels grow down), 400 forward (mirrored).
const lpd::Calibration kCalibration{
    .right = {-200.0}, .up = {-300.0}, .forward = lpd::AxisScale{-400.0}, .side_up = {}};

lpd::HomePoint home_at(double x_px, double y_px) {
    lpd::HomePoint home;
    home.set({.x_px = x_px, .y_px = y_px});
    return home;
}

const lpd::RecordedBox kBox{.front_x = {400.0, 800.0},
                            .front_y = {100.0, 700.0},
                            .side_x = lpd::PixelRange{200.0, 1000.0},
                            .side_y = {}};

lpd::BoxCorner corner(double front_x, double front_y, double side_x, double side_y) {
    return {.front = {.x_px = front_x, .y_px = front_y},
            .side = lpd::LedDetection{.x_px = side_x, .y_px = side_y}};
}

// Round the low four (pixels grow down), then the high four above them. Close to a sensor,
// everything looks farther from the middle of its picture.
const std::vector<lpd::BoxCorner> kCorners{
    corner(900.0, 800.0, 200.0, 820.0),   // low, near both
    corner(300.0, 800.0, 300.0, 720.0),   // low, near the front sensor
    corner(400.0, 700.0, 1000.0, 720.0),  // low, far from both
    corner(800.0, 700.0, 1100.0, 820.0),  // low, near the side sensor
    corner(900.0, 100.0, 200.0, 90.0),    // and the same round, high
    corner(300.0, 100.0, 300.0, 180.0),  corner(400.0, 150.0, 1000.0, 180.0),
    corner(800.0, 150.0, 1100.0, 90.0),
};

}  // namespace

TEST(RecordedBox, IsPlacedInMetresAroundHome) {
    const auto box =
        lpd::box_from_home(kBox, kCalibration, home_at(600.0, 400.0), home_at(600.0, 0.0));
    EXPECT_DOUBLE_EQ(box.min.right_m, -1.0);
    EXPECT_DOUBLE_EQ(box.max.right_m, 1.0);
    EXPECT_DOUBLE_EQ(box.min.up_m, -1.0);
    EXPECT_DOUBLE_EQ(box.max.up_m, 1.0);
    EXPECT_DOUBLE_EQ(box.min.forward_m, -1.0);
    EXPECT_DOUBLE_EQ(box.max.forward_m, 1.0);
}

TEST(RecordedBox, TheCeilingStaysWhereItIsWhenHomeMoves) {
    // Home 50 cm higher (150 px): the ceiling is 50 cm closer, the floor 50 cm farther.
    const auto box =
        lpd::box_from_home(kBox, kCalibration, home_at(600.0, 250.0), home_at(600.0, 0.0));
    EXPECT_DOUBLE_EQ(box.max.up_m, 0.5);
    EXPECT_DOUBLE_EQ(box.min.up_m, -1.5);
}

TEST(RecordedBox, WithoutASideHomeForwardHasNoLimitButTheRestDoes) {
    const auto box = lpd::box_from_home(kBox, kCalibration, home_at(600.0, 400.0), {});
    EXPECT_TRUE(std::isinf(box.max.forward_m));
    EXPECT_DOUBLE_EQ(box.max.up_m, 1.0);
    EXPECT_TRUE(box.contains({}, 0.15));
}

TEST(RecordedBox, EightCornersMakeABoxThatIsNeverLargerThanTheSpace) {
    const auto box = lpd::box_from_corners(kCorners);
    ASSERT_TRUE(box.has_value());
    EXPECT_DOUBLE_EQ(box->front_x.min_px, 400.0);
    EXPECT_DOUBLE_EQ(box->front_x.max_px, 800.0);
    EXPECT_DOUBLE_EQ(box->front_y.min_px, 150.0);
    EXPECT_DOUBLE_EQ(box->front_y.max_px, 700.0);
    ASSERT_TRUE(box->side_x && box->side_y);
    EXPECT_DOUBLE_EQ(box->side_x->min_px, 300.0);
    EXPECT_DOUBLE_EQ(box->side_x->max_px, 1000.0);
    EXPECT_DOUBLE_EQ(box->side_y->min_px, 180.0);
    EXPECT_DOUBLE_EQ(box->side_y->max_px, 720.0);
}

TEST(RecordedBox, RefusesCornersThatDoNotCoverEveryDirection) {
    auto corners = kCorners;
    corners.pop_back();
    EXPECT_FALSE(lpd::box_from_corners(corners).has_value());
    corners.push_back(corner(800.0, 700.0, 1100.0, 820.0));  // five low, three high
    EXPECT_FALSE(lpd::box_from_corners(corners).has_value());
}

TEST(RecordedBox, WorksWithoutASideSensor) {
    auto corners = kCorners;
    for (auto& each : corners) each.side.reset();
    const auto box = lpd::box_from_corners(corners);
    ASSERT_TRUE(box.has_value());
    EXPECT_FALSE(box->side_x.has_value());
    EXPECT_TRUE(lpd::corners_from_text(lpd::corners_to_text(corners)).has_value());
}

TEST(RecordedBox, SurvivesSavingAndRefusesAnIncompleteOrOldFile) {
    const auto loaded = lpd::corners_from_text(lpd::corners_to_text(kCorners));
    ASSERT_TRUE(loaded.has_value());
    EXPECT_DOUBLE_EQ(loaded->at(3).front.x_px, 800.0);
    EXPECT_DOUBLE_EQ(loaded->at(3).side->y_px, 820.0);
    EXPECT_FALSE(lpd::corners_from_text("corner 400 700 200 650\n").has_value());
    EXPECT_FALSE(lpd::corners_from_text("front_x_px 100 900\n").has_value());
}
