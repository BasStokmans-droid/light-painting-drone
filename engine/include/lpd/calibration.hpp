#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "lpd/axis_hold.hpp"
#include "lpd/hold_command.hpp"
#include "lpd/home_point.hpp"

namespace lpd {

// What a calibration learned: how the sensors see the drone move, in pixels per metre.
struct Calibration {
    AxisScale right;                   // front sensor, x
    AxisScale up;                      // front sensor, y
    std::optional<AxisScale> forward;  // side sensor, x
    std::optional<AxisScale> side_up;  // side sensor, y: a second opinion on the height
};

// As text for a file, one "name value" per line, and back. Nothing if the text is not a
// complete calibration.
std::string calibration_to_text(const Calibration& calibration);
std::optional<Calibration> calibration_from_text(std::string_view text);

struct CalibrationParams {
    double speed_mps = 0.15;
    double move_s = 2.0;      // 0.15 m/s for 2 s: about 30 cm
    double settle_s = 2.0;    // so the drone has stopped before we measure
    double wait_s = 2.0;      // after settling, how long to wait for a lost marker to come back
    int rounds = 2;           // each direction there and back, this many times
    double max_spread = 0.3;  // every measurement within 30% of their average
    NudgeCheck check;
};

// The calibration flight: right and back, up and back, and with a side sensor forward and back,
// each `rounds` times, stopping after every move to measure how far the marker moved in each
// sensor. Going there and back keeps the drone near home and cancels most of the drift.
// It never talks to the drone itself: update() returns the speeds to send.
class Calibrator {
  public:
    Calibrator(const CalibrationParams& params, bool with_side);

    // Starts from the marker's offsets now. Returns false if a sensor it needs can't see it.
    bool start(double now_s, const std::optional<PixelOffset>& front,
               const std::optional<PixelOffset>& side);
    HoldCommand update(double now_s, const std::optional<PixelOffset>& front,
                       const std::optional<PixelOffset>& side);

    bool running() const { return running_; }
    // After it stops: the calibration, or nothing and failure() says why.
    const std::optional<Calibration>& result() const { return result_; }
    const std::string& failure() const { return failure_; }
    // What it is doing now, for the screen: "up, move 3 of 4, settling".
    std::string step() const;

  private:
    enum class Axis { kRight, kUp, kForward };
    struct Move {
        Axis axis;
        double sign;  // +1 right, up or forward; -1 back
    };

    void begin_move(double now_s, const PixelOffset& front, const std::optional<PixelOffset>& side);
    bool measure(const PixelOffset& front, const std::optional<PixelOffset>& side);
    void finish();
    void fail(std::string why);

    CalibrationParams params_;
    bool with_side_;
    std::vector<Move> moves_;
    std::size_t index_ = 0;
    bool running_ = false;
    bool moving_ = false;
    double phase_start_s_ = 0.0;
    PixelOffset front_before_;
    std::optional<PixelOffset> side_before_;
    std::vector<double> right_px_per_m_;
    std::vector<double> up_px_per_m_;
    std::vector<double> forward_px_per_m_;
    std::vector<double> side_up_px_per_m_;
    std::optional<Calibration> result_;
    std::string failure_;
};

}  // namespace lpd
