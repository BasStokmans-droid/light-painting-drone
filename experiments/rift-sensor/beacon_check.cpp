// beacon_check: tries the BeaconFinder on made-up pictures, so it can be checked without a sensor.
//
// Each picture has sensor noise, a bright steady bulb, a mid-bright "hand" moving across, and
// (in most cases) a dim marker that blinks like the firmware: dark for 50 ms every 250 ms. The
// pictures come about 36 a second with some jitter, as from the real sensor. The finder must find
// the dim marker and ignore the bright bulb and the hand; without a marker it must find nothing.

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <format>
#include <random>
#include <vector>

#include "beacon_finder.hpp"
#include "marker_tracker.hpp"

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

bool g_debug = false;  // any argument: print the first follow case picture by picture

struct FollowCase {
    const char* name;
    int marker_brightness;  // 0: no marker
    double marker_radius;
    bool bulb_on_path;   // a bright bulb 60 px from the marker's path
    bool hand_crossing;  // a non-blinking spot crossing the marker's path
};

// 8 seconds: the marker stands still for 2 s (to be found), speeds up for 1 s, then flies circles
// of 250 px radius, one every 2 seconds (about 800 px/s, 22 px per picture). True if, once found,
// it was never lost.
bool follow(const FollowCase& c) {
    constexpr double kCentreX = 640.0;
    constexpr double kCentreY = 480.0;
    constexpr double kCircle = 250.0;
    constexpr double kPi = 3.14159265358979;
    rift::MarkerTracker tracker;
    Noise noise;
    std::vector<unsigned char> frame(rift::kFrameSize);
    double found_at = -1.0;
    int seen = 0;
    int dark = 0;
    double worst_seen = 0.0;
    double worst_dark = 0.0;
    double slowest_frame_ms = 0.0;
    int unconfirmed = 0;  // pictures followed but not confirmed, after it was confirmed once
    bool was_confirmed = false;
    for (int i = 0; i < 8 * 36; ++i) {
        const double t = i / 36.0 + noise.next(3) / 1000.0;
        // Turning speed: 0, then rising evenly to half a circle per second over 1 s, then steady.
        const double angle = t < 2.0   ? 0.0
                             : t < 3.0 ? 0.5 * kPi * (t - 2.0) * (t - 2.0)
                                       : 0.5 * kPi + kPi * (t - 3.0);
        const double mx = kCentreX + kCircle * std::cos(angle);
        const double my = kCentreY + kCircle * std::sin(angle);
        for (auto& p : frame) p = static_cast<unsigned char>(17 + noise.next(2));
        add_disc(frame, 150.0, 150.0, 25.0, 230);  // a bulb far away
        if (c.bulb_on_path) add_disc(frame, kCentreX, kCentreY + kCircle + 60.0, 25.0, 230);
        if (c.hand_crossing) add_disc(frame, kCentreX + kCircle, 100.0 + 150.0 * t, 30.0, 40);
        if (c.marker_brightness > 0 && std::fmod(t + 10.0, 0.25) >= 0.05)
            add_disc(frame, mx, my, c.marker_radius, c.marker_brightness);

        const auto before = std::chrono::steady_clock::now();
        tracker.add_frame(frame, t);
        const double ms =
            std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - before)
                .count();
        slowest_frame_ms = std::max(slowest_frame_ms, ms);

        const rift::MarkerState& s = tracker.state();
        if (g_debug && c.hand_crossing && c.marker_brightness > 0 && t > 0.9 && t < 3.2)
            std::printf("t %.3f on %d true (%.0f,%.0f) st %d at (%.0f,%.0f) c %.0f\n", t,
                        static_cast<int>(std::fmod(t + 10.0, 0.25) >= 0.05), mx, my,
                        static_cast<int>(s.status), s.x, s.y, s.contrast);
        if (s.status == rift::MarkerStatus::searching) continue;
        if (s.confirmed) was_confirmed = true;
        if (was_confirmed && !s.confirmed) ++unconfirmed;
        if (found_at < 0.0) found_at = t;
        const double miss = std::hypot(s.x - mx, s.y - my);
        if (s.status == rift::MarkerStatus::seen) {
            ++seen;
            worst_seen = std::max(worst_seen, miss);
        } else {
            ++dark;
            worst_dark = std::max(worst_dark, miss);
        }
    }
    const int losses = tracker.state().losses;
    const bool confirmed = tracker.state().confirmed;
    const bool ok = c.marker_brightness == 0
                        ? found_at < 0.0
                        : found_at >= 0.0 && found_at < 2.0 && losses == 0 && confirmed &&
                              worst_seen <= 6.0 && unconfirmed == 0;
    std::printf(
        "%-38s %s: found at %.2f s, lost %d times, %sconfirmed, %d seen (off by %.1f px at most), "
        "%d dark (prediction off by %.1f px at most), %d unconfirmed after confirming, slowest "
        "picture %.1f ms\n",
        c.name, ok ? "OK  " : "FAIL", found_at, losses, confirmed ? "" : "not ", seen, worst_seen,
        dark, worst_dark, unconfirmed, slowest_frame_ms);
    return ok;
}

// The trap: the marker is followed, then hidden for half a second while a steady lamp (as bright
// as the marker) sits 30 px away. The follower may grab the lamp then; it must let go of it
// within about a second, because the lamp never blinks, and end up back on the marker.
bool lamp_trap() {
    constexpr double kMarkerX = 640.0;
    constexpr double kMarkerY = 480.0;
    constexpr double kLampX = 670.0;
    rift::MarkerTracker tracker;
    Noise noise;
    std::vector<unsigned char> frame(rift::kFrameSize);
    double on_lamp_since = -1.0;
    double longest_on_lamp = 0.0;
    for (int i = 0; i < 10 * 36; ++i) {
        const double t = i / 36.0 + noise.next(3) / 1000.0;
        for (auto& p : frame) p = static_cast<unsigned char>(17 + noise.next(2));
        add_disc(frame, kLampX, kMarkerY, 8.0, 30);  // the lamp, always on
        const bool hidden = t >= 2.5 && t < 3.0;
        if (!hidden && std::fmod(t + 10.0, 0.25) >= 0.05)
            add_disc(frame, kMarkerX, kMarkerY, 8.0, 30);
        tracker.add_frame(frame, t);
        const rift::MarkerState& s = tracker.state();
        if (g_debug)
            std::printf(
                "t %.3f marker %d st %d conf %d at (%.0f,%.0f) c %.0f due %d r %.0f look %.0f "
                "rej %d\n",
                t, static_cast<int>(!hidden && std::fmod(t + 10.0, 0.25) >= 0.05),
                static_cast<int>(s.status), static_cast<int>(s.confirmed), s.x, s.y, s.contrast,
                static_cast<int>(tracker.debug().expected_dark), tracker.debug().radius,
                tracker.debug().look_contrast, s.rejected);
        const bool on_lamp = s.status != rift::MarkerStatus::searching &&
                             std::hypot(s.x - kLampX, s.y - kMarkerY) < 10.0;
        if (on_lamp && on_lamp_since < 0.0) on_lamp_since = t;
        if (!on_lamp) on_lamp_since = -1.0;
        if (on_lamp) longest_on_lamp = std::max(longest_on_lamp, t - on_lamp_since);
    }
    const rift::MarkerState& s = tracker.state();
    const bool back_on_marker = s.status != rift::MarkerStatus::searching && s.confirmed &&
                                std::hypot(s.x - kMarkerX, s.y - kMarkerY) < 6.0;
    const bool ok = longest_on_lamp <= 1.2 && back_on_marker;
    std::printf("%-38s %s: on the lamp for %.2f s at most, %s at the end, %d lamps rejected\n",
                "hidden marker, steady lamp 30 px away", ok ? "OK  " : "FAIL", longest_on_lamp,
                back_on_marker ? "back on the marker" : "NOT back on the marker", s.rejected);
    return ok;
}

// Missed blinks: the marker is found and confirmed, then for a while some of its blinks don't
// show up in the pictures (lost USB frames, the drone's own infrared next to it filling in the
// dark moment). A confirmed marker must not be dropped for that: it is still where it was.
// With keep false: it never blinks again (it is a lamp now), so it must be dropped within 3.5 s.
bool missed_blinks(int missed_in_a_row, bool keep) {
    constexpr double kMarkerX = 640.0;
    constexpr double kMarkerY = 480.0;
    rift::MarkerTracker tracker;
    Noise noise;
    std::vector<unsigned char> frame(rift::kFrameSize);
    bool confirmed_at_4s = false;
    double dropped_at = -1.0;
    int unconfirmed = 0;  // pictures after 4 s in which it was not confirmed
    for (int i = 0; i < 10 * 36; ++i) {
        const double t = i / 36.0 + noise.next(3) / 1000.0;
        for (auto& p : frame) p = static_cast<unsigned char>(17 + noise.next(2));
        // From 4 s on, this many blinks in a row stay bright, then one shows, and so on.
        const int blink = static_cast<int>((t + 10.0) / 0.25);
        const bool blink_hidden = t >= 4.0 && blink % (missed_in_a_row + 1) != 0;
        if (blink_hidden || std::fmod(t + 10.0, 0.25) >= 0.05)
            add_disc(frame, kMarkerX, kMarkerY, 8.0, 30);
        tracker.add_frame(frame, t);
        if (t < 4.0)
            confirmed_at_4s = tracker.state().confirmed;
        else if (!tracker.state().confirmed)
            ++unconfirmed;
        if (dropped_at < 0.0 && tracker.state().losses > 0) dropped_at = t;
    }
    const rift::MarkerState& s = tracker.state();
    const bool ok = confirmed_at_4s && (keep ? s.losses == 0 && unconfirmed == 0
                                             : dropped_at > 4.0 && dropped_at < 7.5);
    std::printf(
        "%-46s %s: lost %d times (first at %.2f s), %d pictures unconfirmed after 4 s\n",
        keep ? std::format("{} of every {} blinks missed", missed_in_a_row, missed_in_a_row + 1)
                   .c_str()
             : "never blinks again from 4 s",
        ok ? "OK  " : "FAIL", s.losses, dropped_at, unconfirmed);
    return ok;
}

// As the front sensor saw the flight of 2026-12-13: 50 pictures a second of which a quarter never
// arrives and the rest up to 10 ms late, a marker of only 20 grey levels that flickers and floats
// about slowly, a steady speck near it, and its own light on the floor, bigger and brighter. For 40
// s it must hardly lose the marker, and never take the speck or the reflection for it.
bool faint_marker(unsigned seed, bool speck, bool reflection) {
    constexpr double kSeconds = 40.0;
    std::mt19937 random(seed);
    std::uniform_real_distribution<double> chance(0.0, 1.0);
    rift::MarkerTracker tracker;
    Noise noise;
    std::vector<unsigned char> frame(rift::kFrameSize);
    int blind = 0;
    int wrong = 0;
    int pictures = 0;
    double longest_blind_s = 0.0;
    double last_right_s = 4.0;
    double flown_s = 0.0;
    double last_t = 0.0;
    for (int i = 0; i < static_cast<int>(kSeconds * 50.0); ++i) {
        const double t = i / 50.0;
        // Now and then a picture waits, and arrives together with the next one.
        const double late_s = chance(random) < 0.2 ? 0.0195 : 0.010 * chance(random);
        const double flicker = chance(random);
        if (chance(random) < 0.26) continue;  // never arrived
        // Found while still on the floor. Lost: the drone waits in place.
        if (t > 4.0 && tracker.state().confirmed) flown_s += t - last_t;
        last_t = t;
        const double mx = 620.0 + 80.0 * std::sin(0.9 * flown_s) + 6.0 * std::sin(5.0 * flown_s);
        const double my = 490.0 + 15.0 * std::sin(0.6 * flown_s);
        for (auto& p : frame) p = static_cast<unsigned char>(5 + noise.next(2));
        if (speck) add_disc(frame, 740.0, 500.0, 3.0, 14);
        if (std::fmod(t + 10.0, 0.25) >= 0.05) {
            // Now and then hardly visible for one picture.
            const int brightness = flicker < 0.06 ? 7 : 14 + static_cast<int>(10.0 * flicker);
            add_disc(frame, mx, my, 5.0, brightness);
            if (reflection) add_disc(frame, mx - 130.0, my + 335.0, 20.0, 25);
        }
        tracker.add_frame(frame, t + late_s);
        if (t < 4.0) continue;
        ++pictures;
        const rift::MarkerState& s = tracker.state();
        const bool right = std::hypot(s.x - mx, s.y - my) < 20.0;
        if (s.confirmed && right) {
            last_right_s = t;
        } else {
            ++blind;
            if (s.confirmed) ++wrong;
            longest_blind_s = std::max(longest_blind_s, t - last_right_s);
        }
    }
    const bool ok = blind <= pictures / 10 && wrong == 0 && longest_blind_s < 2.5;
    std::printf(
        "%-46s %s: without it %.1f%% of the time, %.1f s at most, %d pictures on a wrong "
        "spot, lost %d times\n",
        std::format("flight {}{}{}", seed, speck ? ", speck" : "", reflection ? ", reflection" : "")
            .c_str(),
        ok ? "OK  " : "FAIL", 100.0 * blind / pictures, longest_blind_s, wrong,
        tracker.state().losses);
    return ok;
}

// Picked up from the floor: the marker is gone for 2 s while its light on the floor blinks on, so
// the tracker follows that. Back in view, 300 px higher, the marker must win within 3 s.
bool picked_up() {
    rift::MarkerTracker tracker;
    Noise noise;
    std::vector<unsigned char> frame(rift::kFrameSize);
    bool fooled = false;
    double back_s = -1.0;
    for (int i = 0; i < 10 * 40; ++i) {
        const double t = i / 40.0 + noise.next(3) / 1000.0;
        for (auto& p : frame) p = static_cast<unsigned char>(5 + noise.next(2));
        if (std::fmod(t + 10.0, 0.25) >= 0.05) {
            if (t < 3.0) add_disc(frame, 545.0, 800.0, 5.0, 20);
            if (t >= 3.0) add_disc(frame, 545.0, 815.0, 8.0, 25);
            if (t >= 5.0) add_disc(frame, 560.0, 500.0, 5.0, 20);
        }
        tracker.add_frame(frame, t);
        const rift::MarkerState& s = tracker.state();
        if (t < 5.0) fooled = s.confirmed && s.y > 700.0;
        if (back_s < 0.0 && t >= 5.0 && s.confirmed && s.y < 510.0) back_s = t - 5.0;
    }
    const bool ok = fooled && back_s > 0.0 && back_s < 3.0 && tracker.state().y < 510.0;
    std::printf("%-46s %s: on the floor first: %s, on the marker after %.1f s\n",
                "picked up, its light on the floor", ok ? "OK  " : "FAIL", fooled ? "yes" : "no",
                back_s);
    return ok;
}

// Hovering for 20 s with a light that stays on right next to it, then flying away from it.
bool next_to_a_steady_light() {
    std::mt19937 random(3);
    std::uniform_real_distribution<double> chance(0.0, 1.0);
    rift::MarkerTracker tracker;
    Noise noise;
    std::vector<unsigned char> frame(rift::kFrameSize);
    int blind = 0;
    int pictures = 0;
    double off = 0.0;
    for (int i = 0; i < 25 * 50; ++i) {
        const double t = i / 50.0;
        if (chance(random) < 0.2) continue;  // never arrived
        const double mx = 587.0 + 6.0 * std::sin(0.8 * t) + 80.0 * std::max(0.0, t - 20.0);
        for (auto& p : frame) p = static_cast<unsigned char>(5 + noise.next(2));
        add_disc(frame, 589.0, 497.0, 4.0, 16);
        if (std::fmod(t + 10.0, 0.25) >= 0.05) add_disc(frame, mx, 491.0, 5.0, 20);
        tracker.add_frame(frame, t);
        const rift::MarkerState& s = tracker.state();
        if (t < 4.0) continue;
        ++pictures;
        off = std::hypot(s.x - mx, s.y - 491.0);
        if (!s.confirmed || off > 20.0) ++blind;
    }
    const bool ok = blind <= pictures / 20 && off < 20.0;
    std::printf(
        "%-46s %s: without it %.1f%% of the time, rejected %d times, off by %.0f px at the end\n",
        "hovering next to a steady light", ok ? "OK  " : "FAIL", 100.0 * blind / pictures,
        tracker.state().rejected, off);
    return ok;
}

}  // namespace

int main(int argc, char**) {
    g_debug = argc > 1;
    std::printf("Finding a marker that stands still:\n");
    const Case cases[] = {
        {"marker +30, radius 8 px", 30, 8.0},
        {"dim marker +8, radius 6 px", 8, 6.0},
        {"far marker +10, radius 3 px", 10, 3.0},
        {"no marker (must find nothing)", 0, 0.0},
    };
    bool all = true;
    for (const Case& c : cases) all = run(c) && all;

    std::printf(
        "\nFollowing a moving marker (still for 2 s, speeding up for 1 s, then circles at about "
        "800 px/s):\n");
    const FollowCase follow_cases[] = {
        {"marker +30, radius 8 px", 30, 8.0, false, false},
        {"dim, far marker +10, radius 3 px", 10, 3.0, false, false},
        {"bright bulb next to the path", 30, 8.0, true, false},
        {"a non-blinking spot crossing the path", 30, 8.0, false, true},
        {"no marker (must follow nothing)", 0, 0.0, true, true},
    };
    for (const FollowCase& c : follow_cases) all = follow(c) && all;

    std::printf("\nNot getting stuck on a lamp:\n");
    all = lamp_trap() && all;

    std::printf("\nKeeping a confirmed marker whose blinks are sometimes missed:\n");
    for (int missed : {2, 4, 8}) all = missed_blinks(missed, true) && all;
    std::printf("\nStill dropping a confirmed marker that stops blinking for good:\n");
    all = missed_blinks(1000, false) && all;
    std::printf("\nA faint marker, with lost pictures, a speck and a reflection:\n");
    for (const unsigned seed : {1u, 2u}) {
        all = faint_marker(seed, false, false) && all;
        all = faint_marker(seed, true, false) && all;
        all = faint_marker(seed, true, true) && all;
    }
    all = picked_up() && all;
    all = next_to_a_steady_light() && all;
    return all ? 0 : 1;
}
