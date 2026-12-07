#include <gtest/gtest.h>

#include "lpd/camera_list.hpp"

namespace {
const std::vector<std::string> kTwoCameras{"FHD Camera", "UGREEN FineCam 4K CM973"};
}

TEST(CameraList, FindsACameraByPartOfItsName) {
    EXPECT_EQ(lpd::find_camera(kTwoCameras, "UGREEN"), 1);
    EXPECT_EQ(lpd::find_camera(kTwoCameras, "FHD"), 0);
}

TEST(CameraList, IgnoresUpperAndLowerCase) {
    EXPECT_EQ(lpd::find_camera(kTwoCameras, "ugreen"), 1);
}

TEST(CameraList, FindsNothingWhenNoNameMatches) {
    EXPECT_FALSE(lpd::find_camera(kTwoCameras, "Logitech").has_value());
}

TEST(CameraList, RefusesToGuessWhenTwoNamesMatch) {
    EXPECT_FALSE(lpd::find_camera(kTwoCameras, "Cam").has_value());
}
