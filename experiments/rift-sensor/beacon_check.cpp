// beacon_check: tries the BeaconFinder on made-up pictures, so it can be checked without a sensor.
//
// Each picture has sensor noise, a bright steady bulb, a mid-bright "hand" moving across, and
// (in most cases) a dim marker that blinks like the firmware: dark for 50 ms every 250 ms. The
// pictures come about 36 a second with some jitter, as from the real sensor. The finder must find
// the dim marker and ignore the bright bulb and the hand; without a marker it must find nothing.

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

#include "beacon_finder.hpp"

namespace {

// A small, repeatable random number generator: the same "noise" every run.
struct Noise {
    unsigned state = 12345;
    int next(int range) {  // -range .. +range
        state = state * 1664525u + 1013904223u;
        return static_cast<int>((state >> 8) % static_cast<unsigned>(2 * range + 1)) - range;
    }
};

void add_disc(std::vector<unsigned char>& frame, double cx, double cy, double radius, int add) {
    for (int y = static_cast<int>(cy - radius); y <= static_cast<int>(cy + radius); ++y) {
        for (int x = static_cast<int>(cx - radius); x <= static_cast<int>(cx + radius); ++x) {
            if (x < 0 || y < 0 || x >= rift::kWidth || y >= rift::kHeight) continue;
            if ((x - cx) * (x - cx) + (y - cy) * (y - cy) > radius * radius) continue;
            auto& p =
                frame[static_cast<std::size_t>(y) * rift::kWidth + static_cast<std::size_t>(x)];
            p = static_cast<unsigned char>(std::min(255, p + add));
        }
    }
}

struct Case {
    const char* name;
    int marker_brightness;  // how much the marker adds when it is on; 0: no marker
    double marker_radius;
};

// Runs 3 seconds of pictures; true if the finder did what it should in the last 2.
bool run(const Case& c) {
    constexpr double kMarkerX = 900.0;
    constexpr double kMarkerY = 600.0;
    rift::BeaconFinder finder;
    Noise noise;
    std::vector<unsigned char> frame(rift::kFrameSize);
    int searches = 0;
    int right = 0;
    double worst_miss = 0.0;
    for (int i = 0; i < 3 * 36; ++i) {
        const double t = i / 36.0 + noise.next(3) / 1000.0;  // +- 3 ms jitter
        for (auto& p : frame) p = static_cast<unsigned char>(17 + noise.next(2));
        add_disc(frame, 300.0, 300.0, 25.0, 230);                                        // the bulb
        add_disc(frame, 200.0 + 300.0 * t, 750.0 + 40.0 * std::sin(5.0 * t), 40.0, 40);  // hand
        const bool marker_on = std::fmod(t + 10.0, 0.25) >= 0.05;
        if (c.marker_brightness > 0 && marker_on)
            add_disc(frame, kMarkerX, kMarkerY, c.marker_radius, c.marker_brightness);
        finder.add_frame(frame, t);
        if (t < 1.0) continue;  // the first second fills the history
        const rift::BeaconSpot spot = finder.find();
        ++searches;
        if (c.marker_brightness == 0) {
            if (!spot.found) ++right;
            continue;
        }
        if (!spot.found) continue;
        const double miss = std::hypot(spot.x - kMarkerX, spot.y - kMarkerY);
        worst_miss = std::max(worst_miss, miss);
        if (miss <= 8.0) ++right;
    }
    const bool ok = right == searches;
    std::printf("%-34s %s: %d of %d searches right, furthest off %.1f px\n", c.name,
                ok ? "OK  " : "FAIL", right, searches, worst_miss);
    return ok;
}

}  // namespace

int main() {
    const Case cases[] = {
        {"marker +30, radius 8 px", 30, 8.0},
        {"dim marker +8, radius 6 px", 8, 6.0},
        {"far marker +10, radius 3 px", 10, 3.0},
        {"no marker (must find nothing)", 0, 0.0},
    };
    bool all = true;
    for (const Case& c : cases) all = run(c) && all;
    return all ? 0 : 1;
}
