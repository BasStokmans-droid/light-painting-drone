// lpd_shape_path: writes a 3D drawing as a path the tracker can fly with P. Made to be photographed
// from the side the nose points at, from high up and looking down: from there the depth shows.
// Round lines where possible, because the drone overshoots sharp corners.
//
//   lpd_shape_path tree  > paths/tree.txt    a spiral up to a star, with coloured lights in it
//   lpd_shape_path rings > paths/rings.txt   three rings through each other, like a globe
//   lpd_shape_path knot  > paths/knot.txt    one line knotted through itself, in all colours
//   lpd_shape_path butterfly > paths/butterfly.txt   four wings in a V, left and right the same
//   lpd_shape_path sea   > paths/sea.txt     a jellyfish, cells, seaweed and a fish over a seabed
//   lpd_shape_path fox   > paths/fox.txt     a sitting fox from the side, flat, in one line
//   lpd_shape_path black-hole > paths/black_hole.txt   a black hole, its disc and bent starlight
//   lpd_shape_path water-lily > paths/water_lily.txt   a water lily with three crowns of petals

#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <numbers>
#include <string_view>
#include <vector>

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

// Flat, from the side: a sitting fox in one closed line. Made for a drone that wobbles a few
// centimetres: round lines that stay well apart, so a wobble looks like a pencil stroke, and the
// line ends where it starts, under the bright dot of the nose, so nobody sees whether the ends
// meet.
void fox(Pen& pen) {
    constexpr double kHeight_m = 1.0;
    // Narrower on paper: on 2026-12-14 a metre sideways by the calibration really was 1.68 m, and a
    // metre up 1.32 m.
    constexpr double kWidth_m = 0.8;
    constexpr int kSteps = 6;  // between two points
    constexpr lpd::Rgbw kOrange{.r = 255, .g = 80};
    constexpr lpd::Rgbw kWhite{.w = 255};
    struct Point {
        double right = 0.0;  // to the viewer's right: the drone's left
        double up = 0.0;
    };
    const auto at = [](const Point& p) {
        return lpd::Vec3{-p.right * kWidth_m, 0.0, p.up * kHeight_m};
    };
    // A round line through all these points (a Catmull-Rom curve).
    const auto round = [&](const std::vector<Point>& points, lpd::Rgbw color) {
        for (std::size_t i = 0; i + 1 < points.size(); ++i) {
            const Point& a = points[i == 0 ? 0 : i - 1];
            const Point& b = points[i];
            const Point& c = points[i + 1];
            const Point& d = points[std::min(i + 2, points.size() - 1)];
            for (int step = 1; step <= kSteps; ++step) {
                const double t = static_cast<double>(step) / kSteps;
                const auto mix = [t](double p, double q, double r, double s) {
                    return 0.5 *
                           (2.0 * q + (r - p) * t + (2.0 * p - 5.0 * q + 4.0 * r - s) * t * t +
                            (3.0 * q - p - 3.0 * r + s) * t * t * t);
                };
                pen.go(at({mix(a.right, b.right, c.right, d.right), mix(a.up, b.up, c.up, d.up)}),
                       kDraw_mps, color);
            }
        }
    };
    const auto dot = [&](const Point& p) {
        start_line(pen, at(p));
        pen.wait(1.5, kWhite);
    };
    constexpr Point kNose{-0.50, 0.20};
    dot({-0.29, 0.22});  // the eye
    dot(kNose);
    // Over the head with both ears, and down the back.
    round({kNose, {-0.40, 0.27}, {-0.31, 0.32}}, kOrange);
    round({{-0.31, 0.32}, {-0.29, 0.42}, {-0.25, 0.50}}, kOrange);
    round({{-0.25, 0.50}, {-0.19, 0.43}, {-0.15, 0.34}}, kOrange);
    round({{-0.15, 0.34}, {-0.11, 0.42}, {-0.05, 0.48}}, kOrange);
    round({{-0.05, 0.48}, {-0.01, 0.30}, {0.06, 0.10}, {0.15, -0.08}, {0.20, -0.26}}, kOrange);
    // The tail: up, its white tip, and down around the outside to the front paw.
    round({{0.20, -0.26}, {0.30, -0.12}, {0.32, 0.04}}, kOrange);
    round({{0.32, 0.04}, {0.33, 0.14}, {0.40, 0.26}}, kWhite);
    round({{0.40, 0.26}, {0.48, 0.14}, {0.50, 0.00}}, kWhite);
    round(
        {{0.50, 0.00}, {0.49, -0.22}, {0.38, -0.41}, {0.18, -0.49}, {-0.05, -0.50}, {-0.30, -0.49}},
        kOrange);
    // Up the front leg, the white chest and the jaw.
    round({{-0.30, -0.49}, {-0.23, -0.30}, {-0.26, -0.10}, {-0.23, 0.05}, {-0.34, 0.11}, kNose},
          kWhite);
    pen.wait(1.0, kWhite);
}

// Draws where(0) to where(1) in one line. Long round lines can go a little faster.
void trace(Pen& pen, const auto& where, int steps, lpd::Rgbw color, bool goes_on = false) {
    constexpr double kSmooth_mps = 0.12;
    if (!goes_on) start_line(pen, where(0.0));
    for (int i = goes_on ? 0 : 1; i <= steps; ++i)
        pen.go(where(static_cast<double>(i) / steps), kSmooth_mps, color);
}

// A world that fills the space. One colour per thing, and only round lines, as things in water
// have: there a wobble looks right. Nothing is small, as the drone was typically 8 cm off its line.
// The order keeps the dark ways between the things short.
void sea(Pen& pen) {
    const auto at = [](double right, double nearer, double up) {
        return lpd::Vec3{-right, nearer, up};  // the viewer's right is the drone's left
    };
    constexpr lpd::Rgbw kSeabed{.g = 30, .b = 255};
    constexpr lpd::Rgbw kWeed{.g = 255};
    constexpr lpd::Rgbw kCell{.g = 200, .b = 160};
    constexpr lpd::Rgbw kTentacle{.r = 255, .g = 70};
    constexpr lpd::Rgbw kJelly{.r = 255, .b = 130};
    constexpr lpd::Rgbw kFish{.r = 255, .g = 170};

    // The seabed: three times from side to side while it moves away, over hills.
    trace(
        pen,
        [&](double t) {
            const double right = -0.60 * std::cos(1.5 * kTurn * t);
            const double nearer = 0.40 - 0.80 * t;
            return at(right, nearer, -0.50 + 0.07 * std::sin(8.0 * right + 4.0 * nearer));
        },
        90, kSeabed);
    // Seaweed: a spring that grows up from it.
    trace(
        pen,
        [&](double t) {
            const double wide = 0.07 - 0.03 * t;
            return at(0.50 + wide * std::cos(3.0 * kTurn * t),
                      -0.10 + wide * std::sin(3.0 * kTurn * t), -0.42 + 0.48 * t);
        },
        48, kWeed);
    // A cell: two circles through each other, and a bright dot inside.
    const auto cell = [&](double right, double nearer, double up, double radius) {
        trace(
            pen,
            [&](double t) {
                return at(right + radius * std::cos(kTurn * t),
                          nearer + radius * std::sin(kTurn * t), up);
            },
            24, kCell);
        trace(
            pen,
            [&](double t) {
                return at(right + radius * std::cos(kTurn * t), nearer,
                          up + radius * std::sin(kTurn * t));
            },
            24, kCell, true);
        start_line(pen, at(right, nearer, up));
        pen.wait(1.0, kCell);
    };
    cell(0.45, -0.25, 0.27, 0.15);

    // The jellyfish: three tentacles, up, down and up, and from there round and round to its top.
    constexpr double kMiddle_m = 0.04;
    constexpr double kRim_m = 0.28;
    constexpr double kRimUp_m = 0.14;
    for (int i = 0; i < 3; ++i) {
        const double angle = kTurn * (0.75 + i / 3.0);
        trace(
            pen,
            [&](double t) {
                const double down = i % 2 == 0 ? 1.0 - t : t;
                const double out =
                    kRim_m * (1.0 - 0.45 * down) + 0.05 * std::sin(1.5 * kTurn * down);
                const double turned = angle + 0.5 * down;
                return at(kMiddle_m + out * std::cos(turned), out * std::sin(turned),
                          kRimUp_m - 0.46 * down);
            },
            24, kTentacle);
    }
    trace(
        pen,
        [&](double t) {
            constexpr double kTurns = 3.2;  // the first one is the rim
            const double angle = kTurn * (0.75 + 2.0 / 3.0 + kTurns * t);
            const double rise = kTurn / 4.0 * std::max(0.0, (kTurns * t - 1.0) / (kTurns - 1.0));
            return at(kMiddle_m + kRim_m * std::cos(rise) * std::cos(angle),
                      kRim_m * std::cos(rise) * std::sin(angle), kRimUp_m + 0.28 * std::sin(rise));
        },
        96, kJelly, true);
    cell(-0.46, -0.22, 0.30, 0.14);
    // The fish: a curve that crosses itself where the tail begins.
    trace(
        pen,
        [&](double t) {
            const double angle = kTurn * (t + 0.5);
            const double sine = std::sin(angle);
            return at(-0.37 + 0.22 * (std::cos(angle) - sine * sine * std::sqrt(0.5)), 0.28,
                      -0.14 + 0.22 * std::cos(angle) * sine);
        },
        32, kFish);
}

// A black hole, seen from the side the nose points at. The disc of hot gas around it passes in
// front as a flat plate, but its far side climbs over the hole: that is how the hole bends its
// light. Every line runs a little past its own start: the drone is a bit behind the light, and
// there would be a gap.
void black_hole(Pen& pen) {
    constexpr double kTilt = 0.08;
    const auto at = [](double right, double nearer, double up) {
        const double x = right * std::cos(kTilt) - up * std::sin(kTilt);
        const double z = right * std::sin(kTilt) + up * std::cos(kTilt);
        // Narrower and less deep on paper: by the calibration of 2026-12-14, a metre sideways and a
        // metre forward really were 1.3 and 1.4 times as long as a metre up.
        return lpd::Vec3{-0.78 * x, 0.72 * nearer, z};
    };
    // The last light that still gets away: a ring around the hole.
    trace(pen,
          [&](double t) {
              const double angle = kTurn * (0.25 + 1.04 * t);
              return at(0.36 * std::cos(angle), 0.0, 0.36 * std::sin(angle));
          },
          50, {.g = 50, .b = 255});

    // One turn of the disc: from its left tip along the near side, and back over the hole.
    const auto turn = [&](double wide, double arch, double drop, std::uint8_t green) {
        const auto where = [&](double t) {
            if (t < 0.5) {
                const double angle = kTurn * t;
                return at(-wide * std::cos(angle), 0.80 * wide * std::sin(angle),
                          -drop * std::sin(angle));
            }
            const double half = 2.0 * t - 1.0;  // more points at the tips, where the line turns
            const double angle = kTurn / 2.0 * (half - 0.85 * std::sin(kTurn * half) / kTurn);
            const double tip = std::min(angle, kTurn / 2.0 - angle) / 0.13;
            const double radius = arch + (wide - arch) / (1.0 + tip * tip);
            return at(radius * std::cos(angle), -0.25 * std::tanh(tip), radius * std::sin(angle));
        };
        trace(pen, [&](double t) { return where(std::fmod(1.06 * t, 1.0)); }, 130,
              {.r = 255, .g = green});
    };
    // Hottest close to the hole: from gold to deep red.
    turn(0.63, 0.48, 0.02, 90);
    turn(0.73, 0.60, 0.08, 60);
    turn(0.83, 0.72, 0.14, 32);
    turn(0.93, 0.84, 0.20, 8);
}

// A water lily that opens above the water: three crowns of petals inside each other, all in the
// full depth of the space. Every crown is one closed line that goes up and down each petal in turn.
void water_lily(Pen& pen) {
    const auto at = [](double right, double nearer, double up) {
        // The same proportions as the black hole, and less deep than wide to fit the space.
        return lpd::Vec3{-0.78 * right, 0.72 * 0.68 * nearer, up};
    };
    const auto ripple = [&](double radius) {
        trace(pen,
              [&](double t) {
                  const double angle = kTurn * (0.5 + 1.04 * t);
                  return at(radius * std::cos(angle), radius * std::sin(angle), -0.58);
              },
              60, {.g = 50, .b = 255});
    };
    struct Crown {
        int petals;
        double foot, reach;   // how far from the middle a petal begins and ends
        double height, bend;  // how high it comes; more bend is a flatter start
        double turned;        // where the first petal points, in turns
    };
    const auto crown = [&](const Crown& c, lpd::Rgbw color) {
        const auto where = [&](double t) {
            const double place = t * c.petals;
            const double petal = std::floor(place);
            const double side = 2.0 * (place - petal) - 1.0;  // -1 to 0 goes up, 0 to 1 down
            const double out = 0.5 + 0.5 * std::cos(kTurn / 2.0 * side);
            const double wide = 0.42 * std::pow(1.0 - std::pow(out, 2.4), 0.75) / c.petals;
            const double angle =
                kTurn * (c.turned + petal / c.petals + (side < 0.0 ? -wide : wide));
            const double radius = c.foot + (c.reach - c.foot) * out;
            return at(radius * std::cos(angle), radius * std::sin(angle),
                      -0.34 + c.height * std::pow(out, c.bend));
        };
        trace(pen, [&](double t) { return where(1.01 * t); }, 40 * c.petals, color);
    };
    ripple(0.93);
    ripple(0.62);
    // Odd numbers, so that the petals at the back show between the ones in front.
    crown({.petals = 7, .foot = 0.24, .reach = 0.93, .height = 0.44, .bend = 1.8, .turned = 0.25},
          {.r = 255, .b = 130});
    crown({.petals = 5, .foot = 0.17, .reach = 0.64, .height = 0.82, .bend = 1.3, .turned = 0.75},
          {.r = 255, .g = 30, .b = 40});
    crown({.petals = 3, .foot = 0.10, .reach = 0.30, .height = 1.0, .bend = 1.0, .turned = 0.25},
          {.r = 255, .g = 80});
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
    else if (shape == "sea")
        sea(pen);
    else if (shape == "black-hole")
        black_hole(pen);
    else if (shape == "water-lily")
        water_lily(pen);
    if (pen.path().waypoints.empty()) {
        std::cerr << "Usage: lpd_shape_path tree, rings, knot, butterfly, fox, sea, black-hole or "
                     "water-lily.\n";
        return 1;
    }
    std::cout << "# " << shape << ", made with lpd_shape_path.\n";
    print_path(pen.path());
    return 0;
}
