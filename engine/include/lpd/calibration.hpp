#pragma once

#include <array>
#include <cstddef>
#include <deque>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "lpd/axis_hold.hpp"
#include "lpd/hold_command.hpp"
#include "lpd/home_point.hpp"
#include "lpd/vec3.hpp"

namespace lpd {

// What a calibration learned: how the sensors see the drone move, in pixels per metre.
// What a move shows in the pictures of the other directions, in pixels per metre, because a sensor
// is never exactly level or straight in front. Without correcting for it, a line meant to be level
// comes out sloping. All zero: not measured.
struct Leaks {
    double forward_in_right = 0.0;  // front sensor, x
    double up_in_right = 0.0;
    double right_in_up = 0.0;  // front sensor, y
    double forward_in_up = 0.0;
    double right_in_forward = 0.0;  // side sensor, x
    double up_in_forward = 0.0;
};

struct Calibration {
    AxisScale right;                   // front sensor, x
    AxisScale up;                      // front sensor, y
    std::optional<AxisScale> forward;  // side sensor, x
    std::optional<AxisScale> side_up;  // side sensor, y: a second opinion on the height
    Leaks leaks;
};

// How much farther from its sensor a place is than home: at 1.2 everything looks 1.2 times smaller
// than at home. The front sensor stands in front of the drone, the side sensor on its left.
// focal_px is how much the lens magnifies; with 0 distance makes no difference.
double front_farther(const Calibration& calibration, double focal_px, double forward_m);
double side_farther(const Calibration& calibration, double focal_px, double right_m);

// What a calibration flight at this place (metres from home) would have measured.
Calibration calibration_at(const Calibration& calibration, double focal_px, const Vec3& place_m);

// As text for a file, one "name value" per line, and back. Nothing if the text is not a
// complete calibration.
std::string calibration_to_text(const Calibration& calibration);
std::optional<Calibration> calibration_from_text(std::string_view text);

struct CalibrationParams {
    double speed_mps = 0.15;
    double move_s = 2.0;        // 0.15 m/s for 2 s: about 30 cm
    double settle_s = 2.0;      // so the drone has stopped before we measure
    double wait_s = 2.0;        // after settling, how long to wait for a lost marker to come back
    double home_m = 0.05;       // back home: this close in the direction just measured...
    double home_still_s = 1.0;  // ...for this long
    double return_timeout_s = 10.0;  // not back home by then: something is wrong, stop
    double max_spread = 0.3;         // the two moves of a direction within 30% of their average
    NudgeCheck check;
    HoldParams hold;  // for flying back home and holding the directions already measured
};

// The calibration flight, always from home: right, back home, left, back home; up, back home,
// down, back home; and with a side sensor forward, back home, backward, back home. After every
// move it stops and measures how far the marker moved in each sensor. The first move of a
// direction gives a first estimate, enough to fly back home; the two moves of a direction must
// agree, and their average cancels a steady drift. Directions already measured are held at home
// the whole time, so the drone can't wander off in them.
// It never talks to the drone itself: update() returns the speeds to send.
class Calibrator {
  public:
    Calibrator(const CalibrationParams& params, bool with_side);

    // Starts at home. Returns false if a sensor it needs can't see the marker.
    // `before`: the calibration so far, if any. It holds the directions that are not measured yet,
    // so the drone doesn't drift to a wall meanwhile.
    bool start(double now_s, const std::optional<PixelOffset>& front,
               const std::optional<PixelOffset>& side,
               const std::optional<Calibration>& before = std::nullopt);
    HoldCommand update(double now_s, const std::optional<PixelOffset>& front,
                       const std::optional<PixelOffset>& side);

    bool running() const { return running_; }
    // Flying one of the measured moves, not settling or going back home.
    bool moving() const { return running_ && phase_ == Phase::kMoving; }
    // Stops it without a result, for this reason.
    void refuse(std::string why) { fail(std::move(why)); }
    // After it stops: the calibration, or nothing and failure() says why.
    const std::optional<Calibration>& result() const { return result_; }
    const std::string& failure() const { return failure_; }
    // What it is doing now, for the screen: "left: back to home".
    std::string step() const;

  private:
    enum class Axis { kRight, kUp, kForward };
    enum class Phase { kMoving, kSettling, kReturning };
    struct Move {
        Axis axis;
        double sign;  // +1 right, up or forward; -1 left, down or backward
    };

    HoldCommand next_command(double now_s, const std::optional<PixelOffset>& front,
                             const std::optional<PixelOffset>& side);
    void begin_move(double now_s, const PixelOffset& front, const std::optional<PixelOffset>& side);
    bool measure(const PixelOffset& front, const std::optional<PixelOffset>& side);
    // Steers back to home in every direction measured so far (and this one, from its first
    // estimate), except `free_axis`, which is being moved or measured. Zero where the marker is
    // not in view.
    HoldCommand hold_known(const std::optional<PixelOffset>& front,
                           const std::optional<PixelOffset>& side,
                           std::optional<Axis> free_axis) const;
    std::optional<double> metres_from_home(Axis axis, const std::optional<PixelOffset>& front,
                                           const std::optional<PixelOffset>& side) const;
    void finish();
    // Both pictures against where the commands took the drone, over the whole flight.
    Leaks measure_leaks() const;
    void fail(std::string why);

    CalibrationParams params_;
    bool with_side_;
    std::vector<Move> moves_;
    std::size_t index_ = 0;
    bool running_ = false;
    Phase phase_ = Phase::kMoving;
    double phase_start_s_ = 0.0;
    std::optional<double> home_since_s_;  // returning: close to home since then
    PixelOffset front_before_;
    std::optional<PixelOffset> side_before_;
    // Per direction: its measurements so far, and its scale once known (first estimate after one
    // move, the average after two).
    std::vector<double> samples_[3];
    std::optional<double> scale_[3];
    std::optional<Calibration> before_;
    std::vector<double> side_up_samples_;
    // Every round with both markers in view: where the commands so far should have taken the
    // drone, and what the pictures showed.
    struct Round {
        double time_s;
        std::array<double, 3> flown_m;  // right, up, forward
        std::array<double, 3> seen_px;  // front x, front y, side x
    };
    std::vector<Round> rounds_;
    std::deque<std::pair<double, HoldCommand>> sent_;  // not yet carried out
    std::array<double, 3> speed_mps_{};
    std::array<double, 3> flown_m_{};
    double last_s_ = 0.0;
    std::optional<Calibration> result_;
    std::string failure_;
};

}  // namespace lpd
