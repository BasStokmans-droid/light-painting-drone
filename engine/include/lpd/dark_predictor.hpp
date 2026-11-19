#pragma once

#include <deque>
#include <optional>

#include "lpd/home_point.hpp"

namespace lpd {

// A speed in the picture, in pixels per second.
struct PixelVelocity {
    double x_px_s = 0.0;
    double y_px_s = 0.0;
};

// How the drone is assumed to react to a speed command, as the camera sees it. Rough values from
// the simulator, until a flight measures them.
struct DarkPredictorParams {
    double delay_s = 0.29;          // command to drone (0.15 s) plus camera (0.14 s)
    double response_time_s = 0.30;  // the drone's speed follows a command with this lag
    double smoothing_s = 0.30;      // how slowly the camera's speed measurement is trusted
};

// Guesses where the LED is while the camera can't see it, for example when the light is off
// between two strokes. Its speed follows the commands we send, the way the simulated drone does,
// and while the LED is visible the camera keeps correcting that speed. In the dark, the guess
// moves on at that speed.
class DarkPredictor {
  public:
    explicit DarkPredictor(const DarkPredictorParams& params = {}) : params_(params) {}

    // Every frame: what the camera saw (empty when nothing), and the speeds sent this frame,
    // already turned into pixels per second.
    void update(double now_s, const std::optional<PixelOffset>& seen, const PixelVelocity& command);

    // Where the LED is: what the camera saw this frame, or the guess while it saw nothing.
    std::optional<PixelOffset> position() const { return position_; }
    bool guessing() const { return guessing_; }

  private:
    struct SentCommand {
        double time_s = 0.0;
        PixelVelocity command;
    };
    PixelVelocity arrived_command(double now_s) const;

    DarkPredictorParams params_;
    std::deque<SentCommand> sent_;
    std::optional<double> last_time_s_;
    std::optional<PixelOffset> position_;
    PixelVelocity velocity_;
    bool guessing_ = false;
};

}  // namespace lpd
