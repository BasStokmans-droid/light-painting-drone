#pragma once

#include <optional>
#include <string>
#include <vector>

#include "lpd/color.hpp"
#include "lpd/vec3.hpp"

namespace lpd {

// One point of a show: where the light should be at a moment, and which colour it has from there
// on.
struct Waypoint {
    double time_s = 0.0;
    Vec3 position_m;
    Rgbw color;
};

// A show is a list of waypoints in time order. Between two waypoints the light moves in a straight
// line at constant speed.
struct Show {
    std::vector<Waypoint> waypoints;

    double duration_s() const;
    // Whether any point turns the light on. Without, the path leaves the light as it is.
    bool has_light() const;
};

// What the show asks for at one moment.
struct ShowSample {
    Vec3 position_m;
    Vec3 velocity_mps;
    Rgbw color;
};

// The planned position, velocity and colour at time_s. Before the start and after the end the
// light holds the first / last waypoint and stands still.
ShowSample sample(const Show& show, double time_s);

// A circle in the vertical x-z plane (the plane a camera looking along +y sees), flown once at
// constant speed, starting on the right-hand side.
Show make_circle_show(const Vec3& center_m, double radius_m, double duration_s, Rgbw color,
                      int segments);

// A named part of the show, like a cue on a lighting desk.
struct Cue {
    std::string name;
    double start_s = 0.0;
    double end_s = 0.0;
};

// One line drawn with the light, like a pen stroke: the light is on from the first point to the
// last, in one colour.
struct Stroke {
    std::string name;
    std::vector<Vec3> points_m;
    Rgbw color;
};

struct StrokeShowParams {
    double draw_speed_mps = 0.4;    // slow while drawing, so the drone can follow
    double travel_speed_mps = 0.6;  // between strokes, with the light off
    double settle_s = 0.6;          // wait at a stroke's start before the light goes on
};

struct StrokeShow {
    Show show;
    std::vector<Cue> cues;  // one per stroke, covering the time the light is on
};

// Turns strokes into a show, the way a pen plotter draws: travel to the start with the light off,
// settle, draw with the light on, repeat.
StrokeShow make_stroke_show(const std::vector<Stroke>& strokes, const Vec3& start_m,
                            const StrokeShowParams& params = {});

// A path for the drone to fly from home, as text: one point per line, "time_s right_m forward_m
// up_m", in metres from home, and optionally the light from there on: "red green blue white", each
// 0 to 255. Lines starting with # are notes. Nothing if a line can't be read.
std::optional<Show> path_from_text(const std::string& text);

}  // namespace lpd
