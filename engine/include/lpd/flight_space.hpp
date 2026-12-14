#pragma once
// The space the drone may use: its eight corners as both Rift sensors see them, in pixels. One
// picture is flat, but the two together show where the drone is between the corners, also in a
// crooked room. Kept in pixels, so the walls stay in place when home or the calibration changes,
// as long as the sensors don't move.

#include <optional>
#include <string>
#include <vector>

#include "lpd/box_walls.hpp"
#include "lpd/calibration.hpp"
#include "lpd/flight_box.hpp"
#include "lpd/home_point.hpp"
#include "lpd/show.hpp"

namespace lpd {

struct SpaceCorner {
    LedDetection front;
    LedDetection side;
    // Known after a calibration flight: where it is, in metres from that flight's home (right,
    // forward, up), and how many times as far from each sensor as that home.
    Vec3 at_m{};
    double front_farther = 1.0;
    double side_farther = 1.0;
};

// Whether these are eight corners, in the order of box_walls.hpp, with room between them.
bool is_space(const std::vector<SpaceCorner>& corners);

// Where something is between the walls: 0 at one wall, 1 at the opposite one, outside that range
// beyond them. Seen from the front sensor, looking into the room.
struct SpacePlace {
    double left = 0.5;  // 0 at the right wall, 1 at the left wall
    double back = 0.5;  // 0 at the front (near the front sensor), 1 at the back
    double up = 0.5;    // 0 at the floor, 1 at the ceiling
};

// Where a marker seen at these two spots is. Nothing if no place fits both pictures: one sensor
// follows another light, or a sensor was moved.
std::optional<SpacePlace> place_in_space(const std::vector<SpaceCorner>& corners,
                                         const LedDetection& front, const LedDetection& side);

// The space in metres from home, in the drone's directions. The calibration's scales hold near
// home, so far from home the distances are less exact.
struct SpaceAroundHome {
    SpacePlace home;
    BoxPoint size;  // what going from 0 to 1 is in metres: left, back and up (back is negative)
    FlightBox walls;
    BoxPoint from_home(const SpacePlace& place) const;
};
// Nothing if home can't be placed, or if the corners and the calibration don't belong together.
std::optional<SpaceAroundHome> space_around_home(const std::vector<SpaceCorner>& corners,
                                                 const Calibration& calibration,
                                                 const LedDetection& front_home,
                                                 const LedDetection& side_home);

// Where both sensors would see this point, in metres from home.
SpaceCorner seen_from_home(const std::vector<SpaceCorner>& corners, const SpaceAroundHome& space,
                           const BoxPoint& at);

// The home that puts this path in the middle of the space, so it has the most room on every side,
// as both sensors see it. Nothing if the path, with the margin around it, is bigger than the space.
std::optional<SpaceCorner> roomiest_home(const std::vector<SpaceCorner>& corners,
                                         const SpaceAroundHome& space, const Show& path,
                                         double margin_m);

// The home from which this path can be drawn biggest, and how many times as big, with this margin
// to every wall. Looks at the walls as they stand, also when they are slanted. Needs corners that
// know where they are. Nothing if there is no room at all.
struct PathFit {
    SpaceCorner home;
    double times = 0.0;
};
std::optional<PathFit> biggest_fit(const std::vector<SpaceCorner>& corners, const Show& path,
                                   double margin_m);
// The path that many times as big, its lines drawn as fast as before.
Show enlarged(const Show& path, double times);
// The path, made smaller in steps of 2% until it stays this far from these walls. At half its size
// it gives up: start_path then says which wall is too close.
Show shrunk_to_fit(const Show& path, const FlightBox& walls, double margin_m);
// What is left of a path that stopped at from_s: dark from home to where it stopped, half a second
// back so the line joins up, and on from there.
Show rest_of(const Show& path, double from_s);

// What both sensors see of the middle of the space.
SpaceCorner middle_of(const std::vector<SpaceCorner>& corners);

struct NearestWall {
    const char* name;  // as seen from the front sensor
    double distance_m = 0.0;
};
NearestWall nearest_wall(const FlightBox& walls, const BoxPoint& at);

// Saved as text, one corner per line: "corner 400 700 200 650", front x and y, then side x and y.
std::string corners_to_text(const std::vector<SpaceCorner>& corners);
// Nothing unless the text is a space.
std::optional<std::vector<SpaceCorner>> corners_from_text(const std::string& text);

}  // namespace lpd
