#include <gtest/gtest.h>

#include <algorithm>

#include "lpd/version.hpp"

TEST(Version, IsNotEmpty) { EXPECT_FALSE(lpd::version().empty()); }

// Versions follow MAJOR.MINOR.PATCH, so there are exactly two dots.
TEST(Version, HasMajorMinorPatch) {
    const auto v = lpd::version();
    EXPECT_EQ(std::count(v.begin(), v.end(), '.'), 2);
}
