// lpd_tracker: finds the LED in the webcam image, live.
//
// Live view:   lpd_tracker [--camera N] [--threshold 0-255] [--exposure VALUE] [--frames N]
//                          [--save FILE] [--log FILE] [--no-window] [--bridge IP --on-site]
//                          [--esp IP]
// Delay test:  lpd_tracker --latency --esp IP   (time from "LED on" to "camera sees it")
//
// Without --bridge it reads the camera only, and with --latency switches the light.
// With --bridge it steers the drone: Space takes control from the remote or hands it back, N
// nudges right and then up, checks how the LED moved each time, and then holds home.
// With --esp, B switches the light off for a moment, like the gap between two strokes. In the
// dark the tracker guesses where the LED is and keeps steering on that guess.
// Stop with Esc, the window's close button or Ctrl+C: all three hand the camera back on auto
// exposure. A crash or killing the process does not.

#include <algorithm>
#include <atomic>
#include <chrono>
#include <csignal>
#include <cstdint>
#include <format>
#include <fstream>
#include <iostream>
#include <opencv2/highgui.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/videoio.hpp>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "lpd/bridge_link.hpp"
#include "lpd/color.hpp"
#include "lpd/dark_predictor.hpp"
#include "lpd/hold_session.hpp"
#include "lpd/home_point.hpp"
#include "lpd/led_tracker.hpp"
#include "lpd/udp_led_link.hpp"

namespace {

using Clock = std::chrono::steady_clock;

double seconds_since(Clock::time_point start) {
    return std::chrono::duration<double>(Clock::now() - start).count();
}

// Set by Ctrl+C. The loops check it and end normally, so the camera still gets reset.
std::atomic<bool> g_stop_requested{false};

void on_ctrl_c(int) { g_stop_requested = true; }

// DirectShow's values for CAP_PROP_AUTO_EXPOSURE.
constexpr double kManualExposure = 0.0;
constexpr double kAutoExposure = 1.0;

constexpr std::uint16_t kEspPort = 4210;
constexpr int kLatencyTrials = 20;
constexpr auto kLatencyTimeout = std::chrono::seconds(2);
constexpr auto kDarkSettle = std::chrono::milliseconds(700);
constexpr lpd::Rgbw kLedWhite{0, 0, 0, 255};
constexpr double kBlankTime_s = 1.0;      // B: how long the light stays off
constexpr double kReacquireTime_s = 0.5;  // after the light is back on, the camera needs a moment
const char* const kWindowName = "LED tracker (H home, Space control, N nudge, B dark, Esc quits)";

struct Options {
    int camera = 0;
    int width = 1280;
    int height = 720;
    int fps = 60;
    double exposure = -8.0;  // DirectShow scale, roughly log2(seconds): lower is darker
    int frames = 0;          // 0 means run until Esc
    bool window = true;
    bool latency = false;
    std::string esp;
    std::string save;
    std::string log;       // CSV file: one line per frame, with the LED and its offset from home
    std::string bridge;    // the tablet's address: with it, the tracker steers the drone
    bool on_site = false;  // confirms you are next to the drone, holding the remote
    lpd::TrackerConfig tracker;
};

std::optional<Options> parse(int argc, char** argv) {
    Options options;
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg = argv[i];
        const char* value = i + 1 < argc ? argv[i + 1] : nullptr;
        const auto needs_value = arg != "--no-window" && arg != "--latency" && arg != "--on-site";
        if (needs_value && value == nullptr) return std::nullopt;
        if (arg == "--camera")
            options.camera = std::stoi(value);
        else if (arg == "--threshold")
            options.tracker.brightness_threshold = std::stoi(value);
        else if (arg == "--exposure")
            options.exposure = std::stod(value);
        else if (arg == "--frames")
            options.frames = std::stoi(value);
        else if (arg == "--esp")
            options.esp = value;
        else if (arg == "--save")
            options.save = value;
        else if (arg == "--log")
            options.log = value;
        else if (arg == "--no-window")
            options.window = false;
        else if (arg == "--latency")
            options.latency = true;
        else if (arg == "--bridge")
            options.bridge = value;
        else if (arg == "--on-site")
            options.on_site = true;
        else
            return std::nullopt;
        if (needs_value) ++i;
    }
    if (options.latency && options.esp.empty()) return std::nullopt;
    // Steering needs you next to the drone, and the window for the keys.
    if (!options.bridge.empty() && (!options.on_site || !options.window)) return std::nullopt;
    return options;
}

bool open_camera(cv::VideoCapture& camera, const Options& options) {
    if (!camera.open(options.camera, cv::CAP_DSHOW)) return false;
    camera.set(cv::CAP_PROP_FOURCC, cv::VideoWriter::fourcc('M', 'J', 'P', 'G'));
    camera.set(cv::CAP_PROP_FRAME_WIDTH, options.width);
    camera.set(cv::CAP_PROP_FRAME_HEIGHT, options.height);
    camera.set(cv::CAP_PROP_FPS, options.fps);
    camera.set(cv::CAP_PROP_BUFFERSIZE, 1);  // an old frame in a queue is added delay
    // Manual: auto exposure would brighten the room and blur the LED.
    camera.set(cv::CAP_PROP_AUTO_EXPOSURE, kManualExposure);
    camera.set(cv::CAP_PROP_EXPOSURE, options.exposure);
    std::cout << "Camera " << options.camera << ": " << camera.get(cv::CAP_PROP_FRAME_WIDTH)
              << " x " << camera.get(cv::CAP_PROP_FRAME_HEIGHT) << ", requested " << options.fps
              << " fps, driver reports " << camera.get(cv::CAP_PROP_FPS) << ", exposure "
              << camera.get(cv::CAP_PROP_EXPOSURE) << "\n";
    return true;
}

// The camera driver keeps settings after the program ends, so without this the webcam stays
// dark in every other app.
void restore_auto_exposure(cv::VideoCapture& camera) {
    camera.set(cv::CAP_PROP_AUTO_EXPOSURE, kAutoExposure);
}

cv::Point to_point(const lpd::LedDetection& led) {
    return {static_cast<int>(led.x_px), static_cast<int>(led.y_px)};
}

void draw_detection(cv::Mat& frame, const std::optional<lpd::LedDetection>& led) {
    if (!led) {
        cv::putText(frame, "NO LED", {20, 40}, cv::FONT_HERSHEY_SIMPLEX, 1.0, {0, 0, 255}, 2);
        return;
    }
    const cv::Point centre = to_point(*led);
    cv::drawMarker(frame, centre, {0, 255, 0}, cv::MARKER_CROSS, 50, 2);
    cv::circle(frame, centre, 32, {0, 255, 0}, 2);
}

// Home as an orange cross, plus a line from home to the LED with the offset written beside it.
void draw_home(cv::Mat& frame, const lpd::HomePoint& home,
               const std::optional<lpd::LedDetection>& led) {
    const auto spot = home.position();
    if (!spot) return;
    const cv::Point home_px = to_point(*spot);
    cv::drawMarker(frame, home_px, {0, 140, 255}, cv::MARKER_TILTED_CROSS, 30, 2);
    if (!led) return;
    const auto offset = home.offset_of(*led);
    const cv::Point led_px = to_point(*led);
    cv::line(frame, home_px, led_px, {0, 140, 255}, 2);
    const std::string text = std::format("x {:+.0f} px, y {:+.0f} px", offset->x_px, offset->y_px);
    cv::putText(frame, text, {20, 80}, cv::FONT_HERSHEY_SIMPLEX, 0.9, {0, 140, 255}, 2);
}

const char* stage_name(lpd::HoldStage stage) {
    switch (stage) {
        case lpd::HoldStage::kHovering:
            return "hovering";
        case lpd::HoldStage::kNudgingRight:
            return "nudging right";
        case lpd::HoldStage::kSettlingRight:
            return "settling right";
        case lpd::HoldStage::kNudgingUp:
            return "nudging up";
        case lpd::HoldStage::kSettlingUp:
            return "settling up";
        case lpd::HoldStage::kHolding:
            return "holding";
        case lpd::HoldStage::kRefused:
            return "refused";
    }
    return "?";
}

// The drone side of the tracker, only with --bridge. While it has control it sends the speeds
// every frame. Its destructor hands control back to the remote, whichever way run_live ends.
class Flight {
  public:
    explicit Flight(const std::string& tablet_ipv4) : bridge_(tablet_ipv4) {}
    ~Flight() { hand_back(); }

    bool in_control() const { return in_control_; }
    lpd::HoldStage stage() const { return session_.stage(); }

    void take_control() {
        session_.hover();
        bridge_.virtual_stick(true);
        in_control_ = true;
        std::cout << "Virtual Stick on: hovering. N nudges, Space hands back.\n";
    }

    void hand_back() {
        if (!in_control_) return;
        bridge_.send_speed(0.0, 0.0);
        for (int i = 0; i < 3; ++i) bridge_.virtual_stick(false);  // UDP can lose one
        in_control_ = false;
        std::cout << "Virtual Stick off: the remote steers.\n";
    }

    void start_nudge(double now_s, const lpd::PixelOffset& offset) {
        session_.start_nudge(now_s, offset);
    }

    // A command as the camera will see it, in pixels per second. Zero for a direction whose
    // scale is not measured yet.
    lpd::PixelVelocity in_pixels(const lpd::HoldCommand& command) const {
        lpd::PixelVelocity velocity;
        if (session_.right_scale())
            velocity.x_px_s = command.right_mps * session_.right_scale()->px_per_m;
        if (session_.up_scale()) velocity.y_px_s = command.up_mps * session_.up_scale()->px_per_m;
        return velocity;
    }

    // Sends this frame's speeds and returns them, for the screen and the log.
    lpd::HoldCommand update(double now_s, const std::optional<lpd::PixelOffset>& offset) {
        if (!in_control_) return {};
        const lpd::HoldCommand command = session_.update(now_s, offset);
        bridge_.send_speed(command.right_mps, command.up_mps);
        if (session_.stage() != shown_stage_) report_new_stage();
        return command;
    }

  private:
    void report_new_stage() {
        shown_stage_ = session_.stage();
        std::cout << "Now " << stage_name(shown_stage_);
        if (shown_stage_ == lpd::HoldStage::kHolding)
            std::cout << ": nudge checks passed, " << session_.right_scale()->px_per_m
                      << " px per metre right, " << session_.up_scale()->px_per_m
                      << " px per metre up";
        if (shown_stage_ == lpd::HoldStage::kRefused)
            std::cout << ": the LED did not move the way the nudge asked, so it only hovers";
        std::cout << "\n";
    }

    lpd::BridgeLink bridge_;
    lpd::HoldSession session_;
    bool in_control_ = false;
    lpd::HoldStage shown_stage_ = lpd::HoldStage::kHovering;
};

// One CSV line per frame. An empty cell means "no value": no LED in view, or no home set yet.
void write_log_line(std::ofstream& log, double time_s, const std::optional<lpd::LedDetection>& led,
                    const lpd::HomePoint& home, std::string_view stage,
                    const lpd::HoldCommand& command, const lpd::DarkPredictor& predictor) {
    log << std::format("{:.3f},{},", time_s, led ? 1 : 0);
    if (led) {
        log << std::format("{:.1f},{:.1f},", led->x_px, led->y_px);
    } else {
        log << ",,";
    }
    log << (home.is_set() ? 1 : 0) << ',';
    std::optional<lpd::PixelOffset> offset;
    if (led) offset = home.offset_of(*led);
    if (offset) {
        log << std::format("{:.1f},{:.1f}", offset->x_px, offset->y_px);
    } else {
        log << ',';
    }
    log << std::format(",{},{:.3f},{:.3f},", stage, command.right_mps, command.up_mps);
    const auto guess = predictor.position();
    if (predictor.guessing() && guess) {
        log << std::format("1,{:.1f},{:.1f}\n", guess->x_px, guess->y_px);
    } else {
        log << "0,,\n";
    }
}

// The guess while the LED can't be seen: a magenta circle where the tracker thinks it is.
void draw_guess(cv::Mat& frame, const lpd::DarkPredictor& predictor) {
    const auto guess = predictor.position();
    if (!predictor.guessing() || !guess) return;
    const cv::Point centre{static_cast<int>(guess->x_px), static_cast<int>(guess->y_px)};
    cv::circle(frame, centre, 32, {255, 0, 255}, 2);
}

// What the tracker does with the drone, under the offset: the stage and the speeds it sends.
void draw_flight(cv::Mat& frame, std::string_view stage, const lpd::HoldCommand& command) {
    const std::string text =
        std::format("{}, right {:+.2f}, up {:+.2f} m/s", stage, command.right_mps, command.up_mps);
    cv::putText(frame, text, {20, 120}, cv::FONT_HERSHEY_SIMPLEX, 0.9, {255, 255, 0}, 2);
}

int run_live(cv::VideoCapture& camera, const Options& options) {
    cv::Mat frame;
    int frame_count = 0;
    int detected_count = 0;
    int window_frames = 0;
    auto window_start = Clock::now();
    std::optional<lpd::LedDetection> led;
    lpd::HomePoint home;
    const auto run_start = Clock::now();
    std::ofstream log;
    if (!options.log.empty()) {
        log.open(options.log);
        if (!log) {
            std::cerr << "Could not open the log file " << options.log << ".\n";
            return 1;
        }
        log << "time_s,found,x_px,y_px,home_set,offset_x_px,offset_y_px,stage,right_mps,up_mps,"
               "guessing,guess_x_px,guess_y_px\n";
    }
    std::optional<Flight> flight;
    if (!options.bridge.empty()) flight.emplace(options.bridge);
    std::optional<lpd::UdpLedLink> light;
    if (!options.esp.empty()) light.emplace(options.esp, kEspPort);
    lpd::DarkPredictor predictor;
    lpd::PixelVelocity sent_px_s;           // last frame's command, as the camera sees it
    std::optional<double> light_back_at_s;  // while the light is off for B
    bool light_coming_back = false;         // B is over: switching the light on again
    double steer_on_guess_until_s = -1.0;   // B: the hold may use the guess until then

    while ((options.frames == 0 || frame_count < options.frames) && !g_stop_requested) {
        if (!camera.read(frame) || frame.empty()) {
            std::cerr << "The camera stopped sending frames.\n";
            return 1;
        }
        led = lpd::find_led(frame, options.tracker);
        ++frame_count;
        ++window_frames;
        if (led) ++detected_count;
        const double now_s = seconds_since(run_start);
        const bool planned_dark = now_s < steer_on_guess_until_s;
        if (light_back_at_s && now_s >= *light_back_at_s) {
            light_back_at_s.reset();
            light_coming_back = true;
        }
        // Light on again: resend every frame until the camera sees it, because UDP can lose one.
        if (light_coming_back) {
            light->send(kLedWhite);
            if (led || !planned_dark) light_coming_back = false;
        }

        const auto guess_before = predictor.guessing() ? predictor.position() : std::nullopt;
        std::optional<lpd::PixelOffset> seen;
        if (led) seen = lpd::PixelOffset{led->x_px, led->y_px};
        predictor.update(now_s, seen, sent_px_s);
        if (planned_dark && guess_before && seen)
            std::cout << std::format("LED back: the guess was {:.0f} px off in x, {:.0f} in y\n",
                                     seen->x_px - guess_before->x_px,
                                     seen->y_px - guess_before->y_px);

        // Steer on what the camera sees. In a planned dark stretch while holding, steer on the
        // guess instead. Never during the nudges: their checks must only see real positions.
        // An unexpected loss still means hover.
        const bool holding =
            flight && flight->in_control() && flight->stage() == lpd::HoldStage::kHolding;
        std::optional<lpd::PixelOffset> offset;
        if (led) {
            offset = home.offset_of(*led);
        } else if (planned_dark && holding && predictor.position()) {
            const auto guess = *predictor.position();
            offset = home.offset_of({guess.x_px, guess.y_px, 0});
        }
        const lpd::HoldCommand command =
            flight ? flight->update(now_s, offset) : lpd::HoldCommand{};
        if (flight) sent_px_s = flight->in_pixels(command);
        const char* stage = flight && flight->in_control() ? stage_name(flight->stage()) : "remote";
        if (log.is_open()) write_log_line(log, now_s, led, home, stage, command, predictor);

        const double elapsed = seconds_since(window_start);
        if (elapsed >= 1.0) {
            std::cout << window_frames / elapsed << " fps  ";
            if (led)
                std::cout << "LED at (" << led->x_px << ", " << led->y_px << "), area "
                          << led->area_px << " px\n";
            else
                std::cout << "no LED\n";
            window_frames = 0;
            window_start = Clock::now();
        }
        if (options.window) {
            draw_detection(frame, led);
            draw_home(frame, home, led);
            draw_guess(frame, predictor);
            if (flight) draw_flight(frame, stage, command);
            cv::imshow(kWindowName, frame);
            const int key = cv::waitKey(1);
            if (key == 27) break;
            if (cv::getWindowProperty(kWindowName, cv::WND_PROP_VISIBLE) < 1) break;  // closed
            if ((key == 'h' || key == 'H') && led) {
                home.set(*led);
                std::cout << "Home set at (" << led->x_px << ", " << led->y_px << ")\n";
            }
            if (key == ' ' && flight) {
                if (flight->in_control())
                    flight->hand_back();
                else
                    flight->take_control();
            }
            if ((key == 'n' || key == 'N') && flight) {
                if (flight->in_control() && led && offset)  // the camera's view, never a guess
                    flight->start_nudge(now_s, *offset);
                else
                    std::cout
                        << "To nudge: set home with H, take control with Space, LED in view.\n";
            }
            if ((key == 'b' || key == 'B') && !light_back_at_s) {
                if (light) {
                    light->send(lpd::kLedOff);
                    light_back_at_s = now_s + kBlankTime_s;
                    steer_on_guess_until_s = now_s + kBlankTime_s + kReacquireTime_s;
                    std::cout << "Light off for " << kBlankTime_s << " s: steering on the guess.\n";
                } else {
                    std::cout << "B needs --esp IP, so the tracker can switch the light.\n";
                }
            }
        }
    }
    if (light_back_at_s || light_coming_back) {  // stopped while dark: light back on
        for (int i = 0; i < 3; ++i) light->send(kLedWhite);
    }
    std::cout << "LED found in " << detected_count << " of " << frame_count << " frames\n";
    if (!options.save.empty() && !frame.empty()) {
        draw_detection(frame, led);
        draw_home(frame, home, led);
        cv::imwrite(options.save, frame);
        std::cout << "Saved " << options.save << "\n";
    }
    return 0;
}

// Drains frames for a while with the light off, then reports whether the image really went dark.
bool settle_dark(cv::VideoCapture& camera, const Options& options, lpd::UdpLedLink& light) {
    light.send(lpd::kLedOff);
    cv::Mat frame;
    const auto end = Clock::now() + kDarkSettle;
    bool dark = false;
    while (Clock::now() < end) {
        if (camera.read(frame)) dark = !lpd::find_led(frame, options.tracker).has_value();
    }
    return dark;
}

int run_latency(cv::VideoCapture& camera, const Options& options) {
    lpd::UdpLedLink light(options.esp, kEspPort);
    std::vector<double> delays_ms;
    cv::Mat frame;

    for (int trial = 1; trial <= kLatencyTrials && !g_stop_requested; ++trial) {
        if (!settle_dark(camera, options, light)) {
            std::cout << "Trial " << trial << ": another light is visible, skipped\n";
            continue;
        }
        const auto start = Clock::now();
        light.send(kLedWhite);
        bool seen = false;
        while (Clock::now() - start < kLatencyTimeout && !seen) {
            seen = camera.read(frame) && lpd::find_led(frame, options.tracker).has_value();
        }
        if (!seen) {
            std::cout << "Trial " << trial << ": not seen within 2 s\n";
            continue;
        }
        const double ms = std::chrono::duration<double, std::milli>(Clock::now() - start).count();
        delays_ms.push_back(ms);
        std::cout << "Trial " << trial << ": " << ms << " ms\n";
    }
    light.send(lpd::kLedOff);

    if (delays_ms.empty()) {
        std::cerr
            << "No valid measurements. Is the LED on, in view, and is the room dark enough?\n";
        return 1;
    }
    std::sort(delays_ms.begin(), delays_ms.end());
    std::cout << delays_ms.size() << " valid trials. Fastest " << delays_ms.front()
              << " ms, median " << delays_ms[delays_ms.size() / 2] << " ms, slowest "
              << delays_ms.back() << " ms\n"
              << "Includes the WiFi trip to the ESP and up to one frame of waiting.\n";
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    const auto options = parse(argc, argv);
    if (!options) {
        std::cerr << "Usage: lpd_tracker [--camera N] [--threshold 0-255] [--exposure VALUE] "
                     "[--frames N] [--save FILE] [--log FILE] [--no-window] [--latency --esp IP]\n"
                     "                   [--bridge IP --on-site] [--esp IP]\n";
        return 2;
    }
    cv::VideoCapture camera;
    if (!open_camera(camera, *options)) {
        std::cerr << "Could not open camera " << options->camera << ".\n";
        return 1;
    }
    std::signal(SIGINT, on_ctrl_c);
    const int result =
        options->latency ? run_latency(camera, *options) : run_live(camera, *options);
    restore_auto_exposure(camera);
    return result;
}
