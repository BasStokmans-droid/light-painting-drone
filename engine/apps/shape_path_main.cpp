// lpd_shape_path: writes a 3D drawing as a path the tracker can fly with P. Made to be photographed
// from the side the nose points at, from high up and looking down: from there the depth shows.
// Round lines where possible, because the drone overshoots sharp corners.
//
//   lpd_shape_path tree  > paths/tree.txt    a spiral up to a star, with coloured lights in it
//   lpd_shape_path rings > paths/rings.txt   three rings through each other, like a globe
//   lpd_shape_path knot  > paths/knot.txt    one line knotted through itself, in all colours
//   lpd_shape_path butterfly > paths/butterfly.txt   four wings in a V, left and right the same
//   lpd_shape_path fox > paths/fox.txt      a flat fox's head, orange and white

#include <algorithm>
#include <array>
#include <cmath>
#include <initializer_list>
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

// A place on a butterfly laid flat: how far out from the body, and how far toward the head.
struct Flat {
    double out = 0.0;
    double ahead = 0.0;
};

// A smooth curve from a to d that leaves toward b and arrives from c (a Bezier curve).
Flat curve(const std::array<Flat, 4>& p, double t) {
    const double u = 1.0 - t;
    const std::array<double, 4> share{u * u * u, 3.0 * u * u * t, 3.0 * u * t * t, t * t * t};
    Flat at;
    for (std::size_t i = 0; i < 4; ++i) {
        at.out += share[i] * p[i].out;
        at.ahead += share[i] * p[i].ahead;
    }
    return at;
}

// It hangs tilted, its back toward a viewer who looks down on it, with the wings raised in a V. And
// turned to the side: seen straight on, the V does not show and it looks flat.
void butterfly(Pen& pen) {
    constexpr double kTilt = kTurn * 35.0 / 360.0;
    constexpr double kRaised = kTurn * 45.0 / 360.0;
    constexpr double kTurned = kTurn * 30.0 / 360.0;
    const auto in_room = [&](const Flat& at, double side) {
        const double raised = at.out * std::sin(kRaised);
        const double across = side * at.out * std::cos(kRaised);
        const double nearer = raised * std::sin(kTilt) - at.ahead * std::cos(kTilt);
        return lpd::Vec3{across * std::cos(kTurned) - nearer * std::sin(kTurned),
                         across * std::sin(kTurned) + nearer * std::cos(kTurned),
                         raised * std::cos(kTilt) + at.ahead * std::sin(kTilt)};
    };
    // Every wing in two curves: from the body to its far end, and back.
    using Wing = std::array<std::array<Flat, 4>, 2>;
    constexpr Wing kFront{{{{{0.0, 0.03}, {0.12, 0.42}, {0.52, 0.56}, {0.52, 0.28}}},
                           {{{0.52, 0.28}, {0.52, 0.06}, {0.22, 0.0}, {0.0, 0.0}}}}};
    constexpr Wing kBack{{{{{0.0, 0.0}, {0.22, 0.0}, {0.42, -0.06}, {0.40, -0.24}}},
                          {{{0.40, -0.24}, {0.38, -0.46}, {0.10, -0.40}, {0.0, -0.03}}}}};
    constexpr int kSteps = 16;  // per curve
    const auto wing = [&](const Wing& shape, double side, bool backward, double hue, double hues) {
        for (int i = 1; i <= 2 * kSteps; ++i) {
            const int k = backward ? 2 * kSteps - i : i;
            const std::size_t part = k < kSteps ? 0 : 1;
            const double t = static_cast<double>(k) / kSteps - static_cast<double>(part);
            pen.go(in_room(curve(shape[part], t), side), kDraw_mps,
                   rainbow(hue + hues * k / (2.0 * kSteps)));
        }
    };

    // The body from tail to head, and the feelers.
    constexpr lpd::Rgbw kBody{.r = 120, .g = 60, .w = 255};
    constexpr Flat kTail{0.0, -0.20};
    constexpr Flat kHead{0.0, 0.16};
    constexpr std::array<Flat, 4> kFeeler{{kHead, {0.02, 0.26}, {0.06, 0.34}, {0.16, 0.38}}};
    start_line(pen, in_room(kTail, 1.0));
    pen.go(in_room(kHead, 1.0), kDraw_mps, kBody);
    for (int i = 1; i <= 6; ++i) pen.go(in_room(curve(kFeeler, i / 6.0), 1.0), kDraw_mps, kBody);
    start_line(pen, in_room(kFeeler[3], -1.0));
    for (int i = 5; i >= 0; --i) pen.go(in_room(curve(kFeeler, i / 6.0), -1.0), kDraw_mps, kBody);

    // All wings in one line, crossing the body from side to side, so there is no sharp corner.
    start_line(pen, in_room(kFront[0][0], 1.0));
    wing(kFront, 1.0, false, 0.80, 0.40);  // purple, red, orange, yellow
    wing(kFront, -1.0, true, 0.80, 0.40);
    wing(kBack, 1.0, true, 0.33, 0.33);  // green, light blue, blue
    wing(kBack, -1.0, false, 0.33, 0.33);
}

// Flat, facing the viewer: the outline, the edge of the white cheeks, the nose and two eyes.
void fox(Pen& pen) {
    constexpr double kWidth_m = 1.1;
    constexpr double kHeight_m = 1.0;
    constexpr double kCorner_s = 0.5;
    constexpr lpd::Rgbw kOrange{.r = 255, .g = 80};
    constexpr lpd::Rgbw kWhite{.w = 255};
    // To the viewer's right, and up. The viewer's right is the drone's left.
    const auto at = [](double right, double up) {
        return lpd::Vec3{-right * kWidth_m, 0.0, up * kHeight_m};
    };
    const auto line = [&](std::initializer_list<lpd::Vec3> points, lpd::Rgbw color) {
        for (const lpd::Vec3& point : points) {
            pen.go(point, kDraw_mps, color);
            pen.wait(kCorner_s, color);
        }
    };
    const lpd::Vec3 left_cheek = at(-0.5, -0.02);
    const lpd::Vec3 right_cheek = at(0.5, -0.02);
    start_line(pen, left_cheek);
    line({at(-0.44, 0.5), at(-0.17, 0.24), at(0.17, 0.24), at(0.44, 0.5), right_cheek,
          at(0.0, -0.5), left_cheek},
         kOrange);
    line({at(-0.17, -0.1), at(0.0, -0.4)}, kWhite);
    pen.wait(1.0, kWhite);  // the nose: standing still makes a bright dot
    line({at(0.17, -0.1), right_cheek}, kWhite);
    start_line(pen, at(0.28, 0.12));
    pen.go(at(0.13, 0.05), kDraw_mps, kWhite);
    start_line(pen, at(-0.13, 0.05));
    pen.go(at(-0.28, 0.12), kDraw_mps, kWhite);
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
    else if (shape == "butterfly")
        butterfly(pen);
    else if (shape == "fox")
        fox(pen);
    if (pen.path().waypoints.empty()) {
        std::cerr << "Usage: lpd_shape_path tree, rings, knot, butterfly or fox.\n";
        return 1;
    }
    std::cout << "# " << shape << ", made with lpd_shape_path.\n";
    print_path(pen.path());
    return 0;
}
