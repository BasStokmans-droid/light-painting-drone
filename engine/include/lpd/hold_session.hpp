#pragma once

#include <optional>
#include <string>

#include "lpd/axis_hold.hpp"
#include "lpd/calibration.hpp"
#include "lpd/circle_path.hpp"
#include "lpd/hold_command.hpp"
#include "lpd/home_point.hpp"

namespace lpd {

// What the code does with the drone once it has control. Holding home is what it does whenever
// it is not doing something else; it can only hold once it knows how the sensors see the drone
// move (a calibration), so without one it hovers.
enum class HoldStage {
    kHovering,     // no calibration yet: zero speed
    kHolding,      // steering back to home
    kCalibrating,  // the calibration flight (C)
    kCircling,     // one circle around home, then holding again
};

struct HoldSessionParams {
    HoldParams hold;
    CalibrationParams calibration;
    CircleParams circle;
    bool with_side = false;  // a side sensor is there to see forward and back
    // Safety: never steer on a marker this far from home, or when the two sensors disagree this
    // much on the height. Both mean a sensor is probably following the wrong spot.
    double fence_m = 0.8;
    double height_disagreement_m = 0.15;
};

// Decides the drone's speeds for each frame. It never talks to the drone itself, so every step
// can be tested without one.
class HoldSession {
  public:
    explicit HoldSession(const HoldSessionParams& params = {});

    // A calibration from an earlier flight (from a file), so holding can start straight away.
    void set_calibration(const Calibration& calibration) { calibration_ = calibration; }
    const std::optional<Calibration>& calibration() const { return calibration_; }

    // The code takes control: holds home if calibrated, otherwise hovers.
    void take_control();

    // Starts the calibration flight. Returns false if a sensor it needs can't see the marker.
    // When it ends, the drone holds home with the new calibration, or with the old one if it
    // failed (calibrator().failure() says why), or hovers if there is none.
    bool start_calibration(double now_s, const std::optional<PixelOffset>& front,
                           const std::optional<PixelOffset>& side);
    const Calibrator& calibrator() const { return calibrator_; }

    // Starts one circle around home, only while holding. A flat circle needs the forward scale
    // from the side sensor. Returns whether it started. If a sensor it needs can't be trusted,
    // the circle stops and the drone holds home; it also holds again when the lap is done.
    bool start_circle(double now_s, CirclePlane plane);
    void stop_circle();

    // The speeds to send now, from the marker's offset from home in the front sensor and, if
    // there is one, the side sensor. Empty means not in view. Each direction only steers on its
    // own sensor, so losing the side view only stops forward and back.
    HoldCommand update(double now_s, const std::optional<PixelOffset>& front,
                       const std::optional<PixelOffset>& side = std::nullopt);

    HoldStage stage() const { return stage_; }
    // Why this frame did not steer on a sensor it could see (the safety checks), or empty.
    const std::string& caution() const { return caution_; }

  private:
    struct Trusted {
        std::optional<PixelOffset> front;
        std::optional<PixelOffset> side;
    };
    Trusted trust(const std::optional<PixelOffset>& front, const std::optional<PixelOffset>& side);
    HoldStage resting_stage() const {
        return calibration_ ? HoldStage::kHolding : HoldStage::kHovering;
    }
    HoldCommand hold(const Trusted& seen) const;
    HoldCommand circle(double now_s, const Trusted& seen);

    HoldSessionParams params_;
    HoldStage stage_ = HoldStage::kHovering;
    std::optional<Calibration> calibration_;
    Calibrator calibrator_;
    double circle_start_s_ = 0.0;
    CirclePlane plane_ = CirclePlane::kVertical;
    std::string caution_;
};

}  // namespace lpd
