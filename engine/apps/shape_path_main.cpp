// lpd_shape_path: writes a 3D drawing as a path the tracker can fly with P. Made to be photographed
// from the side the nose points at, from high up and looking down: from there the depth shows.
// Round lines where possible, because the drone overshoots sharp corners.
//
//   lpd_shape_path tree  > paths/tree.txt    a spiral up to a star, with coloured lights in it
//   lpd_shape_path rings > paths/rings.txt   three rings through each other, like a globe
//   lpd_shape_path knot  > paths/knot.txt    one line knotted through itself, in all colours

#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <numbers>
#include <string_view>

#include "path_pen.hpp"

namespace {

constexpr double kTurn = 2.0 * std::numbers::pi;

// A full colour from the colour circle: 0 red, 1/3 green, 2/3 blue, 1 red again.
lpd::Rgbw rainbow(double place) {
    const auto part = [&](double middle) {
        const double away = std::abs(std::remainder(place - middle, 1.0)) * 6.0;
        return static_cast<std::uint8_t>(255.0 * std::clamp(2.0 - away, 0.0, 1.0));
    };
    return {.r = part(0.0), .g = part(1.0 / 3.0), .b = part(2.0 / 3.0)};
}

// Goes to the start of a line in the dark and lets the drone come to rest there.
void start_line(Pen& pen, const lpd::Vec3& at) {
    pen.go(at, kTravel_mps, lpd::kLedOff);
    pen.wait(kSettle_s, lpd::kLedOff);
}

// From the bottom up: a spiral that gets narrower, then a star on top.
void tree(Pen& pen) {
    constexpr double kHeight_m = 0.75;
    constexpr double kRadius_m = 0.42;
    constexpr double kTop_m = 0.05;  // the radius at the top
    constexpr double kTurns = 4.0;
    constexpr int kPerTurn = 30;
    constexpr int kSteps = static_cast<int>(kTurns) * kPerTurn;
    constexpr lpd::Rgbw kGreen{.g = 255};
    constexpr std::array<lpd::Rgbw, 3> kLights{
        {{.r = 255}, {.r = 255, .g = 110}, {.r = 60, .b = 255}}};
    const auto at = [&](int i) {
        const double up = static_cast<double>(i) / kSteps;
        const double radius = kRadius_m + (kTop_m - kRadius_m) * up;
        const double angle = kTurn * kTurns * up;
        return lpd::Vec3{radius * std::cos(angle), radius * std::sin(angle), kHeight_m * up};
    };
    start_line(pen, at(0));
    for (int i = 1; i <= kSteps; ++i) {
        // Every seventh stretch is a light. Seven does not fit in a turn, so they never line up.
        const bool is_light = i % 7 == 0;
        pen.go(at(i), kDraw_mps, is_light ? kLights[static_cast<std::size_t>(i / 7) % 3] : kGreen);
    }
    // The star: five points, drawn in one go, facing the viewer.
    constexpr double kStar_m = 0.11;
    constexpr lpd::Rgbw kGold{.r = 255, .g = 120, .w = 60};
    const auto tip = [&](int i) {
        const double angle = kTurn * (0.25 + 0.4 * i);
        return lpd::Vec3{kStar_m * std::cos(angle), 0.0,
                         kHeight_m + 1.3 * kStar_m + kStar_m * std::sin(angle)};
    };
    start_line(pen, tip(0));
    for (int i = 1; i <= 5; ++i) {
        pen.go(tip(i), kDraw_mps, kGold);
        pen.wait(0.4, kGold);
    }
}

// One flat, two upright. The upright ones stand at 45 degrees, or one would look like a line.
void rings(Pen& pen) {
    constexpr double kRadius_m = 0.42;
    constexpr int kSteps = 48;
    const double half = std::sqrt(0.5);
    const lpd::Vec3 right{half, half, 0.0};
    const lpd::Vec3 left{-half, half, 0.0};
    const lpd::Vec3 up{0.0, 0.0, 1.0};
    const auto at = [&](const lpd::Vec3& from, const lpd::Vec3& to, double angle) {
        return from * (kRadius_m * std::cos(angle)) + to * (kRadius_m * std::sin(angle));
    };
    const auto ring = [&](const lpd::Vec3& from, const lpd::Vec3& to, lpd::Rgbw color) {
        start_line(pen, at(from, to, 0.0));
        for (int i = 1; i <= kSteps; ++i)
            pen.go(at(from, to, kTurn * i / kSteps), kDraw_mps, color);
    };
    ring(right, left, {.g = 180, .b = 255});
    ring(right, up, {.r = 255, .b = 140});
    // Along the flat ring to where the last one starts.
    for (int i = 1; i <= 6; ++i)
        pen.go(at(right, left, kTurn * i / 24.0), kTravel_mps, lpd::kLedOff);
    ring(left, up, {.r = 255, .g = 100});
}

// A trefoil: twice around, and three times over and under itself.
void knot(Pen& pen) {
    constexpr double kRadius_m = 0.32;
    constexpr double kThick_m = 0.15;
    constexpr double kHigh_m = 0.16;
    constexpr int kSteps = 120;
    const auto at = [&](int i) {
        const double angle = kTurn * i / kSteps;
        const double radius = kRadius_m + kThick_m * std::cos(3.0 * angle);
        // A quarter turn, so one loop points at the viewer instead of being seen on its edge.
        const double around = 2.0 * angle + kTurn / 4.0;
        return lpd::Vec3{radius * std::cos(around), radius * std::sin(around),
                         kHigh_m * std::sin(3.0 * angle)};
    };
    start_line(pen, at(0));
    for (int i = 1; i <= kSteps; ++i)
        pen.go(at(i), kDraw_mps, rainbow(static_cast<double>(i) / kSteps));
}

}  // namespace

int main(int argc, char** argv) {
    const std::string_view shape = argc == 2 ? argv[1] : "";
    Pen pen;
    if (shape == "tree")
        tree(pen);
    else if (shape == "rings")
        rings(pen);
    else if (shape == "knot")
        knot(pen);
    if (pen.path().waypoints.empty()) {
        std::cerr << "Usage: lpd_shape_path tree, rings or knot.\n";
        return 1;
    }
    std::cout << "# " << shape << ", made with lpd_shape_path.\n";
    print_path(pen.path());
    return 0;
}
