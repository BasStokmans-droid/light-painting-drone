#pragma once
// The flight box as it is recorded and saved: where its edges are in each sensor's picture, in
// pixels. Not in metres from home, because home and the scales can change between recording and
// flying: the walls stay where they are in the pictures, as long as the sensors don't move.

#include <optional>
#include <string>

#include "lpd/calibration.hpp"
#include "lpd/flight_box.hpp"
#include "lpd/home_point.hpp"
#include "lpd/jump_guard.hpp"

namespace lpd {

struct PixelRange {
    double min_px = 0.0;
    double max_px = 0.0;
};

struct RecordedBox {
    std::optional<PixelRange> front_x;  // left and right
    std::optional<PixelRange> front_y;  // up and down
    std::optional<PixelRange> side_x;   // back and forward; empty without a side sensor
};

// Grows a box around the marker while the drone is carried along its edges.
class BoxRecorder {
  public:
    // The marker in each sensor's picture this round, if seen. Each sensor counts on its own. A
    // marker that jumps farther than a hand can carry the drone is skipped: probably a reflection.
    void add(double now_s, const std::optional<LedDetection>& front,
             const std::optional<LedDetection>& side);
    const RecordedBox& box() const { return box_; }

  private:
    // Walking pace close to a sensor, and a marker found again after being hidden for a moment.
    static constexpr JumpGuardParams kCarried{
        .max_jump_px = 40.0, .drift_px_s = 600.0, .max_allowed_px = 400.0};
    JumpGuard front_guard_{kCarried};
    JumpGuard side_guard_{kCarried};
    RecordedBox box_;
};

// The box in metres from home. A direction without edges, or whose sensor has no home yet, has no
// limit: the code can't steer in it either.
FlightBox box_from_home(const RecordedBox& box, const Calibration& calibration,
                        const HomePoint& front_home, const HomePoint& side_home);

// Saved as text, one range per line: "front_x_px 100 900".
std::string recorded_box_to_text(const RecordedBox& box);
// Nothing without both front ranges, or if a range is upside down.
std::optional<RecordedBox> recorded_box_from_text(const std::string& text);

}  // namespace lpd
