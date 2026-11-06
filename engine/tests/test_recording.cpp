#include <gtest/gtest.h>

#include <sstream>
#include <string>

#include "lpd/recording.hpp"

namespace {

lpd::Recording tiny_recording() {
    lpd::Recording rec;
    rec.name = "test \"sun\"";
    rec.time_step_s = 0.02;
    rec.show = lpd::make_circle_show({0.0, 0.0, 1.5}, 1.0, 1.0, {255, 160, 0, 0}, 4);
    rec.cues = {{"Sun", 0.0, 1.0}};
    rec.frames = {{0.0, {1.0, 0.0, 1.5}, {1.0, 0.0, 1.5}, {255, 160, 0, 0}, 0.0},
                  {0.02, {0.99, 0.0, 1.51}, {0.99, 0.0, 1.52}, {255, 160, 0, 0}, 0.01}};
    return rec;
}

std::string to_json(const lpd::Recording& rec) {
    std::ostringstream out;
    lpd::write_json(rec, out);
    return out.str();
}

}  // namespace

TEST(Recording, NamesItsFormatAndVersion) {
    const auto json = to_json(tiny_recording());
    EXPECT_NE(json.find("\"format\": \"lpd-recording\""), std::string::npos);
    EXPECT_NE(json.find("\"version\": 1"), std::string::npos);
}

TEST(Recording, EscapesQuotesInNames) {
    const std::string expected = "\"name\": \"test \\\"sun\\\"\"";
    EXPECT_NE(to_json(tiny_recording()).find(expected), std::string::npos);
}

TEST(Recording, WritesEveryFrame) {
    const auto json = to_json(tiny_recording());
    EXPECT_NE(json.find("\"t\": [0.0000,0.0200]"), std::string::npos);
    EXPECT_NE(json.find("\"led\": [[255,160,0,0],[255,160,0,0]]"), std::string::npos);
}
