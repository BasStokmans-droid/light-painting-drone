// Shared by the programs that write paths for the tracker: builds one point by point, and prints
// it.
#pragma once

#include <format>
#include <iostream>

#include "lpd/color.hpp"
#include "lpd/show.hpp"

inline constexpr double kDraw_mps = 0.10;    // slow, so the drone follows closely
inline constexpr double kTravel_mps = 0.14;  // dark, between lines
inline constexpr double kSettle_s =
    1.2;  // dark, at the start of a line: the drone overshoots a turn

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

// Goes to the start of a line in the dark and lets the drone come to rest there.
inline void start_line(Pen& pen, const lpd::Vec3& at) {
    pen.go(at, kTravel_mps, lpd::kLedOff);
    pen.wait(kSettle_s, lpd::kLedOff);
}

// The lines of a path file. Places are from home: the first point.
inline void print_path(const lpd::Show& path) {
    const lpd::Vec3 home = path.waypoints.front().position_m;
    std::cout << "# time_s  right_m  forward_m  up_m  red green blue white\n";
    for (const lpd::Waypoint& point : path.waypoints) {
        const lpd::Vec3 at = point.position_m - home;
        std::cout << std::format("{:.2f} {:.3f} {:.3f} {:.3f} {} {} {} {}\n", point.time_s, at.x,
                                 at.y, at.z, point.color.r, point.color.g, point.color.b,
                                 point.color.w);
    }
}
