#pragma once
// The flight box as it is marked and saved: the eight corners of the space the drone may use, as
// each sensor sees them, in pixels. Not in metres from home, because home and the scales can change
// between marking and flying: the walls stay where they are in the pictures, as long as the
// sensors don't move.

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "lpd/calibration.hpp"
#include "lpd/flight_box.hpp"
#include "lpd/home_point.hpp"

namespace lpd {

struct BoxCorner {
    LedDetection front;
    std::optional<LedDetection> side;  // empty without a side sensor
};

// The order they are marked in: round the four low ones, then the same round for the high ones. So
// corner i + 4 is above corner i, which is how the screen knows which edges to draw.
constexpr std::size_t kBoxCorners = 8;

struct PixelRange {
    double min_px = 0.0;
    double max_px = 0.0;
};

struct RecordedBox {
    PixelRange front_x;                // left and right
    PixelRange front_y;                // up and down
    std::optional<PixelRange> side_x;  // back and forward; empty without a side sensor
    std::optional<PixelRange> side_y;  // only for the screen: the front sensor steers the height
};

// The box between the corners. A wall looks farther out from close by than from far away, so of
// each wall's four corners the innermost counts: the box is never larger than the marked space.
// Nothing without all eight, or if they aren't four and four in every direction.
std::optional<RecordedBox> box_from_corners(const std::vector<BoxCorner>& corners);

// The box in metres from home. A direction without edges, or whose sensor has no home yet, has no
// limit: the code can't steer in it either.
FlightBox box_from_home(const RecordedBox& box, const Calibration& calibration,
                        const HomePoint& front_home, const HomePoint& side_home);

// Saved as text, one corner per line: "corner 400 700 200 650", front x and y, then side x and y.
std::string corners_to_text(const std::vector<BoxCorner>& corners);
// Nothing unless the text is eight corners that make a box.
std::optional<std::vector<BoxCorner>> corners_from_text(const std::string& text);

}  // namespace lpd
