// lpd_sim: flies a show with a simulated drone and saves a recording for the viewer.
//
// Usage:  lpd_sim [--show NAME] [--record FILE] [--esp IP] [--rerun]
//   --show NAME    which show to fly: sun (default) or fox
//   --record FILE  where to save the recording (default: viewer/public/recordings/latest.json)
//   --esp IP       also send the LED colours to the ESP32, so the real light follows along
//   --rerun        also show the flight live in the Rerun debug viewer
// With --esp or --rerun the simulation runs in real time; otherwise it finishes instantly.

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <iostream>
#include <memory>
#include <optional>
#include <rerun.hpp>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <vector>

#include "lpd/checks.hpp"
#include "lpd/controller.hpp"
#include "lpd/recording.hpp"
#include "lpd/show.hpp"
#include "lpd/shows.hpp"
#include "lpd/sim_drone.hpp"
#include "lpd/udp_led_link.hpp"
#include "lpd/version.hpp"

namespace {

constexpr double kTimeStepS = 0.02;   // 50 simulation steps per second
constexpr int kLedEverySteps = 3;     // send the LED colour ~17 times per second
constexpr int kTrailEverySteps = 5;   // redraw the Rerun light trail 10 times per second
constexpr double kSettleTimeS = 1.5;  // keep simulating after the show ends
constexpr std::uint16_t kLedPort = 4210;

struct Options {
    std::string show = "sun";
    std::filesystem::path record_path{"viewer/public/recordings/latest.json"};
    std::optional<std::string> esp_ip;
    bool rerun = false;
};

std::optional<Options> parse_options(int argc, char** argv) {
    Options options;
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg = argv[i];
        const bool has_value = i + 1 < argc;
        if (arg == "--show" && has_value) {
            options.show = argv[++i];
        } else if (arg == "--record" && has_value) {
            options.record_path = argv[++i];
        } else if (arg == "--esp" && has_value) {
            options.esp_ip = argv[++i];
        } else if (arg == "--rerun") {
            options.rerun = true;
        } else {
            std::cerr << "Unknown or incomplete option: " << arg << "\n"
                      << "Usage: lpd_sim [--show sun|fox] [--record FILE] [--esp IP] [--rerun]\n";
            return std::nullopt;
        }
    }
    return options;
}

rerun::Position3D to_rerun(const lpd::Vec3& v) {
    return {static_cast<float>(v.x), static_cast<float>(v.y), static_cast<float>(v.z)};
}

// Rerun has no white LED, so the white channel is added on top of red, green and blue.
rerun::Color to_rerun(lpd::Rgbw c) {
    auto add_white = [&](std::uint8_t channel) {
        return static_cast<std::uint8_t>(std::min(255, channel + c.w));
    };
    return {add_white(c.r), add_white(c.g), add_white(c.b)};
}

// The optional Rerun debug view. Kept separate so the main loop reads as the flight itself.
class RerunView {
  public:
    explicit RerunView(const lpd::Show& show) : rec_("light_painting_drone") {
        rec_.spawn().exit_on_failure();
        rec_.log_static("world", rerun::ViewCoordinates::RIGHT_HAND_Z_UP);
        std::vector<rerun::datatypes::Vec3D> points;
        for (const auto& wp : show.waypoints) {
            points.emplace_back(static_cast<float>(wp.position_m.x),
                                static_cast<float>(wp.position_m.y),
                                static_cast<float>(wp.position_m.z));
        }
        const std::vector<rerun::components::LineStrip3D> plan{
            rerun::components::LineStrip3D(points)};
        rec_.log_static("world/plan", rerun::LineStrips3D(plan)
                                          .with_colors({rerun::Color(120, 120, 120)})
                                          .with_radii({0.005f}));
    }

    void log(int step, const lpd::Frame& frame) {
        rec_.set_time_duration_secs("sim_time", frame.time_s);
        rec_.log("world/drone", rerun::Points3D({to_rerun(frame.drone_m)})
                                    .with_colors({to_rerun(frame.led)})
                                    .with_radii({0.06f}));
        rec_.log("world/target", rerun::Points3D({to_rerun(frame.target_m)})
                                     .with_colors({rerun::Color(255, 255, 255)})
                                     .with_radii({0.02f}));
        rec_.log("plots/error_m", rerun::Scalars(frame.error_m));
        if (!frame.led.is_off()) {
            trail_points_.push_back(to_rerun(frame.drone_m));
            trail_colors_.push_back(to_rerun(frame.led));
        }
        if (step % kTrailEverySteps == 0) {
            rec_.log(
                "world/light_trail",
                rerun::Points3D(trail_points_).with_colors(trail_colors_).with_radii({0.025f}));
        }
    }

  private:
    rerun::RecordingStream rec_;
    std::vector<rerun::Position3D> trail_points_;
    std::vector<rerun::Color> trail_colors_;
};

}  // namespace

int main(int argc, char** argv) {
    const auto options = parse_options(argc, argv);
    if (!options) return 2;
    std::cout << "Light Painting Drone simulator v" << lpd::version() << '\n';

    // 1. The show.
    auto chosen = lpd::find_show(options->show);
    if (!chosen) {
        std::cerr << "There is no show called \"" << options->show << "\". Try sun or fox.\n";
        return 2;
    }
    lpd::Recording recording;
    recording.name = options->show;
    recording.name.front() = static_cast<char>(std::toupper(recording.name.front()));
    recording.time_step_s = kTimeStepS;
    recording.show = std::move(chosen->show);
    recording.cues = std::move(chosen->cues);
    const lpd::Show& show = recording.show;
    recording.cues.push_back({"Settle", show.duration_s(), show.duration_s() + kSettleTimeS});

    // 2. Check it before flying.
    const lpd::Limits limits{
        .max_speed_mps = 1.5, .area_min_m = {-2.0, -2.0, 0.3}, .area_max_m = {2.0, 2.0, 3.0}};
    if (const auto problems = lpd::check_show(show, limits); !problems.empty()) {
        std::cerr << "Show rejected:\n";
        for (const auto& problem : problems) std::cerr << "  - " << problem << '\n';
        return 1;
    }

    // 3. Optional outputs: the real LED and the Rerun debug view.
    std::optional<lpd::UdpLedLink> led;
    if (options->esp_ip) {
        led.emplace(*options->esp_ip, kLedPort);
        std::cout << "Sending LED colours to " << *options->esp_ip << ':' << kLedPort << '\n';
    }
    std::unique_ptr<RerunView> rerun_view;
    if (options->rerun) rerun_view = std::make_unique<RerunView>(show);
    const bool real_time = led.has_value() || rerun_view != nullptr;

    // 4. Fly it: plan -> controller -> drone, every time step.
    const lpd::ControllerParams controller;
    lpd::SimDrone drone({}, show.waypoints.front().position_m, kTimeStepS);
    double max_error_m = 0.0;
    double sum_error_m = 0.0;

    const int total_steps = static_cast<int>((show.duration_s() + kSettleTimeS) / kTimeStepS);
    recording.frames.reserve(static_cast<std::size_t>(total_steps) + 1);
    const auto start = std::chrono::steady_clock::now();
    for (int step = 0; step <= total_steps; ++step) {
        const double time_s = step * kTimeStepS;
        const lpd::ShowSample plan_now = lpd::sample(show, time_s);
        const lpd::Rgbw led_color = time_s <= show.duration_s() ? plan_now.color : lpd::kLedOff;

        // shortcut: the controller sees the true position. A simulated camera with noise and
        // delay comes next (milestone M4).
        drone.step(lpd::velocity_command(controller, plan_now.position_m, plan_now.velocity_mps,
                                         drone.position_m()));

        const double error_m = lpd::length(plan_now.position_m - drone.position_m());
        max_error_m = std::max(max_error_m, error_m);
        sum_error_m += error_m;
        const lpd::Frame& frame = recording.frames.emplace_back(
            lpd::Frame{time_s, drone.position_m(), plan_now.position_m, led_color, error_m});

        if (rerun_view) rerun_view->log(step, frame);
        if (led && step % kLedEverySteps == 0) led->send(led_color);
        if (real_time) std::this_thread::sleep_until(start + std::chrono::duration<double>(time_s));
    }
    if (led) led->send(lpd::kLedOff);

    std::cout << "Done. Max error: " << max_error_m * 100.0
              << " cm, mean error: " << sum_error_m / (total_steps + 1) * 100.0 << " cm\n";

    if (!lpd::save_json(recording, options->record_path)) {
        std::cerr << "Could not write the recording to " << options->record_path << '\n';
        return 1;
    }
    std::cout << "Recording saved: " << std::filesystem::absolute(options->record_path).string()
              << '\n';
    return 0;
}
