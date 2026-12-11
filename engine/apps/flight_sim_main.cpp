// lpd_flight_sim: flies the Rift flight steps in a simulated room (RiftSim) with the real flight
// code (HoldSession), so the circle can be tried and tuned while the drone charges.
// The same steps as the keys in a real flight: Space (take control), C (calibrate), hold,
// V (upright circle), hold, O (flat circle), hold. For each circle it prints, per second, how far
// the drone really was from where the circle wanted it, and how the circle ended.
//
//   lpd_flight_sim                one flight, seed 1, with the table per second
//   lpd_flight_sim --runs 20      20 flights with different gusts and losses, summary only
//   lpd_flight_sim --calm         no gusts, no noise, no losses: the code's own error only
//   --old-height-check            the height check as flown on 2026-12-03
//   --gusts X                     X times the gusts measured on 2026-12-03
//   --cal-speed MPS, --cal-move S, --cal-settle S: the calibration flight's moves
//   --seed N, --side-distance M, --side-height M, --front-distance M: change the simulated room

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <format>
#include <iostream>
#include <string>
#include <string_view>

#include "lpd/circle_path.hpp"
#include "lpd/hold_session.hpp"
#include "lpd/rift_sim.hpp"

namespace {

struct Options {
    lpd::RiftSimParams sim;
    lpd::HoldSessionParams session{.with_side = true};
    int runs = 1;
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
        } else if (arg == "--gusts" && number(value)) {  // times the gusts measured on 3 Dec
            options.sim.drone.gust_mps = options.sim.drone.gust_mps * value;
        } else if (arg == "--runs" && number(value)) {
            options.runs = static_cast<int>(value);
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

// How one circle went.
struct CircleResult {
    bool started = false;
    std::string end;  // how it ended (HoldSession::circle_end)
    double lasted_s = 0.0;
    double worst_m = 0.0;  // farthest from where the circle wanted the drone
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

    bool calibrate() {
        session_.take_control();
        fly(2.0);
        // Like pressing C again until both sensors see the marker.
        while (!session_.start_calibration(sim_.time_s(), sim_.front(), sim_.side())) {
            if (sim_.time_s() > 30.0) return false;
            fly(0.5);
        }
        fly(120.0, true);
        if (!session_.calibration()) {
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

    CircleResult circle(lpd::CirclePlane plane) {
        CircleResult result;
        const double start_s = sim_.time_s();
        if (!session_.start_circle(start_s, plane)) return result;
        result.started = true;
        const bool flat = plane == lpd::CirclePlane::kHorizontal;
        double sum_m = 0.0;
        int rounds = 0;
        double second_worst_m = 0.0;
        int second = 0;
        int untrusted = 0;  // rounds this second in which a sensor the circle needs was not trusted
        while (session_.stage() == lpd::HoldStage::kCircling) {
            step();
            const double t = sim_.time_s() - start_s;
            const lpd::CirclePoint want = lpd::circle_point({}, t);
            const lpd::Vec3& at = sim_.position_m();
            const double second_axis = flat ? at.y : at.z;
            const double off_m = std::hypot(at.x - want.first_m, second_axis - want.second_m);
            result.worst_m = std::max(result.worst_m, off_m);
            second_worst_m = std::max(second_worst_m, off_m);
            sum_m += off_m;
            if (session_.front_trust() != lpd::SensorTrust::kTrusted ||
                (flat && session_.side_trust() != lpd::SensorTrust::kTrusted))
                ++untrusted;
            ++rounds;
            if (print_ && static_cast<int>(t) > second) {
                std::cout << std::format(
                    "  {} s{:2}: max off {:4.1f} cm  want ({:+.2f},{:+.2f}) at "
                    "({:+.2f},{:+.2f}), {:2} of 50 rounds untrusted{}\n",
                    flat ? "O" : "V", second, 100.0 * second_worst_m, want.first_m, want.second_m,
                    at.x, second_axis, untrusted,
                    session_.caution().empty() ? "" : "  " + session_.caution());
                second = static_cast<int>(t);
                second_worst_m = 0.0;
                untrusted = 0;
            }
        }
        result.lasted_s = sim_.time_s() - start_s;
        result.average_m = rounds ? sum_m / rounds : 0.0;
        result.end = session_.circle_end();
        return result;
    }

  private:
    void step() { sim_.step(session_.update(sim_.time_s(), sim_.front(), sim_.side())); }

    lpd::RiftSim sim_;
    lpd::HoldSession session_;
    bool print_;
};

void report(const char* name, const CircleResult& r) {
    std::cout << std::format("{}: {}, {:.1f} s, off by {:.1f} cm on average, {:.1f} cm at worst\n",
                             name, r.started ? r.end : "did not start", r.lasted_s,
                             100.0 * r.average_m, 100.0 * r.worst_m);
}

}  // namespace

int main(int argc, char** argv) {
    Options options;
    if (!parse(argc, argv, options)) return 2;
    const bool print = options.runs == 1;
    int full_circles = 0;
    int calibrated = 0;
    double worst_m = 0.0;
    double calibration_error_sum = 0.0;
    double calibration_error_worst = 0.0;
    for (int run = 0; run < options.runs; ++run) {
        lpd::RiftSimParams params = options.sim;
        params.seed = options.sim.seed + static_cast<unsigned>(run);
        params.drone.seed = params.seed;
        Flight flight(params, options.session, print);
        if (!flight.calibrate()) continue;
        ++calibrated;
        const double error = flight.calibration_error_percent(params);
        calibration_error_sum += error;
        calibration_error_worst = std::max(calibration_error_worst, error);
        flight.fly(5.0);
        if (print) flight.hold_stats(60.0);
        if (print) std::cout << "Upright circle (V):\n";
        const CircleResult upright = flight.circle(lpd::CirclePlane::kVertical);
        flight.fly(5.0);
        if (print) std::cout << "Flat circle (O):\n";
        const CircleResult flat = flight.circle(lpd::CirclePlane::kHorizontal);
        flight.fly(5.0);
        if (print || upright.end != "circle done" || flat.end != "circle done") {
            report("  upright", upright);
            report("  flat", flat);
        }
        full_circles += (upright.end == "circle done") + (flat.end == "circle done");
        worst_m = std::max({worst_m, upright.worst_m, flat.worst_m});
    }
    std::cout << std::format(
        "{} of {} calibrations worked, scales off by {:.0f}% on average (worst direction), {:.0f}% "
        "at worst\n{} of {} circles flown to the end; worst {:.1f} cm off the path\n",
        calibrated, options.runs, calibrated ? calibration_error_sum / calibrated : 0.0,
        calibration_error_worst, full_circles, 2 * calibrated, 100.0 * worst_m);
    return 0;
}
