// lpd_tracker: finds the LED in the webcam image, live.
//
// Live view:   lpd_tracker [--camera N] [--threshold 0-255] [--exposure VALUE] [--frames N]
//                          [--save FILE] [--log FILE] [--no-window]
// Delay test:  lpd_tracker --latency --esp IP   (time from "LED on" to "camera sees it")
//
// Reads the camera only, and with --latency switches the light. It never talks to the drone.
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

#include "lpd/color.hpp"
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
const char* const kWindowName = "LED tracker (H sets home, Esc quits)";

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
    std::string log;  // CSV file: one line per frame, with the LED and its offset from home
    lpd::TrackerConfig tracker;
};

std::optional<Options> parse(int argc, char** argv) {
    Options options;
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg = argv[i];
        const char* value = i + 1 < argc ? argv[i + 1] : nullptr;
        const auto needs_value = arg != "--no-window" && arg != "--latency";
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
        else
            return std::nullopt;
        if (needs_value) ++i;
    }
    if (options.latency && options.esp.empty()) return std::nullopt;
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

// One CSV line per frame. An empty cell means "no value": no LED in view, or no home set yet.
void write_log_line(std::ofstream& log, double time_s, const std::optional<lpd::LedDetection>& led,
                    const lpd::HomePoint& home) {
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
    log << '\n';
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
        log << "time_s,found,x_px,y_px,home_set,offset_x_px,offset_y_px\n";
    }

    while ((options.frames == 0 || frame_count < options.frames) && !g_stop_requested) {
        if (!camera.read(frame) || frame.empty()) {
            std::cerr << "The camera stopped sending frames.\n";
            return 1;
        }
        led = lpd::find_led(frame, options.tracker);
        ++frame_count;
        ++window_frames;
        if (led) ++detected_count;
        if (log.is_open()) write_log_line(log, seconds_since(run_start), led, home);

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
            cv::imshow(kWindowName, frame);
            const int key = cv::waitKey(1);
            if (key == 27) break;
            if (cv::getWindowProperty(kWindowName, cv::WND_PROP_VISIBLE) < 1) break;  // closed
            if ((key == 'h' || key == 'H') && led) {
                home.set(*led);
                std::cout << "Home set at (" << led->x_px << ", " << led->y_px << ")\n";
            }
        }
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
    const lpd::Rgbw white{0, 0, 0, 255};
    std::vector<double> delays_ms;
    cv::Mat frame;

    for (int trial = 1; trial <= kLatencyTrials && !g_stop_requested; ++trial) {
        if (!settle_dark(camera, options, light)) {
            std::cout << "Trial " << trial << ": another light is visible, skipped\n";
            continue;
        }
        const auto start = Clock::now();
        light.send(white);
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
                     "[--frames N] [--save FILE] [--log FILE] [--no-window] [--latency --esp IP]\n";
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
