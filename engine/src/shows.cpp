#include "lpd/shows.hpp"

#include <initializer_list>
#include <utility>

namespace lpd {
namespace {

// The drawings are made on a grid of "units" (1 unit = 1 m) with (0, 0) at the centre of the
// picture; x is right and the second number is up. They are placed in the vertical plane the
// camera sees, with the centre at this height.
constexpr double kCenterHeightM = 1.6;

std::vector<Vec3> plane(std::initializer_list<std::pair<double, double>> points) {
    std::vector<Vec3> out;
    for (const auto& [x, up] : points) out.push_back({x, 0.0, kCenterHeightM + up});
    return out;
}

constexpr Rgbw kFoxOrange{255, 120, 0, 0};
constexpr Rgbw kWarmWhite{40, 20, 0, 200};  // mostly the white LED, a touch of warmth
constexpr Rgbw kEyeGreen{120, 255, 0, 0};
constexpr Rgbw kNosePurple{140, 0, 255, 0};

}  // namespace

StrokeShow sun_show() {
    StrokeShow result;
    result.show = make_circle_show({0.0, 0.0, 1.5}, 1.0, 8.0, {255, 160, 0, 0}, 200);
    result.cues = {{"Sun", 0.0, 8.0}};
    return result;
}

// A geometric fox head, seen from the front.
StrokeShow fox_show() {
    const std::vector<Stroke> strokes = {
        {"Head",
         plane({{-0.75, 0.95},
                {-0.35, 0.45},
                {0.35, 0.45},
                {0.75, 0.95},
                {0.85, 0.25},
                {1.0, -0.05},
                {0.0, -0.85},
                {-1.0, -0.05},
                {-0.85, 0.25},
                {-0.75, 0.95}}),
         kFoxOrange},
        {"Left ear", plane({{-0.72, 0.8}, {-0.48, 0.5}, {-0.78, 0.38}, {-0.72, 0.8}}), kWarmWhite},
        {"Right ear", plane({{0.72, 0.8}, {0.48, 0.5}, {0.78, 0.38}, {0.72, 0.8}}), kWarmWhite},
        {"Muzzle", plane({{-0.85, -0.05}, {-0.3, -0.3}, {0.0, -0.72}, {0.3, -0.3}, {0.85, -0.05}}),
         kWarmWhite},
        {"Left eye",
         plane({{-0.5, 0.08}, {-0.37, 0.16}, {-0.24, 0.08}, {-0.37, 0.0}, {-0.5, 0.08}}),
         kEyeGreen},
        {"Right eye", plane({{0.5, 0.08}, {0.37, 0.16}, {0.24, 0.08}, {0.37, 0.0}, {0.5, 0.08}}),
         kEyeGreen},
        {"Nose", plane({{-0.1, -0.62}, {0.1, -0.62}, {0.0, -0.76}, {-0.1, -0.62}}), kNosePurple},
    };
    return make_stroke_show(strokes, strokes.front().points_m.front());
}

std::optional<StrokeShow> find_show(std::string_view name) {
    if (name == "sun") return sun_show();
    if (name == "fox") return fox_show();
    return std::nullopt;
}

}  // namespace lpd
