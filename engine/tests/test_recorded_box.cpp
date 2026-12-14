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

const lpd::RecordedBox kBox{.front_x = lpd::PixelRange{400.0, 800.0},
                            .front_y = lpd::PixelRange{100.0, 700.0},
                            .side_x = lpd::PixelRange{200.0, 1000.0}};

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

TEST(RecordedBox, RecordsFarCornersButSkipsAReflection) {
    lpd::BoxRecorder recorder;
    // Carried 600 px to the right in 3 s, and in one round a reflection at the other side.
    for (int i = 0; i <= 150; ++i) {
        lpd::LedDetection at{.x_px = 300.0 + 4.0 * i, .y_px = 500.0};
        if (i == 75) at.x_px = 1200.0;
        recorder.add(0.02 * i, at, std::nullopt);
    }
    ASSERT_TRUE(recorder.box().front_x.has_value());
    EXPECT_DOUBLE_EQ(recorder.box().front_x->min_px, 300.0);
    EXPECT_DOUBLE_EQ(recorder.box().front_x->max_px, 900.0);
    EXPECT_FALSE(recorder.box().side_x.has_value());
}

TEST(RecordedBox, SurvivesSavingAndRefusesAnIncompleteOrOldFile) {
    const auto loaded = lpd::recorded_box_from_text(lpd::recorded_box_to_text(kBox));
    ASSERT_TRUE(loaded.has_value());
    EXPECT_DOUBLE_EQ(loaded->front_y->max_px, 700.0);
    EXPECT_DOUBLE_EQ(loaded->side_x->min_px, 200.0);
    EXPECT_FALSE(lpd::recorded_box_from_text("front_x_px 100 900\n").has_value());
    EXPECT_FALSE(lpd::recorded_box_from_text("left_m -1\nright_m 1\n").has_value());
}
