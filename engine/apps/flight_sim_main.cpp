// lpd_flight_sim: flies the Rift flight steps in a simulated room (RiftSim) with the real flight
// code (HoldSession), so circles and paths can be tried and tuned while the drone charges.
// The same steps as the keys in a real flight: Space (take control), C (calibrate), hold,
// V (upright circle), hold, O (flat circle), hold, and with --path P (the path), hold. For each
// it prints, per second, how far the drone really was from the line it should draw, and how it
// ended.
//
//   lpd_flight_sim                one flight, seed 1, with the table per second
//   lpd_flight_sim --runs 20      20 flights with different gusts and losses, summary only
//   lpd_flight_sim --calm         no gusts, no noise, no losses: the code's own error only
//   --old-height-check            the height check as flown on 2026-12-03
//   --gusts X                     X times the gusts measured on 2026-12-03
//   --cal-speed MPS, --cal-move S, --cal-settle S: the calibration flight's moves
//   --seed N, --side-distance M, --side-height M, --front-distance M: change the simulated room
//   --real-room                   the copy of the real room, with its crooked sensors
//   --on-path M, --wait-path M     when a path waits for the drone, with the light off
//   --gain X, --deadband M: how the drone is steered along a path
//   --drift MPS                   the drone drifts right by itself (minus: left)
//   --learn X                     how fast the push against the drift is learned (0: never)
//   --hold-first S                holds home this long before C, with the calibration of an
//                                 earlier flight, as in a real one
//   --path FILE                   also fly this path (P), after the circles (see paths/)

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <format>
#include <fstream>
#include <functional>
#include <iostream>
#include <iterator>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "lpd/circle_path.hpp"
#include "lpd/hold_session.hpp"
#include "lpd/real_room.hpp"
#include "lpd/rift_sim.hpp"

namespace {

struct Options {
    lpd::RiftSimParams sim;
    lpd::HoldSessionParams session{.with_side = true};
    int runs = 1;
    double hold_first_s = 0.0;
    std::optional<lpd::Show> path;  // --path FILE: also flown, after the circles
};

bool parse(int argc, char** argv, Options& options) {
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg = argv[i];
        const auto number = [&](double& out) {
            if (i + 1 >= argc) return false;
            out = std::atof(argv[++i]);
            return true;
        };
        double value = 0.0;
        if (arg ==
            "--old-height-check") {  // as flown on 2026-12-03: 15 cm, nothing for perspective
            options.session.height_disagreement_m = 0.15;
            options.session.height_disagreement_per_m = 0.0;
        } else if (arg == "--calm") {
            options.sim.drone.gust_mps = {};
            options.sim.noise_px = 0.0;
            options.sim.front_losses_per_s = options.sim.side_losses_per_s = 0.0;
        } else if (arg == "--cal-speed" && number(value)) {
            options.session.calibration.speed_mps = value;
        } else if (arg == "--cal-move" && number(value)) {
            options.session.calibration.move_s = value;
        } else if (arg == "--cal-settle" && number(value)) {
            options.session.calibration.settle_s = value;
        } else if (arg == "--real-room") {
            const lpd::RiftSimParams room = lpd::room_of_13_dec().sensors();
            options.sim.front_camera = room.front_camera;
            options.sim.side_camera = room.side_camera;
            options.session.fence_m = 2.0;  // its walls are marked: no fence around home
        } else if (arg == "--on-path" && number(value)) {
            options.session.on_path_m = value;
        } else if (arg == "--wait-path" && number(value)) {
            options.session.wait_path_m = value;
        } else if (arg == "--light-ahead" && number(value)) {
            options.session.light_ahead_s = value;
        } else if (arg == "--gain" && number(value)) {
            options.session.hold.gain_per_s = value;
        } else if (arg == "--deadband" && number(value)) {
            options.session.hold.deadband_m = value;
        } else if (arg == "--drift" && number(value)) {
            options.sim.drone.drift_mps.x = value;
        } else if (arg == "--hold-first" && number(value)) {
            options.hold_first_s = value;
        } else if (arg == "--learn" && number(value)) {
            options.session.learn_per_s2 = value;
        } else if (arg == "--gusts" && number(value)) {  // times the gusts measured on 3 Dec
            options.sim.drone.gust_mps = options.sim.drone.gust_mps * value;
        } else if (arg == "--runs" && number(value)) {
            options.runs = static_cast<int>(value);
        } else if (arg == "--path" && i + 1 < argc) {
            std::ifstream file(argv[++i]);
            const std::string text{std::istreambuf_iterator<char>(file), {}};
            options.path = lpd::path_from_text(text);
            if (!file || !options.path) {
                std::cerr << "Could not read " << argv[i] << "\n";
                return false;
            }
        } else if (arg == "--seed" && number(value)) {
            options.sim.seed = static_cast<unsigned>(value);
        } else if (arg == "--side-distance" && number(value)) {
            options.sim.side_distance_m = value;
        } else if (arg == "--side-height" && number(value)) {
            options.sim.side_height_m = value;
        } else if (arg == "--front-distance" && number(value)) {
            options.sim.front_distance_m = value;
        } else {
            std::cerr << "Unknown option " << arg << ". See the top of flight_sim_main.cpp.\n";
            return false;
        }
    }
    return true;
}

// The distance from a point to the nearest point of a path's line.
double distance_to(const lpd::Show& path, const lpd::Vec3& at) {
    double nearest_m = lpd::length(at - path.waypoints.front().position_m);
    for (std::size_t i = 1; i < path.waypoints.size(); ++i) {
        const lpd::Vec3 a = path.waypoints[i - 1].position_m;
        const lpd::Vec3 along = path.waypoints[i].position_m - a;
        const double squared = dot(along, along);
        const double t = squared > 0.0 ? std::clamp(dot(at - a, along) / squared, 0.0, 1.0) : 0.0;
        nearest_m = std::min(nearest_m, lpd::length(at - (a + along * t)));
    }
    return nearest_m;
}

// The same to its nearest lit line, or any line if the path has no light.
double lit_distance(const lpd::Show& path, const lpd::Vec3& at) {
    if (!path.has_light()) return distance_to(path, at);
    double nearest_m = 1e9;
    for (std::size_t i = 1; i < path.waypoints.size(); ++i)
        if (!path.waypoints[i - 1].color.is_off())
            nearest_m =
                std::min(nearest_m, distance_to({{path.waypoints[i - 1], path.waypoints[i]}}, at));
    return nearest_m;
}

// How one circle or path went.
struct PathResult {
    bool started = false;
    std::string end;  // how it ended, or why it did not start (HoldSession::path_end)
    double lasted_s = 0.0;
    double worst_m = 0.0;  // farthest from the line it should draw
    double average_m = 0.0;
};

class Flight {
  public:
    Flight(const lpd::RiftSimParams& params, const lpd::HoldSessionParams& session, bool print)
        : sim_(params), session_(session), print_(print) {}

    // Waits, steering, for this many seconds, or until the stage changes if until_stage_changes.
    void fly(double seconds, bool until_stage_changes = false) {
        const lpd::HoldStage stage = session_.stage();
        const double end_s = sim_.time_s() + seconds;
        while (sim_.time_s() < end_s) {
            step();
            if (until_stage_changes && session_.stage() != stage) return;
        }
    }

    bool calibrate(double hold_first_s) {
        if (hold_first_s > 0.0)  // the file of 2026-12-12
            session_.set_calibration({.right = {-270.5},
                                      .up = {-221.5},
                                      .forward = lpd::AxisScale{-207.5},
                                      .side_up = lpd::AxisScale{-216.2}});
        session_.take_control();
        fly(std::max(2.0, hold_first_s));
        // Like pressing C again until both sensors see the marker.
        while (!session_.start_calibration(sim_.time_s(), sim_.front(), sim_.side())) {
            if (sim_.time_s() > hold_first_s + 30.0) return false;
            fly(0.5);
        }
        fly(120.0, true);
        if (!session_.calibrator().result()) {
            if (print_)
                std::cout << "Calibration refused: " << session_.calibrator().failure() << "\n";
            return false;
        }
        if (print_) {
            const auto& c = *session_.calibration();
            std::cout << std::format(
                "Calibrated at {:.0f} s: right {:.0f}, up {:.0f}, forward {:.0f}, side up {:.0f} "
                "px/m\n",
                sim_.time_s(), c.right.px_per_m, c.up.px_per_m, c.forward->px_per_m,
                c.side_up->px_per_m);
        }
        return true;
    }

    // How far each calibrated scale is from the simulated room's true one, in percent, worst of
    // right, up and forward. Zero without a calibration.
    double calibration_error_percent(const lpd::RiftSimParams& room) const {
        if (!session_.calibration()) return 0.0;
        const auto& c = *session_.calibration();
        const auto off = [](double measured, double truth) {
            return 100.0 * std::abs(std::abs(measured) / truth - 1.0);
        };
        return std::max({off(c.right.px_per_m, room.front_right_px_per_m),
                         off(c.up.px_per_m, room.front_up_px_per_m),
                         off(c.forward->px_per_m, room.side_forward_px_per_m)});
    }

    // Holds home for this long and prints how still it stayed (rms per direction, in cm), to
    // compare with the real flight: 4.5 right, 2.2 up, 3.6 forward on 2026-12-03.
    void hold_stats(double seconds) {
        double r = 0.0, u = 0.0, f = 0.0;
        int n = 0;
        const double end_s = sim_.time_s() + seconds;
        while (sim_.time_s() < end_s) {
            step();
            const lpd::Vec3& at = sim_.position_m();
            r += at.x * at.x;
            u += at.z * at.z;
            f += at.y * at.y;
            ++n;
        }
        std::cout << std::format("Hold: rms right {:.1f} cm, up {:.1f} cm, forward {:.1f} cm\n",
                                 100.0 * std::sqrt(r / n), 100.0 * std::sqrt(u / n),
                                 100.0 * std::sqrt(f / n));
    }

    // Flies a path (a circle, or one from a file) with the key's own call, and measures how far
    // the drone really was from the line it should draw: the distance to the nearest point of
    // the path, so a pause (which shifts the path's clock) does not count as being off.
    PathResult fly_path(const std::function<bool(double)>& start, const lpd::Show& path,
                        const char* label) {
        PathResult result;
        // Like pressing the key again for up to 2 s when it is refused (a missed blink).
        const double first_try_s = sim_.time_s();
        while (!start(sim_.time_s())) {
            if (sim_.time_s() - first_try_s > 2.0) {
                result.end = session_.path_end();
                return result;
            }
            step();
        }
        const double start_s = sim_.time_s();
        result.started = true;
        // Of a path with light only the lit lines count: nobody sees the rest.
        const bool has_light = path.has_light();
        double sum_m = 0.0;
        int counted = 0;
        double second_worst_m = 0.0;
        int second = 0;
        int untrusted = 0;  // rounds this second in which a sensor was not trusted
        while (session_.stage() == lpd::HoldStage::kFollowing) {
            step();
            const double t = sim_.time_s() - start_s;
            const lpd::Vec3& at = sim_.position_m();
            const double off_m = distance_to(path, at);
            result.worst_m = std::max(result.worst_m, off_m);
            second_worst_m = std::max(second_worst_m, off_m);
            if (!has_light || !session_.path_light().is_off()) {
                sum_m += lit_distance(path, at);
                ++counted;
            }
            if (session_.front_trust() != lpd::SensorTrust::kTrusted ||
                session_.side_trust() != lpd::SensorTrust::kTrusted)
                ++untrusted;
            if (print_ && static_cast<int>(t) > second) {
                std::cout << std::format(
                    "  {} s{:2}: max off {:4.1f} cm at ({:+.2f} right, {:+.2f} forward, {:+.2f} "
                    "up), {:2} of 50 rounds a sensor untrusted{}\n",
                    label, second, 100.0 * second_worst_m, at.x, at.y, at.z, untrusted,
                    session_.caution().empty() ? "" : "  " + session_.caution());
                second = static_cast<int>(t);
                second_worst_m = 0.0;
                untrusted = 0;
            }
        }
        result.lasted_s = sim_.time_s() - start_s;
        result.average_m = counted ? sum_m / counted : 0.0;
        result.end = session_.path_end();
        return result;
    }

    PathResult circle(lpd::CirclePlane plane) {
        return fly_path([&](double now_s) { return session_.start_circle(now_s, plane); },
                        lpd::circle_as_path({}, plane),
                        plane == lpd::CirclePlane::kVertical ? "V" : "O");
    }

    PathResult path(const lpd::Show& path) {
        return fly_path([&](double now_s) { return session_.start_path(now_s, path); }, path, "P");
    }

  private:
    void step() { sim_.step(session_.update(sim_.time_s(), sim_.front(), sim_.side())); }

    lpd::RiftSim sim_;
    lpd::HoldSession session_;
    bool print_;
};

void report(const char* name, const PathResult& r) {
    std::cout << std::format(
        "  {}: {}, {:.1f} s, off by {:.1f} cm on average, {:.1f} cm at worst\n", name, r.end,
        r.lasted_s, 100.0 * r.average_m, 100.0 * r.worst_m);
}

}  // namespace

int main(int argc, char** argv) {
    Options options;
    if (!parse(argc, argv, options)) return 2;
    const bool print = options.runs == 1;
    int finished = 0;
    int tried = 0;
    int calibrated = 0;
    double worst_m = 0.0;
    double path_average_sum_m = 0.0;
    int paths = 0;
    double calibration_error_sum = 0.0;
    double calibration_error_worst = 0.0;
    for (int run = 0; run < options.runs; ++run) {
        lpd::RiftSimParams params = options.sim;
        params.seed = options.sim.seed + static_cast<unsigned>(run);
        params.drone.seed = params.seed;
        Flight flight(params, options.session, print);
        if (!flight.calibrate(options.hold_first_s)) continue;
        ++calibrated;
        const double error = flight.calibration_error_percent(params);
        calibration_error_sum += error;
        calibration_error_worst = std::max(calibration_error_worst, error);
        flight.fly(5.0);
        if (print) flight.hold_stats(60.0);
        std::vector<std::pair<const char*, PathResult>> results;
        if (print) std::cout << "Upright circle (V):\n";
        results.emplace_back("upright circle", flight.circle(lpd::CirclePlane::kVertical));
        flight.fly(5.0);
        if (print) std::cout << "Flat circle (O):\n";
        results.emplace_back("flat circle", flight.circle(lpd::CirclePlane::kHorizontal));
        flight.fly(5.0);
        if (options.path) {
            if (print) std::cout << "Path (P):\n";
            results.emplace_back("path", flight.path(*options.path));
            flight.fly(5.0);
        }
        const auto done = [](const PathResult& r) { return r.end.ends_with(" done"); };
        bool all_done = true;
        for (const auto& [name, result] : results) {
            ++tried;
            finished += done(result);
            all_done = all_done && done(result);
            worst_m = std::max(worst_m, result.worst_m);
            if (std::string_view(name) == "path" && result.started) {
                path_average_sum_m += result.average_m;
                ++paths;
            }
        }
        if (print || !all_done) {
            if (!print) std::cout << "run " << run << ":\n";
            for (const auto& [name, result] : results) report(name, result);
        }
    }
    std::cout << std::format(
        "{} of {} calibrations worked, scales off by {:.0f}% on average (worst direction), {:.0f}% "
        "at worst\n{} of {} circles and paths flown to the end; worst {:.1f} cm off the line\n",
        calibrated, options.runs, calibrated ? calibration_error_sum / calibrated : 0.0,
        calibration_error_worst, finished, tried, 100.0 * worst_m);
    if (paths > 0)
        std::cout << std::format("The {} paths: off by {:.1f} cm on average\n", paths,
                                 100.0 * path_average_sum_m / paths);
    return 0;
}
