// lpd_tracker: finds the LED in the webcam images, live.
//
// Live view:   lpd_tracker [--front NAME] [--side NAME] [--threshold 0-255] [--exposure VALUE]
//                          [--side-threshold 0-255] [--side-exposure VALUE] [--frames N]
//                          [--save FILE] [--log FILE] [--no-window] [--bridge IP --on-site]
//                          [--esp IP]
// Camera reset: lpd_tracker --reset-cameras   (every camera back to its factory settings)
//              lpd_tracker --camera-settings NAME   (the driver's own settings window, to
//                          switch auto exposure back on by hand)
// Delay test:  lpd_tracker --latency --esp IP   (time from "LED on" to "camera sees it")
// Rift sensors: lpd_tracker --rift PORT [--rift-front SERIAL] [--rift-side SERIAL] [--log FILE]
//                          [--calibration FILE] [--box FILE] [--path FILE] [--fill]
//                          (--bridge IP --on-site | --dry-run)
//
// With --rift, the positions come from rift_view (--send PORT), which follows the blinking IR
// marker in two Oculus Rift sensors: the front one ("QQ" in its serial number unless
// --rift-front says otherwise) faces the drone, the side one ("EE") looks from the side.
// --rift-side none flies on the front sensor alone: no forward moves, no flat circle.
// The calibration is kept in rift_calibration.txt (in the folder it runs from) unless
// --calibration says otherwise. --dry-run goes through the same steps without a drone: nothing
// is sent, the screen shows what would be.
// Every Rift session writes a log (rift_flight_DATE-TIME.csv or dryrun_..., or --log FILE).
// lpd_flight_fit reads from it how the drone behaved, for the simulator.
//
// Flying (webcams or Rift): Space takes control and holds home (home is where the drone is, if H
// did not set it), or hands back to the remote. C flies the calibration, always from home:
// right, home, left, home, then up and down, then forward and backward, measuring each move;
// after that it holds home again. Holding needs a calibration, from C or from the file, so
// before the first one it only hovers. V flies one upright circle around home, O one flat
// circle, P flies the path in --path FILE (a list of timed points from home, see
// paths/square.txt), with --fill as big as fits in the flight space. X stops a circle or path; all
// end in holding. R goes on with a path that stopped halfway (after X, or after the remote took
// over and Space gave the drone back): from the same home, where the line broke off.
// N instead of C: for a drone with its nose to the side sensor. The two sensors then swap roles,
// and this way has its own calibration and flight space (rift_calibration_side.txt,
// flight_box_side.txt) and path (--path-side). Choose with C or N before Space: the code must know
// which way is forward. K marks a corner of the flight space (kept in flight_box.txt unless --box
// says otherwise), L removes the last one: not in control and with the motors off, hold the drone
// in the eight corners, first the four low ones, then the four high ones; the screen says which.
// The space is then drawn in both sensors. It is kept as the sensors see it, so it stays in place
// when home or the calibration changes, but not when a sensor is moved. From then on it never
// steers closer than 10 cm to the space's edges, and a circle that would not fit does not start. It
// never steers on a marker that jumped farther than the drone can move, that is more than 80 cm
// from home, or whose height the two sensors disagree on: those directions hover.
//
// Cameras are picked by part of their name (the numbers Windows gives them can change):
// the front camera is "UGREEN" unless --front says otherwise, and --side adds a second camera
// in its own window. Each camera has its own exposure and threshold.
// Without --bridge it reads the cameras only, and with --latency switches the light.
// With --bridge it steers the drone, with the keys above (--calibration FILE keeps the webcams'
// calibration; without it, press C every flight).
// With --esp, B switches the light off for a moment, like the gap between two strokes. In the
// dark the tracker guesses where the LED is and keeps steering on that guess.
// In a dim (not black) room, G learns the empty room; after that, when the LED is out, the drone
// itself stands in for it, found as what differs from the empty room.
// Stop with Esc, a window's close button or Ctrl+C: all three hand the cameras back on auto
// exposure. A crash or killing the process does not.

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <csignal>
#include <cstdint>
#include <format>
#include <fstream>
#include <iostream>
#include <iterator>
#include <opencv2/highgui.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/videoio.hpp>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "lpd/bridge_link.hpp"
#include "lpd/camera_list.hpp"
#include "lpd/color.hpp"
#include "lpd/control_watch.hpp"
#include "lpd/dark_predictor.hpp"
#include "lpd/flight_space.hpp"
#include "lpd/hold_session.hpp"
#include "lpd/home_point.hpp"
#include "lpd/jump_guard.hpp"
#include "lpd/led_lock.hpp"
#include "lpd/led_tracker.hpp"
#include "lpd/motion_detector.hpp"
#include "lpd/position_fusion.hpp"
#include "lpd/rift_message.hpp"
#include "lpd/udp_led_link.hpp"
#include "lpd/udp_receiver.hpp"
#include "lpd/udp_sender.hpp"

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
const char* const kWindowName =
    "Front camera (H home, G learn room, Space control, N nudge, B dark, Esc quits)";
const char* const kSideWindowName = "Side camera";

struct Options {
    std::string front = "UGREEN";  // part of the front camera's name
    std::string camera_settings;   // --camera-settings NAME: only show that camera's settings
    bool reset_cameras = false;    // --reset-cameras: put every camera back to factory settings
    std::string side;              // part of the side camera's name; empty: front camera only
    int width = 1280;
    int height = 720;
    // The side camera (FHD Camera) only sends raw video: 1280 x 720 of that does about 5 frames
    // a second over USB, 640 x 480 does 30.
    int side_width = 640;
    int side_height = 480;
    int fps = 60;
    double exposure = -8.0;  // DirectShow scale, roughly log2(seconds): lower is darker
    int frames = 0;          // 0 means run until Esc
    bool window = true;
    bool latency = false;
    std::string esp;
    std::string save;
    std::string log;          // CSV file: one line per frame, with the LED and its offset from home
    std::string bridge;       // the tablet's address: with it, the tracker steers the drone
    std::string calibration;  // --calibration FILE: load at start, save after every C
    std::string box;          // --box FILE: the flight box, loaded at start, saved after K
    std::string path;         // --path FILE: the path P flies
    std::string path_side;    // --path-side FILE: the same with the nose to the side sensor (N)
    bool fill = false;        // P makes the path as big as fits in the flight space
    bool on_site = false;     // confirms you are next to the drone, holding the remote
    int rift_port = 0;        // --rift PORT: positions from rift_view instead of the webcams
    std::string rift_front = "QQ";  // part of the front Rift sensor's serial number
    std::string rift_side = "EE";
    bool dry_run = false;  // --dry-run: the flight steps without a drone, nothing is sent
    lpd::TrackerConfig tracker;
    std::optional<double> side_exposure;  // empty: the same as the front camera
    std::optional<int> side_threshold;
};

std::optional<Options> parse(int argc, char** argv) {
    Options options;
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg = argv[i];
        const char* value = i + 1 < argc ? argv[i + 1] : nullptr;
        const auto needs_value = arg != "--no-window" && arg != "--latency" && arg != "--on-site" &&
                                 arg != "--reset-cameras" && arg != "--dry-run" && arg != "--fill";
        if (needs_value && value == nullptr) return std::nullopt;
        if (arg == "--front")
            options.front = value;
        else if (arg == "--reset-cameras")
            options.reset_cameras = true;
        else if (arg == "--camera-settings")
            options.camera_settings = value;
        else if (arg == "--side")
            options.side = value;
        else if (arg == "--side-exposure")
            options.side_exposure = std::stod(value);
        else if (arg == "--side-threshold")
            options.side_threshold = std::stoi(value);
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
        else if (arg == "--rift")
            options.rift_port = std::stoi(value);
        else if (arg == "--rift-front")
            options.rift_front = value;
        else if (arg == "--rift-side")
            options.rift_side = value;
        else if (arg == "--path")
            options.path = value;
        else if (arg == "--path-side")
            options.path_side = value;
        else if (arg == "--fill")
            options.fill = true;
        else if (arg == "--box")
            options.box = value;
        else if (arg == "--calibration")
            options.calibration = value;
        else if (arg == "--dry-run")
            options.dry_run = true;
        else
            return std::nullopt;
        if (needs_value) ++i;
    }
    if (options.latency && options.esp.empty()) return std::nullopt;
    // A dry run is for the Rift path, and never together with a real drone.
    if (options.dry_run && (options.rift_port == 0 || !options.bridge.empty())) return std::nullopt;
    if (options.rift_port != 0 && (!options.window || options.rift_front.empty() ||
                                   options.rift_side.empty() || options.rift_port > 65535))
        return std::nullopt;
    // Steering needs you next to the drone, and the window for the keys.
    if (!options.bridge.empty() && (!options.on_site || !options.window)) return std::nullopt;
    return options;
}

// The video format the driver picked, as its four letters (MJPG, YUY2, ...).
std::string format_name(const cv::VideoCapture& camera) {
    const auto code = static_cast<unsigned>(camera.get(cv::CAP_PROP_FOURCC));
    std::string name;
    for (int shift = 0; shift < 32; shift += 8) name += static_cast<char>((code >> shift) & 0xFF);
    return name;
}

// Opens a camera and sets it up for finding the LED. Returns the exposure it had before, to put
// back at the end, or nothing if it would not open.
std::optional<double> open_camera(cv::VideoCapture& camera, int index, cv::Size size,
                                  double exposure, const Options& options, std::string_view label) {
    if (!camera.open(index, cv::CAP_DSHOW)) return std::nullopt;
    const double exposure_before = camera.get(cv::CAP_PROP_EXPOSURE);
    camera.set(cv::CAP_PROP_FRAME_WIDTH, size.width);
    camera.set(cv::CAP_PROP_FRAME_HEIGHT, size.height);
    // MJPG (compressed) after the size: some drivers only take it then, and without it two
    // cameras' raw video doesn't fit through USB at a useful frame rate.
    camera.set(cv::CAP_PROP_FOURCC, cv::VideoWriter::fourcc('M', 'J', 'P', 'G'));
    camera.set(cv::CAP_PROP_FPS, options.fps);
    camera.set(cv::CAP_PROP_BUFFERSIZE, 1);  // an old frame in a queue is added delay
    // Manual: auto exposure would brighten the room and blur the LED.
    camera.set(cv::CAP_PROP_AUTO_EXPOSURE, kManualExposure);
    camera.set(cv::CAP_PROP_EXPOSURE, exposure);
    // What the driver reports back: a camera that can't do a setting often picks another quietly.
    std::cout << label << " camera " << index << ": " << camera.get(cv::CAP_PROP_FRAME_WIDTH)
              << " x " << camera.get(cv::CAP_PROP_FRAME_HEIGHT) << ", requested " << options.fps
              << " fps, driver reports " << camera.get(cv::CAP_PROP_FPS) << ", exposure "
              << camera.get(cv::CAP_PROP_EXPOSURE) << " (was " << exposure_before << "), format "
              << format_name(camera) << "\n";
    return exposure_before;
}

// The camera driver keeps settings after the program ends, so without this the webcam stays
// dark in every other app. First the exposure it had before and OpenCV's request for auto, then
// the reset to factory settings through Windows, which every camera listens to.
void restore_camera(cv::VideoCapture& camera, double exposure_before, int index) {
    camera.set(cv::CAP_PROP_EXPOSURE, exposure_before);
    camera.set(cv::CAP_PROP_AUTO_EXPOSURE, kAutoExposure);
    // And the sure way, straight through Windows: every setting back to its factory value, on auto
    // where it can be. The FHD Camera only listens to this one.
    camera.release();
    lpd::reset_camera_to_defaults(index);
}

// --camera-settings NAME: shows that camera with its driver's own settings window, to switch
// auto exposure back on by hand when a driver ignores the tracker's request. Esc closes it.
int show_camera_settings(int index) {
    cv::VideoCapture camera;
    if (!camera.open(index, cv::CAP_DSHOW)) {
        std::cerr << "Could not open that camera.\n";
        return 1;
    }
    camera.set(cv::CAP_PROP_SETTINGS, 1);
    cv::Mat frame;
    while (!g_stop_requested && camera.read(frame) && !frame.empty()) {
        cv::imshow("Camera settings (Esc closes)", frame);
        if (cv::waitKey(30) == 27) break;
    }
    return 0;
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
        case lpd::HoldStage::kHolding:
            return "holding";
        case lpd::HoldStage::kCalibrating:
            return "calibrating";
        case lpd::HoldStage::kFollowing:
            return "following";
    }
    return "?";
}

// The drone side of the tracker, with --bridge (or --dry-run: no tablet address, nothing is
// sent). While it has control it sends the speeds every frame. Its destructor hands control back
// to the remote, whichever way the loop ends.
// With a calibration file, it starts with the calibration saved there and saves every new one.
class Flight {
  public:
    Flight(const std::string& tablet_ipv4, bool with_side, std::string calibration_path,
           std::string box_path = {}, double focal_px = 0.0)
        : session_(lpd::HoldSessionParams{.with_side = with_side, .focal_px = focal_px}),
          calibration_path_(std::move(calibration_path)),
          box_path_(std::move(box_path)),
          with_side_(with_side) {
        if (tablet_ipv4.empty())
            std::cout << "Dry run: nothing is sent to the drone.\n";
        else
            bridge_.emplace(tablet_ipv4);
        load_calibration(with_side);
        load_box();
    }
    ~Flight() { hand_back(); }

    bool in_control() const { return in_control_; }
    lpd::HoldStage stage() const { return session_.stage(); }
    // The stage, with the calibration step while calibrating, for the screen.
    std::string stage_label() const {
        if (!in_control_) return "remote";
        if (session_.stage() == lpd::HoldStage::kCalibrating)
            return "calibrating: " + session_.calibrator().step();
        return stage_name(session_.stage());
    }
    const std::string& caution() const { return session_.caution(); }
    // Why the safety checks refused a sensor's marker this round, or nullptr if they didn't
    // (or nothing was checked: not in control).
    const char* refused_front() const { return refused(session_.front_trust()); }
    const char* refused_side() const { return refused(session_.side_trust()); }

    // The calibration result for the screen, for a while after it ends.
    struct Notice {
        std::string text;
        bool good = false;
        double until_s = -1.0;
    };
    const Notice* notice(double now_s) const {
        return now_s < notice_.until_s ? &notice_ : nullptr;
    }

    // Takes control and holds home, or only hovers without a calibration.
    void take_control(double now_s, const lpd::HomePoint& front_home,
                      const lpd::HomePoint& side_home) {
        if (!corners_.empty() && !has_space_)
            return tell(now_s,
                        "flight space not finished: mark the other corners (K) or remove all (L)",
                        false);
        if (const std::string problem = home_problem(front_home, side_home); !problem.empty())
            return tell(now_s, "not taking control: " + problem, false);
        session_.take_control();
        if (bridge_) bridge_->virtual_stick(true);
        watch_.start(now_s);
        in_control_ = true;
        shown_stage_ = session_.stage();
        if (session_.stage() == lpd::HoldStage::kHolding)
            std::cout << "Virtual Stick on: holding home. C calibrates again, V and O circle, "
                         "Space hands back.\n";
        else
            std::cout << "Virtual Stick on: no calibration yet, so only hovering. Press C to "
                         "calibrate; after that it holds home.\n";
    }

    void hand_back() {
        if (!in_control_) return;
        if (bridge_) {
            bridge_->send_speed(0.0, 0.0, 0.0);
            for (int i = 0; i < 3; ++i) bridge_->virtual_stick(false);  // UDP can lose one
        }
        in_control_ = false;
        waiting_since_s_.reset();
        std::cout << "Virtual Stick off: the remote steers.\n";
    }

    void start_calibration(double now_s, const std::optional<lpd::PixelOffset>& front,
                           const std::optional<lpd::PixelOffset>& side) {
        if (!in_control_ || session_.stage() == lpd::HoldStage::kCalibrating) return;
        if (!session_.start_calibration(now_s, front, side)) {
            std::cout << "To calibrate: home set (H), marker in view of every sensor.\n";
            return;
        }
        shown_stage_ = session_.stage();
        const lpd::Vec3& push = session_.drift_push();
        say(
            std::format("calibrating with a push against the drift of {:+.0f} cm/s right; {:+.0f} "
                        "forward; {:+.0f} up",
                        100.0 * push.x, 100.0 * push.y, 100.0 * push.z));
        std::cout << "Calibrating from home: right, left, up, down, forward, backward, 30 cm "
                     "each and back home in between, about a minute. "
                     "Space hands back to the remote at any moment.\n";
    }

    // V and O: a circle.
    void start_circle(double now_s, lpd::CirclePlane plane, lpd::HomePoint& front_home,
                      lpd::HomePoint& side_home) {
        fly(now_s, lpd::circle_as_path({}, plane), "circle", front_home, side_home);
    }

    void stop_path() {
        waiting_since_s_.reset();
        session_.stop_path();
    }

    // P: flies the path in this file (see lpd::path_from_text), read again at every press so it
    // can be changed between flights.
    void start_path(double now_s, const std::string& path_file, lpd::HomePoint& front_home,
                    lpd::HomePoint& side_home, bool fill) {
        std::ifstream file(path_file);
        const std::string text{std::istreambuf_iterator<char>(file), {}};
        const auto path = file ? lpd::path_from_text(text) : std::nullopt;
        if (!path) return tell(now_s, "path not started: could not read " + path_file, false);
        fly(now_s, *path, "path", front_home, side_home, fill);
    }

    // R: goes on with a path that stopped halfway. Home and size stay as they were.
    void go_on(double now_s) {
        if (!in_control_ || session_.stage() != lpd::HoldStage::kHolding)
            return tell(now_s, "not going on: take control first (Space)", false);
        if (!stopped_at_s_) return tell(now_s, "there is no stopped path to go on with", false);
        path_ = lpd::rest_of(path_, *stopped_at_s_);
        path_name_ = "rest of the path";
        stopped_at_s_.reset();
        waiting_since_s_ = now_s;
        tell(now_s, "going on where the path stopped. X stops it.", true);
    }

    // How far into the path it is, for the log. Nothing when no path is flown.
    std::optional<double> path_time_s() const {
        if (!in_control_ || session_.stage() != lpd::HoldStage::kFollowing) return std::nullopt;
        return session_.path_time_s();
    }

    // The light for this round: the path's colour while it is flown, otherwise off.
    lpd::Rgbw path_light() const { return in_control_ ? session_.path_light() : lpd::kLedOff; }

    // The points of the path being flown, or about to be, as both sensors see them, for the
    // screen. Empty without a flight space.
    std::vector<lpd::SpaceCorner> path_seen() const {
        std::vector<lpd::SpaceCorner> seen;
        if (!space_ || (!waiting_since_s_ && session_.stage() != lpd::HoldStage::kFollowing))
            return seen;
        for (const lpd::Waypoint& point : path_.waypoints)
            seen.push_back(lpd::seen_from_home(
                corners_, *space_, {point.position_m.x, point.position_m.y, point.position_m.z}));
        return seen;
    }

    const std::vector<lpd::SpaceCorner>& corners() const { return corners_; }
    bool has_space() const { return has_space_; }

    // Why home (H) can't be here in the flight space, or empty if it can. A home closer to a wall
    // than the drone may fly would leave it pulling at that wall.
    std::string home_problem(const lpd::HomePoint& front_home,
                             const lpd::HomePoint& side_home) const {
        const auto front = front_home.position();
        const auto side = side_home.position();
        if (!has_space_ || !session_.calibration() || !front || !side) return {};
        const auto space = lpd::space_around_home(corners_, *session_.calibration(), *front, *side);
        if (!space) return "home doesn't fit the flight space: was a sensor moved, or a lamp seen?";
        constexpr double kRoom_m = lpd::HoldSessionParams{}.box_margin_m + 0.05;  // and a little
        const auto wall = lpd::nearest_wall(space->walls, {});
        if (wall.distance_m >= kRoom_m) return {};
        return std::format("home is {:.0f} cm from the {}, it needs {:.0f}: move away and press H",
                           100.0 * wall.distance_m, wall.name, 100.0 * kRoom_m);
    }

    // H: home is where the drone is now. In control, a home too close to a wall is refused.
    void set_home(double now_s, const std::optional<lpd::LedDetection>& front,
                  const std::optional<lpd::LedDetection>& side, lpd::HomePoint& front_home,
                  lpd::HomePoint& side_home) {
        if (!front || (with_side_ && !side))
            return tell(now_s, "home not set: the marker must be green in every sensor", false);
        if (in_control_ && session_.stage() != lpd::HoldStage::kHolding &&
            session_.stage() != lpd::HoldStage::kHovering)
            return tell(now_s, "home not moved: first let it finish, or stop it with X", false);
        lpd::HomePoint new_front;
        lpd::HomePoint new_side;
        new_front.set(*front);
        if (side) new_side.set(*side);
        const std::string problem = home_problem(new_front, new_side);
        if (in_control_ && !problem.empty())
            return tell(now_s, "home not moved: " + problem, false);
        stopped_at_s_.reset();  // it hangs from the old home
        move_home(*front, side.value_or(lpd::LedDetection{}), front_home, side_home);
        tell(now_s, problem.empty() ? "home set" : problem, problem.empty());
    }

    // The wall the drone is closest to, for the screen, or empty without a flight space.
    const std::string& wall_text() const { return wall_text_; }

    // What to do next for the flight space, or empty when it's finished or the code steers.
    std::string corner_prompt() const {
        // As seen from the front sensor, looking into the room: the side sensor is on the right.
        static constexpr std::array<const char*, 4> kWhere{"front right", "front left", "back left",
                                                           "back right"};
        if (in_control_ || has_space_) return {};
        if (corners_.size() == lpd::kBoxCorners) return "These corners don't work: L removes one";
        const std::size_t next = corners_.size();
        return std::format("Corner {} of {}: {} {}. K marks, L removes", next + 1, lpd::kBoxCorners,
                           next < kWhere.size() ? "LOW" : "HIGH", kWhere[next % kWhere.size()]);
    }

    // K: the drone is in a corner of the space it may use. The last one finishes and saves it.
    void mark_corner(double now_s, const std::optional<lpd::LedDetection>& front,
                     const std::optional<lpd::LedDetection>& side) {
        if (in_control_)
            return tell(now_s, "corner not marked: hand back first (Space), motors off", false);
        if (corners_.size() == lpd::kBoxCorners)
            return tell(now_s, "all corners are marked: L removes the last one", false);
        if (!front || !side)
            return tell(now_s, "corner not marked: the marker must be green in both sensors",
                        false);
        corners_.push_back({*front, *side});
        if (corners_.size() < lpd::kBoxCorners)
            return tell(now_s, std::format("corner {} marked", corners_.size()), true);
        has_space_ = lpd::is_space(corners_);
        if (!has_space_)
            return tell(now_s,
                        "no space between these corners: are 1 to 4 low and 5 to 8 high, in the "
                        "same round?",
                        false);
        std::ofstream file(box_path_);
        file << lpd::corners_to_text(corners_);
        file.close();
        tell(now_s,
             std::format("flight space {} {}", file ? "saved to" : "NOT saved to", box_path_),
             static_cast<bool>(file));
    }

    // L: removes the last corner, and with it the space, until all are marked again.
    void remove_corner(double now_s) {
        if (in_control_) return tell(now_s, "corner not removed: hand back first (Space)", false);
        if (corners_.empty()) return tell(now_s, "there are no corners to remove", false);
        corners_.pop_back();
        has_space_ = false;
        session_.clear_box();
        tell(now_s, std::format("corner {} removed", corners_.size() + 1), true);
    }

    // Every round, before update: where the walls are from home, and where the drone is between
    // them.
    void place_in_space(const std::optional<lpd::LedDetection>& front,
                        const std::optional<lpd::LedDetection>& side,
                        const lpd::HomePoint& front_home, const lpd::HomePoint& side_home) {
        session_.clear_box();
        space_.reset();
        session_.set_place(std::nullopt);
        wall_text_.clear();
        const auto front_at = front_home.position();
        const auto side_at = side_home.position();
        if (!has_space_ || !session_.calibration()) return;
        // Only a calibration of this flight says how far the corners are.
        if (calibrated_) corners_ = session_.with_places(corners_, front_home, side_home);
        const auto seen = front && side ? lpd::place_in_space(corners_, *front, *side)
                                        : std::optional<lpd::SpacePlace>{};
        // Before there is a home, the distances are measured from where the drone is.
        const auto& front_from = front_at ? front_at : front;
        const auto& side_from = side_at ? side_at : side;
        if (!front_from || !side_from) return;
        space_ = lpd::space_around_home(corners_, *session_.calibration(), *front_from, *side_from);
        if (!space_) return;
        session_.set_box(space_->walls);
        if (!seen) return;
        const lpd::BoxPoint at = space_->from_home(*seen);
        session_.set_place(at);
        const auto wall = lpd::nearest_wall(space_->walls, at);
        wall_text_ =
            wall.distance_m >= 0.0
                ? std::format("{:.0f} cm to the {}", 100.0 * wall.distance_m, wall.name)
                : std::format("{:.0f} cm past the {}", -100.0 * wall.distance_m, wall.name);
    }

    // A command as the camera will see it, in pixels per second. Zero without a calibration.
    lpd::PixelVelocity in_pixels(const lpd::HoldCommand& command) const {
        lpd::PixelVelocity velocity;
        if (const auto& calibration = session_.calibration()) {
            velocity.x_px_s = command.right_mps * calibration->right.px_per_m;
            velocity.y_px_s = command.up_mps * calibration->up.px_per_m;
        }
        return velocity;
    }

    // The same for the side camera: forward and back is its x, up its y.
    lpd::PixelVelocity in_side_pixels(const lpd::HoldCommand& command) const {
        lpd::PixelVelocity velocity;
        if (const auto& calibration = session_.calibration()) {
            if (calibration->forward)
                velocity.x_px_s = command.forward_mps * calibration->forward->px_per_m;
            if (calibration->side_up)
                velocity.y_px_s = command.up_mps * calibration->side_up->px_per_m;
        }
        return velocity;
    }

    // Sends this frame's speeds and returns them, for the screen and the log.
    lpd::HoldCommand update(double now_s, const std::optional<lpd::PixelOffset>& front,
                            const std::optional<lpd::PixelOffset>& side) {
        if (!in_control_) return {};
        const lpd::HoldCommand command = session_.update(now_s, front, side);
        // Kept when the path stops halfway, for R.
        if (session_.stage() == lpd::HoldStage::kFollowing) stopped_at_s_ = session_.path_time_s();
        const std::string stop =
            watch_.check(now_s, bridge_ ? bridge_->code_steers() : std::optional(true),
                         session_.front_trust() == lpd::SensorTrust::kTrusted,
                         !with_side_ || session_.side_trust() == lpd::SensorTrust::kTrusted);
        if (!stop.empty()) {
            hand_back();
            tell(now_s,
                 "THE REMOTE STEERS: " + stop +
                     (stopped_at_s_ ? ". Space and then R goes on with the path" : ""),
                 false);
            std::cout << '\a';
            return {};
        }
        if (bridge_) bridge_->send_speed(command.right_mps, command.forward_mps, command.up_mps);
        if (session_.stage() != shown_stage_) report_new_stage(now_s);
        if (waiting_since_s_) start_when_there(now_s);
        return command;
    }

    const std::optional<lpd::Calibration>& calibration() const { return session_.calibration(); }
    // What happened since the last call (why a calibration was refused, a circle done), for the
    // log, without commas.
    std::string take_events() {
        std::ranges::replace(events_, ',', ';');
        return std::exchange(events_, {});
    }

    // Prints and logs this, and shows it on the screen for a while: green when good, red when not.
    void tell(double now_s, const std::string& text, bool good) {
        notice_ = {text, good, now_s + kNoticeTime_s};
        say(text);
    }

  private:
    // Flies this path from home. With a flight space it first moves home to where the path has the
    // most room, and starts once the drone is there. Fill: first makes the path as big as fits.
    void fly(double now_s, const lpd::Show& path, const std::string& name,
             lpd::HomePoint& front_home, lpd::HomePoint& side_home, bool fill = false) {
        if (!in_control_) return tell(now_s, name + " not started: not in control", false);
        if (session_.stage() != lpd::HoldStage::kHolding)
            return tell(now_s, name + " not started: not holding home", false);
        path_ = path;
        path_name_ = name;
        stopped_at_s_.reset();
        if (space_) {
            // Seen from the middle of the space: from home its walls can look crooked.
            constexpr double kMargin_m = lpd::HoldSessionParams{}.box_margin_m;
            const lpd::SpaceCorner middle = lpd::middle_of(corners_);
            const auto space = lpd::space_around_home(
                corners_,
                *session_.calibration_from_home(*front_home.offset_of(middle.front),
                                                *side_home.offset_of(middle.side)),
                middle.front, middle.side);
            std::optional<lpd::SpaceCorner> home;
            if (fill && !calibrated_)
                return tell(now_s, name + " not started: calibrate first (C)", false);
            if (fill) {
                const auto fit = lpd::biggest_fit(corners_, path, kMargin_m + kWobble_m);
                if (fit) {
                    home = fit->home;
                    path_ = lpd::enlarged(path, fit->times);
                    say(std::format("the {} is made {:.2f} times as big to fill the space", name,
                                    fit->times));
                }
            } else if (space) {
                home = lpd::roomiest_home(corners_, *space, path_, kMargin_m);
            }
            if (!home)
                return tell(now_s, name + " not started: it is too big for the flight space",
                            false);
            move_home(home->front, home->side, front_home, side_home);
            // The fit looks at the slanted walls, start_path at a straight box around home: on
            // 2026-12-14 that refused a path that filled the space, for 2 cm. Both must agree.
            if (fill)
                if (const auto around = lpd::space_around_home(corners_, *session_.calibration(),
                                                               home->front, home->side))
                    path_ = lpd::shrunk_to_fit(path_, around->walls, kMargin_m);
            tell(now_s, "flying to where the " + name + " has the most room. X stops it.", true);
        }
        waiting_since_s_ = now_s;
    }

    void move_home(const lpd::LedDetection& front, const lpd::LedDetection& side,
                   lpd::HomePoint& front_home, lpd::HomePoint& side_home) {
        // Only a calibration of this flight says how the sensors see the rest of the space.
        if (calibrated_ && front_home.is_set() && side_home.is_set())
            session_.home_moved(*front_home.offset_of(front), *side_home.offset_of(side));
        else
            session_.home_moved();
        front_home.set(front);
        if (with_side_) side_home.set(side);
    }

    // The path starts as soon as the drone is at home, and has had a moment to get there.
    void start_when_there(double now_s) {
        if (space_ && now_s - *waiting_since_s_ < kSettle_s) return;
        if (session_.start_path(now_s, path_, path_name_)) {
            waiting_since_s_.reset();
            shown_stage_ = session_.stage();
            tell(now_s,
                 std::format("Now flying the {}: {:.0f} s. X stops it.", path_name_,
                             path_.duration_s()),
                 true);
        } else if (!space_ || now_s - *waiting_since_s_ > kGetThere_s) {
            waiting_since_s_.reset();
            tell(now_s, session_.path_end(), false);
        }
    }
    static constexpr double kWobble_m = 0.05;  // a filling path stays this much farther from walls
    static constexpr double kSettle_s = 2.0;
    static constexpr double kGetThere_s = 20.0;

    // Prints something that happened, and keeps it for the log.
    void say(const std::string& text) {
        std::cout << text << "\n";
        if (!events_.empty()) events_ += " / ";
        events_ += text;
    }

    void load_calibration(bool with_side) {
        if (calibration_path_.empty()) return;
        std::ifstream file(calibration_path_);
        if (!file) {
            std::cout << "No calibration in " << calibration_path_ << " yet: press C in flight.\n";
            return;
        }
        const std::string text{std::istreambuf_iterator<char>(file), {}};
        auto calibration = lpd::calibration_from_text(text);
        if (!calibration || (with_side && !calibration->forward)) {
            std::cout << calibration_path_ << " is not a usable calibration: press C in flight.\n";
            return;
        }
        session_.set_calibration(*calibration);
        std::cout << "Calibration from " << calibration_path_ << ": " << describe(*calibration)
                  << ". If the sensors were moved since, press C in flight.\n";
    }

    void load_box() {
        if (box_path_.empty()) return;
        std::ifstream file(box_path_);
        if (!file) {
            std::cout << "No flight space in " << box_path_ << ": only the 80 cm fence applies. "
                      << "K marks its corners.\n";
            return;
        }
        const std::string text{std::istreambuf_iterator<char>(file), {}};
        const auto corners = lpd::corners_from_text(text);
        if (!corners) {
            std::cout << box_path_ << " is not a usable flight space: only the 80 cm fence "
                      << "applies. K marks a new one.\n";
            return;
        }
        corners_ = *corners;
        has_space_ = true;
        std::cout << "Flight space from " << box_path_
                  << ". If the sensors were moved since, mark it again (L, then K).\n";
    }

    void save_calibration(const lpd::Calibration& calibration) const {
        if (calibration_path_.empty()) return;
        std::ofstream file(calibration_path_);
        file << lpd::calibration_to_text(calibration);
        std::cout << (file ? "Saved to " : "Could not save to ") << calibration_path_ << "\n";
    }

    const char* refused(lpd::SensorTrust trust) const {
        const bool checked = in_control_ && session_.stage() != lpd::HoldStage::kHovering;
        if (!checked || trust == lpd::SensorTrust::kTrusted || trust == lpd::SensorTrust::kLost)
            return nullptr;
        return lpd::trust_text(trust);
    }

    static std::string describe(const lpd::Calibration& calibration) {
        std::string text = std::format("{:.0f} px/m right, {:.0f} px/m up",
                                       calibration.right.px_per_m, calibration.up.px_per_m);
        if (calibration.forward)
            text += std::format(", {:.0f} px/m forward", calibration.forward->px_per_m);
        if (calibration.side_up)
            text += std::format(", {:.0f} px/m up (side)", calibration.side_up->px_per_m);
        return text;
    }

    void report_new_stage(double now_s) {
        const lpd::HoldStage before = shown_stage_;
        shown_stage_ = session_.stage();
        if (before == lpd::HoldStage::kCalibrating) {
            const auto& calibrator = session_.calibrator();
            if (calibrator.result()) {
                notice_ = {"Calibrated: " + describe(*calibrator.result()), true,
                           now_s + kNoticeTime_s};
                save_calibration(*calibrator.result());
                calibrated_ = true;
            } else {
                notice_ = {"Calibration refused: " + calibrator.failure(), false,
                           now_s + kNoticeTime_s};
            }
            say(notice_.text);
        }
        if (before == lpd::HoldStage::kFollowing) {
            const std::string& end = session_.path_end();
            const bool done = end.ends_with(" done");
            if (done) stopped_at_s_.reset();
            tell(now_s, done || !stopped_at_s_ ? end : end + ". R goes on from there", done);
        }
        std::cout << "Now " << stage_name(shown_stage_) << "\n";
    }

    std::optional<lpd::BridgeLink> bridge_;  // empty in a dry run
    lpd::ControlWatch watch_;
    lpd::HoldSession session_;
    std::string calibration_path_;
    bool calibrated_ = false;  // in this flight, not from the file
    std::string box_path_;
    static constexpr double kNoticeTime_s = 15.0;  // how long a result stays on screen
    std::vector<lpd::SpaceCorner> corners_;        // of the flight space, marked with K
    std::optional<lpd::SpaceAroundHome> space_;    // this round's, from home
    lpd::Show path_;                               // being flown, or waiting for the drone
    std::string path_name_;
    std::optional<double> waiting_since_s_;  // on its way to where the path starts
    std::optional<double> stopped_at_s_;     // how far path_ came, while it is not finished
    bool has_space_ = false;                 // all corners marked, with room between them
    std::string wall_text_;
    bool with_side_ = false;
    std::string events_;  // since the last log row
    bool in_control_ = false;
    lpd::HoldStage shown_stage_ = lpd::HoldStage::kHovering;
    Notice notice_;
};

// One camera's columns: found, x_px, y_px, home_set, offset_x_px, offset_y_px.
// An empty cell means "no value": no LED in view, or no home set yet.
void write_camera_columns(std::ofstream& log, const std::optional<lpd::LedDetection>& led,
                          const lpd::HomePoint& home) {
    log << (led ? 1 : 0) << ',';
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
}

// One camera's view: what it saw this frame, its own home point, and how it finds the LED when
// the LED itself is out (the drone's body, or a guess).
struct View {
    cv::Mat frame;
    std::optional<lpd::LedDetection> led;
    std::vector<lpd::PixelOffset> drone_candidates;  // what differs from the empty room
    std::optional<lpd::FusedPosition> position;      // the LED, or the drone standing in
    lpd::HomePoint home;
    lpd::LedLock led_lock;  // which bright spot is the LED: not a lamp, not its reflection
    lpd::MotionDetector motion;
    lpd::PositionFusion fusion;
    lpd::DarkPredictor predictor;
    lpd::PixelVelocity sent_px_s;  // last frame's command, as this camera sees it
    int detected_count = 0;
    int drone_count = 0;  // frames where the drone stood in for the LED
};

// Looks at this frame: the LED, the drone, and the position they give together, then the guess.
void look(View& view, const lpd::TrackerConfig& tracker, double now_s) {
    // After a dark stretch, the LED comes back where the drone or the guess was last frame.
    std::optional<lpd::PixelOffset> expected;
    if (view.position && view.position->source == lpd::PositionSource::kDrone) {
        expected = view.position->point;
    } else if (view.predictor.guessing()) {
        expected = view.predictor.position();
    }
    view.led = view.led_lock.pick(lpd::find_led_candidates(view.frame, tracker), view.motion.room(),
                                  expected);
    view.drone_candidates = view.motion.find(view.frame);
    std::optional<lpd::PixelOffset> led_point;
    if (view.led) led_point = lpd::PixelOffset{view.led->x_px, view.led->y_px};
    view.position = view.fusion.update(led_point, view.drone_candidates);
    if (view.led) ++view.detected_count;
    if (view.position && view.position->source == lpd::PositionSource::kDrone) ++view.drone_count;
    std::optional<lpd::PixelOffset> seen;
    if (view.position) seen = view.position->point;
    view.predictor.update(now_s, seen, view.sent_px_s);
}

// The offset from home this camera may steer on. The LED itself always. While holding, also the
// drone standing in for it, and in a planned dark stretch the guess. Never during the nudges:
// their checks must only see the real LED. Otherwise nothing, which means hover.
std::optional<lpd::PixelOffset> steering_offset(const View& view, bool holding, bool planned_dark) {
    if (view.led) return view.home.offset_of(*view.led);
    if (!holding) return std::nullopt;
    std::optional<lpd::PixelOffset> point;
    if (view.position) point = view.position->point;
    if (!point && planned_dark && view.predictor.guessing()) point = view.predictor.position();
    if (!point) return std::nullopt;
    return view.home.offset_of({point->x_px, point->y_px, 0});
}

// The drone's body when it stands in for the LED: a blue circle where the LED should be.
void draw_drone(cv::Mat& frame, const View& view) {
    if (!view.position || view.position->source != lpd::PositionSource::kDrone) return;
    const cv::Point centre{static_cast<int>(view.position->point.x_px),
                           static_cast<int>(view.position->point.y_px)};
    cv::circle(frame, centre, 32, {255, 120, 0}, 2);
    cv::putText(frame, "DRONE", {centre.x + 36, centre.y}, cv::FONT_HERSHEY_SIMPLEX, 0.7,
                {255, 120, 0}, 2);
}

// One CSV line per frame: the front camera, the flight, the guess, then the side camera.
void write_log_line(std::ofstream& log, double time_s, const View& front, const View* side,
                    std::string_view stage, const lpd::HoldCommand& command) {
    const lpd::DarkPredictor& predictor = front.predictor;
    log << std::format("{:.3f},", time_s);
    write_camera_columns(log, front.led, front.home);
    log << std::format(",{},{:.3f},{:.3f},{:.3f},", stage, command.right_mps, command.up_mps,
                       command.forward_mps);
    const auto guess = predictor.position();
    if (predictor.guessing() && guess) {
        log << std::format("1,{:.1f},{:.1f},", guess->x_px, guess->y_px);
    } else {
        log << "0,,,";
    }
    write_camera_columns(log, side ? side->led : std::nullopt,
                         side ? side->home : lpd::HomePoint{});
    // Where each camera thinks the LED is when the drone stands in for it.
    for (const View* view : {&front, side}) {
        if (view && view->position && view->position->source == lpd::PositionSource::kDrone) {
            log << std::format(",1,{:.1f},{:.1f}", view->position->point.x_px,
                               view->position->point.y_px);
        } else {
            log << ",0,,";
        }
    }
    log << '\n';
}

// The measured frame rate, top right: the guess in the dark assumes about 50 frames a second.
void draw_fps(cv::Mat& frame, double fps) {
    cv::putText(frame, std::format("{:.0f} fps", fps), {frame.cols - 140, 40},
                cv::FONT_HERSHEY_SIMPLEX, 0.9, {200, 200, 200}, 2);
}

// Reads one frame from each camera, as close together in time as possible: first both grab a
// picture, then both hand it over. Reading them one after the other would add a frame of delay.
bool read_frames(cv::VideoCapture& front_camera, cv::VideoCapture* side_camera, View& front,
                 View* side) {
    if (!front_camera.grab()) return false;
    if (side_camera && !side_camera->grab()) return false;
    if (!front_camera.retrieve(front.frame) || front.frame.empty()) return false;
    if (side_camera && (!side_camera->retrieve(side->frame) || side->frame.empty())) return false;
    return true;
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
        std::format("{}, right {:+.2f}, up {:+.2f}, forward {:+.2f} m/s", stage, command.right_mps,
                    command.up_mps, command.forward_mps);
    cv::putText(frame, text, {20, 120}, cv::FONT_HERSHEY_SIMPLEX, 0.9, {255, 255, 0}, 2);
}

int run_live(cv::VideoCapture& camera, cv::VideoCapture* side_camera, const Options& options) {
    View front;
    std::optional<View> side_view;
    if (side_camera) side_view.emplace();
    View* side = side_view ? &*side_view : nullptr;
    lpd::TrackerConfig side_tracker = options.tracker;
    if (options.side_threshold) side_tracker.brightness_threshold = *options.side_threshold;
    // Short names for the front camera's view, which the flight code below steers on.
    cv::Mat& frame = front.frame;
    std::optional<lpd::LedDetection>& led = front.led;
    lpd::HomePoint& home = front.home;
    int frame_count = 0;
    int window_frames = 0;
    double fps = 0.0;
    auto window_start = Clock::now();
    const auto run_start = Clock::now();
    std::ofstream log;
    if (!options.log.empty()) {
        log.open(options.log);
        if (!log) {
            std::cerr << "Could not open the log file " << options.log << ".\n";
            return 1;
        }
        log << "time_s,found,x_px,y_px,home_set,offset_x_px,offset_y_px,stage,right_mps,up_mps,"
               "forward_mps,guessing,guess_x_px,guess_y_px,side_found,side_x_px,side_y_px,side_"
               "home_set,"
               "side_offset_x_px,side_offset_y_px,drone,drone_x_px,drone_y_px,side_drone,"
               "side_drone_x_px,side_drone_y_px\n";
    }
    std::optional<Flight> flight;
    if (!options.bridge.empty())
        flight.emplace(options.bridge, side_camera != nullptr, options.calibration);
    std::optional<lpd::UdpLedLink> light;
    if (!options.esp.empty()) light.emplace(options.esp, kEspPort);
    std::optional<double> light_back_at_s;  // while the light is off for B
    bool light_coming_back = false;         // B is over: switching the light on again
    double steer_on_guess_until_s = -1.0;   // B: the hold may use the guess until then

    while ((options.frames == 0 || frame_count < options.frames) && !g_stop_requested) {
        if (!read_frames(camera, side_camera, front, side)) {
            std::cerr << "A camera stopped sending frames.\n";
            return 1;
        }
        const double now_s = seconds_since(run_start);
        const auto guess_before =
            front.predictor.guessing() ? front.predictor.position() : std::nullopt;
        look(front, options.tracker, now_s);
        if (side) look(*side, side_tracker, now_s);
        ++frame_count;
        ++window_frames;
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

        if (planned_dark && guess_before && led)
            std::cout << std::format("LED back: the guess was {:.0f} px off in x, {:.0f} in y\n",
                                     led->x_px - guess_before->x_px,
                                     led->y_px - guess_before->y_px);

        const bool holding =
            flight && flight->in_control() && flight->stage() == lpd::HoldStage::kHolding;
        const auto offset = steering_offset(front, holding, planned_dark);
        std::optional<lpd::PixelOffset> side_offset;
        if (side) side_offset = steering_offset(*side, holding, planned_dark);
        const lpd::HoldCommand command =
            flight ? flight->update(now_s, offset, side_offset) : lpd::HoldCommand{};
        if (flight) {
            front.sent_px_s = flight->in_pixels(command);
            if (side) side->sent_px_s = flight->in_side_pixels(command);
        }
        const char* stage = flight && flight->in_control() ? stage_name(flight->stage()) : "remote";
        if (log.is_open()) write_log_line(log, now_s, front, side, stage, command);

        const double elapsed = seconds_since(window_start);
        if (elapsed >= 1.0) {
            fps = window_frames / elapsed;
            std::cout << fps << " fps  ";
            if (led)
                std::cout << "LED at (" << led->x_px << ", " << led->y_px << "), area "
                          << led->area_px << " px";
            else
                std::cout << "no LED";
            if (side && side->led)
                std::cout << "  side: LED at (" << side->led->x_px << ", " << side->led->y_px
                          << "), area " << side->led->area_px << " px";
            else if (side)
                std::cout << "  side: no LED";
            std::cout << "\n";
            window_frames = 0;
            window_start = Clock::now();
        }
        if (options.window) {
            draw_detection(frame, led);
            draw_home(frame, home, led);
            draw_drone(frame, front);
            draw_guess(frame, front.predictor);
            if (flight) draw_flight(frame, flight->stage_label(), command);
            draw_fps(frame, fps);
            cv::imshow(kWindowName, frame);
            if (side) {
                draw_detection(side->frame, side->led);
                draw_home(side->frame, side->home, side->led);
                draw_drone(side->frame, *side);
                draw_guess(side->frame, side->predictor);
                cv::imshow(kSideWindowName, side->frame);
            }
            const int key = cv::waitKey(1);
            if (key == 27) break;
            if (cv::getWindowProperty(kWindowName, cv::WND_PROP_VISIBLE) < 1) break;  // closed
            if (side && cv::getWindowProperty(kSideWindowName, cv::WND_PROP_VISIBLE) < 1) break;
            if (key == 'h' || key == 'H') {
                if (led) {
                    home.set(*led);
                    std::cout << "Home set at (" << led->x_px << ", " << led->y_px << ")\n";
                }
                if (side && side->led) {
                    side->home.set(*side->led);
                    std::cout << "Side home set at (" << side->led->x_px << ", " << side->led->y_px
                              << ")\n";
                }
            }
            if (key == 'g' || key == 'G') {
                front.motion.start_learning();
                if (side) side->motion.start_learning();
                std::cout << "Learning the empty room for about a second: keep the drone out of "
                             "the picture.\n";
            }
            if (key == ' ' && flight) {
                if (flight->in_control())
                    flight->hand_back();
                else
                    flight->take_control(now_s, {}, {});  // no flight space with webcams
            }
            if ((key == 'c' || key == 'C') && flight) {
                // The cameras' real view, never a guess or the drone standing in for the LED.
                if (led && (!side || side->led))
                    flight->start_calibration(now_s, offset, side_offset);
                else
                    std::cout << "To calibrate: take control with Space, LED in view"
                              << (side ? " of both cameras" : "") << ".\n";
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
    std::cout << "LED found in " << front.detected_count << " of " << frame_count
              << " frames, the drone stood in for it in " << front.drone_count << "\n";
    if (side)
        std::cout << "Side camera: LED found in " << side->detected_count << " of " << frame_count
                  << " frames, the drone stood in for it in " << side->drone_count << "\n";
    if (!options.save.empty() && !frame.empty()) {
        draw_detection(frame, led);
        draw_home(frame, home, led);
        cv::imwrite(options.save, frame);
        std::cout << "Saved " << options.save << "\n";
    }
    return 0;
}

// --rift: the two Rift sensors, as rift_view reports them.

constexpr double kRiftFocal_px = 728.1;  // of the lens, fitted to the flight of 2026-12-12
constexpr double kRiftFresh_s = 0.15;    // older than this, a sensor's report counts as no report
constexpr double kRiftScale = 0.5;       // the 1280 x 960 pictures drawn at half size
const char* const kRiftWindowName =
    "Flight tracker (H home, Space control, C or N calibrate, V upright circle, O flat circle, X "
    "stop, "
    "R go on, "
    "K corner, L remove corner, Esc)";

// One Rift sensor as the tracker sees it: its newest report, when it came, and its home.
struct RiftView {
    std::string name;  // part of the serial number
    std::optional<lpd::RiftSighting> latest;
    double received_s = -1.0;
    lpd::HomePoint home;
    std::optional<lpd::LedDetection> marker;  // this round's marker, from look_rift
    int usable_count = 0;   // steering-loop rounds in which rift_view had the marker
    int refused_count = 0;  // rounds in which the flight's safety checks refused it
};

// This round's marker, if rift_view has it: found, proved to blink, and recent. Whether the drone
// may steer on it is up to the flight's safety checks (HoldSession).
void look_rift(RiftView& view, double now_s) {
    view.marker.reset();
    if (!view.latest || !view.latest->usable() || now_s - view.received_s > kRiftFresh_s) return;
    view.marker = lpd::LedDetection{view.latest->x_px, view.latest->y_px, 0};
    ++view.usable_count;
}

// What a sensor's report says, in a few words without commas, for the screen, the console and
// the log. refused: why the flight's safety checks did not trust the marker, if they didn't.
std::string rift_status(const RiftView& view, double now_s, const char* refused) {
    if (view.name == "none") return "not used";
    if (!view.latest || now_s - view.received_s > kRiftFresh_s) return "no reports";
    if (view.latest->searching) return "searching";
    if (!view.latest->confirmed) return "checking the blink";
    if (refused) return std::string("NOT TRUSTED: ") + refused;
    return view.latest->dark ? "marker (in a blink)" : "marker";
}

// Sends the flight space to rift_view, which draws it over the live pictures: "space NAME X Y X Y
// ..." with the corners as that sensor sees them, and "text ..." with what to do next.
void send_space(lpd::UdpSender& live_view, const Flight& flight, const RiftView& front,
                const RiftView& side, double now_s) {
    std::string front_text = "space " + front.name;
    std::string side_text = "space " + side.name;
    for (const lpd::SpaceCorner& corner : flight.corners()) {
        front_text += std::format(" {:.1f} {:.1f}", corner.front.x_px, corner.front.y_px);
        side_text += std::format(" {:.1f} {:.1f}", corner.side.x_px, corner.side.y_px);
    }
    live_view.send(front_text);
    live_view.send(side_text);
    const auto* notice = flight.notice(now_s);
    live_view.send(std::format("text {}{}{}", flight.corner_prompt(), flight.wall_text(),
                               notice ? "   [" + notice->text + "]" : std::string{}));
}

// A position in a sensor's picture, in its half of the window.
cv::Point rift_point(double x_px, double y_px) {
    return {static_cast<int>(x_px * kRiftScale), static_cast<int>(y_px * kRiftScale)};
}

// The flight space as one sensor sees it: the marked corners, numbered, with the edges between
// them, and once all are marked see-through walls.
void draw_space(cv::Mat panel, const std::vector<cv::Point>& corners, bool filled_in) {
    const cv::Scalar colour{230, 160, 40};
    for (const auto& wall : lpd::kBoxWalls) {
        std::vector<cv::Point> marked;
        for (std::size_t i = 0; i < wall.size(); ++i) {
            const std::size_t from = wall[i];
            const std::size_t to = wall[(i + 1) % wall.size()];
            if (from < corners.size()) marked.push_back(corners[from]);
            if (from < corners.size() && to < corners.size())
                cv::line(panel, corners[from], corners[to], colour, 1, cv::LINE_AA);
        }
        if (!filled_in) continue;
        cv::Mat filled = panel.clone();
        cv::fillPoly(filled, std::vector{marked}, colour);
        cv::addWeighted(filled, 0.12, panel, 0.88, 0.0, panel);
    }
    for (std::size_t i = 0; i < corners.size(); ++i) {
        cv::circle(panel, corners[i], 4, colour, cv::FILLED);
        cv::putText(panel, std::to_string(i + 1), corners[i] + cv::Point{8, -8},
                    cv::FONT_HERSHEY_SIMPLEX, 0.6, colour, 2);
    }
}

void draw_spaces(cv::Mat& canvas, const std::vector<lpd::SpaceCorner>& corners, bool filled_in) {
    std::vector<cv::Point> front;
    std::vector<cv::Point> side;
    for (const lpd::SpaceCorner& corner : corners) {
        front.push_back(rift_point(corner.front.x_px, corner.front.y_px));
        side.push_back(rift_point(corner.side.x_px, corner.side.y_px));
    }
    draw_space(canvas({0, 0, 640, 480}), front, filled_in);
    draw_space(canvas({640, 0, 640, 480}), side, filled_in);
}

// The path in both halves, so you see beforehand where it goes.
void draw_path(cv::Mat& canvas, const std::vector<lpd::SpaceCorner>& path) {
    const cv::Scalar colour{120, 230, 120};
    for (std::size_t i = 1; i < path.size(); ++i) {
        const lpd::SpaceCorner& from = path[i - 1];
        const lpd::SpaceCorner& to = path[i];
        cv::line(canvas, rift_point(from.front.x_px, from.front.y_px),
                 rift_point(to.front.x_px, to.front.y_px), colour, 2, cv::LINE_AA);
        cv::line(canvas, rift_point(from.side.x_px, from.side.y_px) + cv::Point{640, 0},
                 rift_point(to.side.x_px, to.side.y_px) + cv::Point{640, 0}, colour, 2,
                 cv::LINE_AA);
    }
}

// One sensor's half of the window: its status, the marker, home and the offset.
void draw_rift_panel(cv::Mat& canvas, int left, const RiftView& view, std::string_view label,
                     const std::string& status, bool refused, double now_s) {
    const auto at = [left](double x_px, double y_px) {
        return rift_point(x_px, y_px) + cv::Point{left, 0};
    };
    cv::rectangle(canvas, {left, 0, 640, 480}, {80, 80, 80}, 1);
    cv::putText(canvas, std::format("{} ({}): {}", label, view.name, status), {left + 10, 25},
                cv::FONT_HERSHEY_SIMPLEX, 0.6, {220, 220, 220}, 1);
    const auto home = view.home.position();
    if (home)
        cv::drawMarker(canvas, at(home->x_px, home->y_px), {0, 140, 255}, cv::MARKER_TILTED_CROSS,
                       20, 2);
    if (!view.latest || view.latest->searching) return;
    // Green: the drone may steer on it. Red: the safety checks refused it. Yellow: found, still
    // checking it blinks. Grey: old.
    const auto& marker = view.marker;
    const bool fresh = now_s - view.received_s <= kRiftFresh_s;
    const cv::Scalar colour = refused  ? cv::Scalar{0, 0, 255}
                              : marker ? cv::Scalar{0, 220, 0}
                              : fresh  ? cv::Scalar{0, 220, 220}
                                       : cv::Scalar{120, 120, 120};
    const cv::Point spot = at(view.latest->x_px, view.latest->y_px);
    cv::circle(canvas, spot, 14, colour, 2);
    if (!marker || !home) return;
    cv::line(canvas, at(home->x_px, home->y_px), spot, {0, 140, 255}, 1);
    const auto offset = view.home.offset_of(*marker);
    cv::putText(canvas, std::format("x {:+.0f} px, y {:+.0f} px", offset->x_px, offset->y_px),
                {left + 10, 50}, cv::FONT_HERSHEY_SIMPLEX, 0.6, {0, 140, 255}, 1);
}

void write_rift_columns(std::ofstream& log, const std::optional<lpd::LedDetection>& marker,
                        const lpd::HomePoint& home) {
    std::optional<lpd::PixelOffset> offset;
    if (marker) offset = home.offset_of(*marker);
    if (marker)
        log << std::format("1,{:.1f},{:.1f},", marker->x_px, marker->y_px);
    else
        log << "0,,,";
    if (offset)
        log << std::format("{:.1f},{:.1f},", offset->x_px, offset->y_px);
    else
        log << ",,";
}

// The calibration in use, an empty cell for a scale there is not.
void write_scales(std::ofstream& log, const std::optional<lpd::Calibration>& calibration) {
    if (!calibration) {
        log << ",,,,";
        return;
    }
    log << std::format("{:.2f},{:.2f},", calibration->right.px_per_m, calibration->up.px_per_m);
    for (const auto& scale : {calibration->forward, calibration->side_up})
        log << (scale ? std::format("{:.2f},", scale->px_per_m) : std::string{","});
}

// "rift_flight_20261212-124204.csv", or "dryrun_...", in the folder it runs from.
std::string rift_log_name(bool dry_run) {
    const auto now = std::chrono::floor<std::chrono::seconds>(std::chrono::system_clock::now());
    return std::format("{}_{:%Y%m%d-%H%M%S}.csv", dry_run ? "dryrun" : "rift_flight",
                       std::chrono::zoned_time{std::chrono::current_zone(), now});
}

int run_rift(const Options& options) {
    std::optional<lpd::UdpReceiver> receiver;
    try {
        receiver.emplace(static_cast<std::uint16_t>(options.rift_port));
    } catch (const std::exception& error) {
        std::cerr << error.what() << "\n";
        return 1;
    }
    // Every session is logged, so there is always data to learn from (see lpd_flight_fit).
    const std::string log_path = options.log.empty() ? rift_log_name(options.dry_run) : options.log;
    std::ofstream log(log_path);
    if (!log) {
        std::cerr << "Could not open the log file " << log_path << ".\n";
        return 1;
    }
    std::cout << "Logging to " << log_path << ".\n";
    log << "time_s,front_usable,front_x_px,front_y_px,front_offset_x_px,front_offset_y_px,"
           "side_usable,side_x_px,side_y_px,side_offset_x_px,side_offset_y_px,stage,"
           "right_mps,up_mps,forward_mps,front_state,side_state,caution,"
           "right_px_per_m,up_px_per_m,forward_px_per_m,side_up_px_per_m,event,wall,"
           "path_s,red,green,blue,white\n";
    RiftView front{.name = options.rift_front};
    RiftView side{.name = options.rift_side};
    // With a side sensor the nudges include forward. Without one ("none", which no serial number
    // contains), only right and up: enough for the upright circle.
    const bool with_side = options.rift_side != "none";
    // --esp: off at the start, then only the path switches it on. While the remote steers, the
    // tablet can set it too.
    std::optional<lpd::UdpLedLink> light;
    std::optional<lpd::Rgbw> light_color;
    double light_again_s = 0.0;
    if (!options.esp.empty()) light.emplace(options.esp, kEspPort);
    std::optional<Flight> flight;
    bool facing_side = false;
    const auto face = [&](bool to_side) {
        facing_side = to_side;
        front = {.name = to_side ? options.rift_side : options.rift_front};
        side = {.name = to_side ? options.rift_front : options.rift_side};
        if (options.bridge.empty() && !options.dry_run) return;
        // shortcut: the space for N is not made from the one for C, mark it again for another room
        const std::string calibration =
            options.calibration.empty() ? "rift_calibration.txt" : options.calibration;
        const std::string box = options.box.empty() ? "flight_box.txt" : options.box;
        flight.emplace(options.bridge, with_side,
                       to_side ? "rift_calibration_side.txt" : calibration,
                       to_side ? "flight_box_side.txt" : box, kRiftFocal_px);
    };
    face(false);
    // rift_view listens one port higher, for the flight space.
    lpd::UdpSender live_view("127.0.0.1", static_cast<std::uint16_t>(options.rift_port + 1));
    std::cout << "Listening for rift_view on port " << options.rift_port
              << ". Start it with --send " << options.rift_port << ".\n";

    const auto run_start = Clock::now();
    double next_report_s = 1.0;
    int rounds = 0;
    cv::Mat canvas(570, 1280, CV_8UC3);
    cv::namedWindow(kRiftWindowName, cv::WINDOW_AUTOSIZE);
    cv::moveWindow(kRiftWindowName, 0, 0);  // lower, the messages can fall off the screen
    while (!g_stop_requested) {
        const double now_s = seconds_since(run_start);
        // Everything rift_view sent since the last round; the newest report per sensor counts.
        std::string live_view_keys;  // K and L also work in rift_view's window
        while (const auto message = receiver->receive()) {
            if (message->starts_with("key ")) live_view_keys += message->substr(4);
            const auto sighting = lpd::parse_rift_message(*message);
            if (!sighting) continue;
            for (RiftView* view : {&front, &side}) {
                if (sighting->serial.find(view->name) == std::string::npos) continue;
                view->latest = sighting;
                view->received_s = now_s;
            }
        }
        look_rift(front, now_s);
        look_rift(side, now_s);
        const auto& front_marker = front.marker;
        const auto& side_marker = side.marker;
        ++rounds;
        std::optional<lpd::PixelOffset> front_offset;
        std::optional<lpd::PixelOffset> side_offset;
        if (front_marker) front_offset = front.home.offset_of(*front_marker);
        if (side_marker) side_offset = side.home.offset_of(*side_marker);
        if (flight) flight->place_in_space(front_marker, side_marker, front.home, side.home);
        const lpd::HoldCommand command =
            flight ? flight->update(now_s, front_offset, side_offset) : lpd::HoldCommand{};
        const lpd::Rgbw color = flight ? flight->path_light() : lpd::kLedOff;
        const bool again = flight && flight->in_control() && now_s >= light_again_s;
        if (light && (color != light_color || again)) {
            // Repeated every round: UDP can lose one, and between messages the light lets its WiFi
            // sleep. Measured on 2026-12-13: an answer after 114 ms with a message every 0.2 s,
            // after 8 ms with one every 0.02 s.
            light->send(color);
            light_color = color;
            light_again_s = now_s + 0.02;
        }
        const char* stage = flight && flight->in_control() ? stage_name(flight->stage()) : "remote";
        const std::string label = flight ? flight->stage_label() : "remote";
        const char* front_refused = flight ? flight->refused_front() : nullptr;
        const char* side_refused = flight ? flight->refused_side() : nullptr;
        if (front_refused) ++front.refused_count;
        if (side_refused) ++side.refused_count;
        const std::string front_status = rift_status(front, now_s, front_refused);
        const std::string side_status = rift_status(side, now_s, side_refused);
        log << std::format("{:.3f},", now_s);
        write_rift_columns(log, front_marker, front.home);
        write_rift_columns(log, side_marker, side.home);
        // The texts have no commas, so each stays one column.
        log << std::format("{},{:.3f},{:.3f},{:.3f},{},{},{},", stage, command.right_mps,
                           command.up_mps, command.forward_mps, front_status, side_status,
                           flight ? flight->caution() : std::string{});
        write_scales(log, flight ? flight->calibration() : std::nullopt);
        log << (flight ? flight->take_events() + "," + flight->wall_text() : std::string{","})
            << ",";
        if (const auto path_s = flight ? flight->path_time_s() : std::nullopt)
            log << std::format("{:.2f}", *path_s);
        log << std::format(",{},{},{},{}\n", color.r, color.g, color.b, color.w);
        if (now_s >= next_report_s) {
            std::cout << "front: " << front_status << "   side: " << side_status << "   " << label;
            if (flight && !flight->caution().empty())
                std::cout << "   (" << flight->caution() << ")";
            std::cout << "\n";
            next_report_s += 1.0;
            log.flush();  // a crash loses a second at most
        }

        canvas.setTo(cv::Scalar{20, 20, 20});
        if (flight) draw_spaces(canvas, flight->corners(), flight->has_space());
        if (flight) draw_path(canvas, flight->path_seen());
        draw_rift_panel(canvas, 0, front, "front", front_status, front_refused, now_s);
        draw_rift_panel(canvas, 640, side, "side", side_status, side_refused, now_s);
        if (flight) {
            const std::string prompt = flight->corner_prompt();
            const std::string text =
                !prompt.empty()
                    ? (options.dry_run ? "DRY RUN. " : "") + prompt
                    : std::format("{}{}: right {:+.2f}, up {:+.2f}, forward {:+.2f} m/s   {}",
                                  options.dry_run ? "DRY RUN, " : "", label, command.right_mps,
                                  command.up_mps, command.forward_mps, flight->wall_text());
            cv::putText(canvas, text, {10, 505}, cv::FONT_HERSHEY_SIMPLEX, 0.65, {255, 255, 0}, 2);
            if (!flight->caution().empty())
                cv::putText(canvas, flight->caution(), {10, 532}, cv::FONT_HERSHEY_SIMPLEX, 0.6,
                            {0, 0, 255}, 2);
            // Green when calibrated, red when refused, for 15 s.
            if (const auto* notice = flight->notice(now_s))
                cv::putText(canvas, notice->text, {10, 560}, cv::FONT_HERSHEY_SIMPLEX, 0.6,
                            notice->good ? cv::Scalar{0, 220, 0} : cv::Scalar{0, 0, 255}, 2);
        }
        cv::imshow(kRiftWindowName, canvas);
        // Also paces the loop: about 50 rounds a second, close to the sensors' 46 frames.
        const int key = cv::waitKey(20);
        if (key == 27) break;
        if (cv::getWindowProperty(kRiftWindowName, cv::WND_PROP_VISIBLE) < 1) break;  // closed
        if ((key == 'h' || key == 'H') && flight)
            flight->set_home(now_s, front_marker, side_marker, front.home, side.home);
        if (key == ' ' && flight) {
            if (flight->in_control()) {
                flight->hand_back();
            } else {
                // No home yet: home is where the drone is now. The hold starts next round.
                if (!front.home.is_set() || (with_side && !side.home.is_set()))
                    flight->set_home(now_s, front_marker, side_marker, front.home, side.home);
                if (front.home.is_set() && (side.home.is_set() || !with_side))
                    flight->take_control(now_s, front.home, side.home);
            }
        }
        const bool n_key = key == 'n' || key == 'N';
        if ((key == 'c' || key == 'C' || (n_key && with_side)) && flight) {
            if (n_key != facing_side && flight->in_control()) {
                flight->tell(now_s, "wrong way round: Space first, then choose C or N", false);
            } else if (n_key != facing_side) {
                face(n_key);
                flight->tell(now_s, "nose to sensor " + front.name + ". Then H and Space", true);
            } else if (flight->in_control() && front_offset && (side_offset || !with_side))
                flight->start_calibration(now_s, front_offset, side_offset);
            else
                std::cout << "To calibrate: take control with Space, marker green in "
                          << (with_side ? "both sensors" : "the front sensor") << ".\n";
        }
        if ((key == 'v' || key == 'V') && flight)
            flight->start_circle(now_s, lpd::CirclePlane::kVertical, front.home, side.home);
        if ((key == 'o' || key == 'O') && flight)
            flight->start_circle(now_s, lpd::CirclePlane::kHorizontal, front.home, side.home);
        if ((key == 'x' || key == 'X') && flight) flight->stop_path();
        if ((key == 'r' || key == 'R') && flight) flight->go_on(now_s);
        if (key > 0) live_view_keys += static_cast<char>(key);
        for (const char pressed : live_view_keys) {
            if (!flight) break;
            if (pressed == 'k' || pressed == 'K')
                flight->mark_corner(now_s, front_marker, side_marker);
            if (pressed == 'l' || pressed == 'L') flight->remove_corner(now_s);
        }
        if (flight) send_space(live_view, *flight, front, side, now_s);
        if ((key == 'p' || key == 'P') && flight) {
            const std::string& path = facing_side ? options.path_side : options.path;
            if (path.empty())
                std::cout << "To fly a path: start with --path FILE (see paths/square.txt).\n";
            else
                flight->start_path(now_s, path, front.home, side.home, options.fill);
        }
    }
    std::cout << "rift_view had the marker in " << front.usable_count << " of " << rounds
              << " rounds (front), " << side.usable_count
              << " (side). Refused by the safety checks: front " << front.refused_count << ", side "
              << side.refused_count << " rounds\n";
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
        std::cerr
            << "Usage: lpd_tracker [--front NAME] [--side NAME] [--threshold 0-255] "
               "[--exposure VALUE]\n"
               "                   [--side-threshold 0-255] [--side-exposure VALUE] "
               "[--frames N] [--save FILE] [--log FILE]\n"
               "                   [--no-window] [--latency --esp IP] [--bridge IP --on-site] "
               "[--esp IP]\n"
               "       lpd_tracker --rift PORT [--rift-front SERIAL] [--rift-side SERIAL] "
               "[--log FILE]\n"
               "                   (--bridge IP --on-site | --dry-run)\n";
        return 2;
    }
    if (options->rift_port != 0) {
        std::signal(SIGINT, on_ctrl_c);
        return run_rift(*options);
    }
    const auto names = lpd::list_cameras();
    std::cout << "Cameras:";
    for (std::size_t i = 0; i < names.size(); ++i) std::cout << "  " << i << " " << names[i];
    std::cout << "\n";
    if (options->reset_cameras) {
        for (std::size_t i = 0; i < names.size(); ++i) {
            const auto reset = lpd::reset_camera_to_defaults(static_cast<int>(i));
            if (reset)
                std::cout << names[i] << ": " << *reset << " settings back to factory values\n";
            else
                std::cout << names[i] << ": could not be reached (in use by another program?)\n";
        }
        return 0;
    }
    const auto front_index = lpd::find_camera(names, options->front);
    if (!front_index) {
        std::cerr << "No single camera has \"" << options->front << "\" in its name.\n";
        return 1;
    }
    std::optional<int> side_index;
    if (!options->side.empty()) {
        side_index = lpd::find_camera(names, options->side);
        if (!side_index || *side_index == *front_index) {
            std::cerr << "No single other camera has \"" << options->side << "\" in its name.\n";
            return 1;
        }
    }

    std::signal(SIGINT, on_ctrl_c);
    if (!options->camera_settings.empty()) {
        const auto index = lpd::find_camera(names, options->camera_settings);
        if (!index) {
            std::cerr << "No single camera has \"" << options->camera_settings
                      << "\" in its name.\n";
            return 1;
        }
        return show_camera_settings(*index);
    }

    cv::VideoCapture camera;
    const auto front_exposure_before =
        open_camera(camera, *front_index, {options->width, options->height}, options->exposure,
                    *options, "Front");
    if (!front_exposure_before) {
        std::cerr << "Could not open the front camera.\n";
        return 1;
    }
    cv::VideoCapture side_camera;
    std::optional<double> side_exposure_before;
    if (side_index) {
        side_exposure_before =
            open_camera(side_camera, *side_index, {options->side_width, options->side_height},
                        options->side_exposure.value_or(options->exposure), *options, "Side");
        if (!side_exposure_before) {
            std::cerr << "Could not open the side camera.\n";
            restore_camera(camera, *front_exposure_before, *front_index);
            return 1;
        }
    }
    const int result = options->latency
                           ? run_latency(camera, *options)
                           : run_live(camera, side_index ? &side_camera : nullptr, *options);
    restore_camera(camera, *front_exposure_before, *front_index);
    if (side_exposure_before) restore_camera(side_camera, *side_exposure_before, *side_index);
    return result;
}
