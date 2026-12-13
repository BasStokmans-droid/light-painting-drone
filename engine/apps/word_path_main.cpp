// lpd_word_path: writes a word as a path the tracker can fly with P. The light stays on as long as
// possible, as with a pen: every time it goes off, the drone has to find the start of the next line
// again. Afterwards short rays around the word, coming out of it toward the viewer. Readable from
// the front sensor, where the photo camera stands, or with --side from the side sensor. The drone
// faces the front sensor either way.
//
//   lpd_word_path RiVET > paths/word.txt
//   --width M, --height M   the size of all letters together (default 0.85 and 0.32)
//   --side                  readable from the side sensor
//   --rays N                how many rays (default 12; 0: none)
//   --corner S              how long to stop at a sharp corner (default 0.5)

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <format>
#include <iostream>
#include <map>
#include <numbers>
#include <string>
#include <string_view>
#include <vector>

#include "lpd/color.hpp"
#include "lpd/show.hpp"

namespace {

constexpr double kDraw_mps = 0.10;    // slow, so the drone follows closely
constexpr double kTravel_mps = 0.14;  // dark, between lines
constexpr double kSettle_s = 1.2;     // dark, at the start of a line: the drone overshoots a turn
// In letter heights:
constexpr double kRayGap = 0.15;    // from the word to the rays
constexpr double kRay = 0.25;       // how long a ray is
constexpr double kRayDepth = 0.25;  // and how far its end comes toward the viewer
constexpr lpd::Rgbw kLetters{.r = 170, .b = 255};
constexpr lpd::Rgbw kRays{.g = 50, .b = 255};

// A place on the sheet the word is written on: x to the viewer's right, y up.
struct Spot {
    double x = 0.0;
    double y = 0.0;
};
using Line = std::vector<Spot>;

struct Letter {
    double width = 1.0;
    std::vector<Line> lines;
};

Line arc(const Spot& middle, double width, double height, double from_degrees, double to_degrees) {
    Line line;
    constexpr int kSteps = 12;
    for (int i = 0; i <= kSteps; ++i) {
        const double angle =
            (from_degrees + (to_degrees - from_degrees) * i / kSteps) * std::numbers::pi / 180.0;
        line.push_back({middle.x + width * std::cos(angle), middle.y + height * std::sin(angle)});
    }
    return line;
}

// Letters in a box from (0, 0) to (width, 1), each line drawn without lifting the light.
const std::map<char, Letter>& letters() {
    static const std::map<char, Letter> all = [] {
        Line r{{0.0, 0.0}, {0.0, 1.0}};
        const Line bowl = arc({0.35, 0.75}, 0.45, 0.25, 90.0, -90.0);
        r.insert(r.end(), bowl.begin(), bowl.end());
        r.insert(r.end(), {{0.0, 0.5}, {0.85, 0.0}});
        return std::map<char, Letter>{
            {'V', {1.0, {{{0.0, 1.0}, {0.5, 0.0}, {1.0, 1.0}}}}},
            {'E',
             {0.75,
              {{{0.75, 1.0}, {0.0, 1.0}, {0.0, 0.0}, {0.75, 0.0}}, {{0.6, 0.5}, {0.0, 0.5}}}}},
            {'R', {0.85, {r}}},
            {'i', {0.2, {{{0.1, 0.0}, {0.1, 0.95}}, arc({0.1, 1.25}, 0.1, 0.1, -90.0, 270.0)}}},
            {'T', {1.0, {{{0.0, 1.0}, {1.0, 1.0}}, {{0.5, 1.0}, {0.5, 0.0}}}}},
            {'Y', {0.9, {{{0.45, 0.0}, {0.45, 0.5}, {0.0, 1.0}}, {{0.9, 1.0}, {0.45, 0.5}}}}},
        };
    }();
    return all;
}

// All lines of the word in metres, its middle at (0, 0). Empty if a letter is missing.
std::vector<Line> write_word(const std::string& text, double width_m, double height_m,
                             double gap_m) {
    double width = 0.0;
    for (const char c : text) {
        if (!letters().contains(c)) return {};
        width += letters().at(c).width;
    }
    if (text.empty()) return {};
    const double unit_m = (width_m - gap_m * static_cast<double>(text.size() - 1)) / width;
    if (unit_m <= 0.0) return {};
    std::vector<Line> lines;
    double left_m = -width_m / 2.0;
    for (const char c : text) {
        const Letter& letter = letters().at(c);
        for (Line line : letter.lines) {
            for (Spot& spot : line) spot = {left_m + spot.x * unit_m, (spot.y - 0.5) * height_m};
            lines.push_back(std::move(line));
        }
        left_m += letter.width * unit_m + gap_m;
    }
    return lines;
}

// Whether the line turns sharply at this point, not in the steps of a round line.
bool is_corner(const Line& line, std::size_t i) {
    if (i == 0 || i + 1 >= line.size()) return false;
    const Spot in{line[i].x - line[i - 1].x, line[i].y - line[i - 1].y};
    const Spot out{line[i + 1].x - line[i].x, line[i + 1].y - line[i].y};
    const double turn = std::atan2(in.x * out.y - in.y * out.x, in.x * out.x + in.y * out.y);
    return std::abs(turn) > std::numbers::pi / 4.0;
}

// Builds the path point by point. A point's colour counts from there to the next point.
class Pen {
  public:
    void go(const lpd::Vec3& to, double speed_mps, lpd::Rgbw color) {
        if (path_.waypoints.empty()) {
            path_.waypoints.push_back({0.0, to, color});
            return;
        }
        path_.waypoints.back().color = color;
        const double far_m = lpd::length(to - path_.waypoints.back().position_m);
        if (far_m > 1e-6) add(far_m / speed_mps, to);
    }
    void wait(double seconds, lpd::Rgbw color) {
        path_.waypoints.back().color = color;
        add(seconds, path_.waypoints.back().position_m);
    }
    const lpd::Show& path() const { return path_; }

  private:
    void add(double seconds, const lpd::Vec3& at) {
        path_.waypoints.push_back({path_.waypoints.back().time_s + seconds, at, lpd::kLedOff});
    }
    lpd::Show path_;
};

// The front sensor looks at the drone's nose: the viewer's right is the drone's left. The side
// sensor looks at its left side: the viewer's right is the drone's back.
lpd::Vec3 in_room(bool from_side, const Spot& spot, double toward_viewer_m = 0.0) {
    if (from_side) return {-toward_viewer_m, -spot.x, spot.y};
    return {-spot.x, toward_viewer_m, spot.y};
}

}  // namespace

int main(int argc, char** argv) {
    std::string word;
    double width_m = 0.85;
    double height_m = 0.32;
    double gap_m = 0.10;  // between letters: the drone is up to 8 cm off its line
    int rays = 12;
    double corner_s = 0.5;
    bool from_side = false;
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg = argv[i];
        if (arg == "--width" && i + 1 < argc)
            width_m = std::atof(argv[++i]);
        else if (arg == "--height" && i + 1 < argc)
            height_m = std::atof(argv[++i]);
        else if (arg == "--gap" && i + 1 < argc)
            gap_m = std::atof(argv[++i]);
        else if (arg == "--rays" && i + 1 < argc)
            rays = std::atoi(argv[++i]);
        else if (arg == "--corner" && i + 1 < argc)
            corner_s = std::atof(argv[++i]);
        else if (arg == "--side")
            from_side = true;
        else
            word = arg;
    }
    const std::vector<Line> lines =
        word.empty() ? std::vector<Line>{} : write_word(word, width_m, height_m, gap_m);
    if (lines.empty() || width_m <= 0.0 || height_m <= 0.0) {
        std::cerr << "Usage: lpd_word_path WORD. Letters so far: E R T V Y i.\n";
        return 1;
    }

    Pen pen;
    for (const Line& line : lines) {
        pen.go(in_room(from_side, line.front()), kTravel_mps, lpd::kLedOff);
        pen.wait(kSettle_s, lpd::kLedOff);
        for (std::size_t i = 1; i < line.size(); ++i) {
            pen.go(in_room(from_side, line[i]), kDraw_mps, kLetters);
            if (corner_s > 0.0 && is_corner(line, i)) pen.wait(corner_s, kLetters);
        }
    }
    // Once round the word, from the right, where it ends. In and out by turns, so the next ray
    // starts close by.
    for (int i = 0; i < rays; ++i) {
        const double angle = 2.0 * std::numbers::pi * i / rays;
        const Spot out{std::cos(angle), std::sin(angle)};
        // On the edge of a rounded shape around the word and the dot of the i.
        const double wide_m = width_m / 2.0 + kRayGap * height_m;
        const double high_m =
            height_m / 2.0 + 0.35 * height_m * std::max(out.y, 0.0) + kRayGap * height_m;
        const double far_m = std::pow(
            std::pow(std::abs(out.x) / wide_m, 4.0) + std::pow(std::abs(out.y) / high_m, 4.0),
            -0.25);
        const lpd::Vec3 near = in_room(from_side, {out.x * far_m, out.y * far_m});
        const lpd::Vec3 end = in_room(
            from_side, {out.x * (far_m + kRay * height_m), out.y * (far_m + kRay * height_m)},
            kRayDepth * height_m);
        const bool outward = i % 2 == 0;
        pen.go(outward ? near : end, kTravel_mps, lpd::kLedOff);
        pen.wait(kSettle_s, lpd::kLedOff);
        pen.go(outward ? end : near, kDraw_mps, kRays);
    }

    // From home: the first point.
    const lpd::Vec3 home = pen.path().waypoints.front().position_m;
    std::cout << std::format("# {}, {:.2f} m wide and {:.2f} m high, made with lpd_word_path.\n",
                             word, width_m, height_m)
              << "# time_s  right_m  forward_m  up_m  red green blue white\n";
    for (const lpd::Waypoint& point : pen.path().waypoints) {
        const lpd::Vec3 at = point.position_m - home;
        std::cout << std::format("{:.2f} {:.3f} {:.3f} {:.3f} {} {} {} {}\n", point.time_s, at.x,
                                 at.y, at.z, point.color.r, point.color.g, point.color.b,
                                 point.color.w);
    }
    return 0;
}
