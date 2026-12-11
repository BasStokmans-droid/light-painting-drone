#pragma once

#include <optional>
#include <string>

#include "lpd/axis_hold.hpp"
#include "lpd/calibration.hpp"
#include "lpd/circle_path.hpp"
#include "lpd/hold_command.hpp"
#include "lpd/home_point.hpp"
#include "lpd/jump_guard.hpp"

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

// Whether a sensor's marker could steer this frame, and if not, why.
enum class SensorTrust {
    kTrusted,          // seen and passed every check (or nothing is being checked now)
    kLost,             // not seen
    kJumped,           // farther from the last trusted position than the drone can move
    kOutsideFence,     // too far from home
    kHeightDisagrees,  // the two sensors see a different height
};
// A few words for the screen and the log, without commas.
const char* trust_text(SensorTrust trust);

struct HoldSessionParams {
    HoldParams hold;
    CalibrationParams calibration;
    CircleParams circle;
    JumpGuardParams guard;
    bool with_side = false;  // a side sensor is there to see forward and back
    // Safety: never steer on a marker this far from home, or when the two sensors disagree this
    // much on the height. Both mean a sensor is probably following the wrong spot.
    double fence_m = 0.8;
    // The sensors disagree a little more the farther the drone is from home sideways or forward:
    // it is then closer to one sensor than at home, so that sensor sees its height bigger. In the
    // circles of 2026-12-03 that was up to 15 cm at 65 cm from home.
    double height_disagreement_m = 0.10;
    double height_disagreement_per_m = 0.25;  // added per metre from home, sideways or forward
    // During a circle, a sensor may lose the marker this long before the circle pauses; meanwhile
    // its directions fly the circle's own speed. Short losses (a missed blink, a lost picture)
    // were what stopped most circles in simulation.
    double coast_s = 1.0;
    // Lost longer than coast_s: the circle pauses, the drone stays where it is, and the circle
    // goes on when the marker is back. Lost longer than this as well: the circle stops.
    double pause_s = 5.0;
    // A circle only starts this close to home, with the sensors it needs trusted: it is a circle
    // through home, and a drone left hovering elsewhere would fly it in the wrong place.
    double start_radius_m = 0.10;
};

// Decides the drone's speeds for each frame. It never talks to the drone itself, so every step
// can be tested without one.
class HoldSession {
  public:
    explicit HoldSession(const HoldSessionParams& params = {});

    // A calibration from an earlier flight (from a file), so holding can start straight away.
    void set_calibration(const Calibration& calibration) { calibration_ = calibration; }
    const std::optional<Calibration>& calibration() const { return calibration_; }

    // The code takes control: holds home if calibrated, otherwise hovers. The jump checks start
    // fresh from wherever the drone is now: the remote may have flown it anywhere.
    void take_control();

    // Starts the calibration flight. Returns false if a sensor it needs can't see the marker.
    // When it ends, the drone holds home with the new calibration, or with the old one if it
    // failed (calibrator().failure() says why), or hovers if there is none.
    bool start_calibration(double now_s, const std::optional<PixelOffset>& front,
                           const std::optional<PixelOffset>& side);
    const Calibrator& calibrator() const { return calibrator_; }

    // Starts one circle around home, only while holding within start_radius_m of home, with the
    // sensors it needs trusted in the last frame. A flat circle needs the forward scale
    // from the side sensor. Returns whether it started. If a sensor it needs can't be trusted,
    // the circle stops and the drone holds home; it also holds again when the lap is done.
    // circle_end() says how the last circle ended.
    bool start_circle(double now_s, CirclePlane plane);
    void stop_circle() { end_circle("circle stopped with X"); }
    const std::string& circle_end() const { return circle_end_; }

    // The speeds to send now, from the marker's offset from home in the front sensor and, if
    // there is one, the side sensor. Empty means not in view. Each direction only steers on its
    // own sensor, so losing the side view only stops forward and back.
    HoldCommand update(double now_s, const std::optional<PixelOffset>& front,
                       const std::optional<PixelOffset>& side = std::nullopt);

    HoldStage stage() const { return stage_; }
    // Why this frame did not steer on a sensor it could see (the safety checks), or empty.
    const std::string& caution() const { return caution_; }
    // Each sensor's verdict this frame.
    SensorTrust front_trust() const { return front_trust_; }
    SensorTrust side_trust() const { return side_trust_; }

  private:
    struct Trusted {
        std::optional<PixelOffset> front;
        std::optional<PixelOffset> side;
    };
    Trusted trust(double now_s, const std::optional<PixelOffset>& front,
                  const std::optional<PixelOffset>& side);
    // This frame's markers, all trusted for now, and each sensor's verdict reset to match.
    Trusted see(const std::optional<PixelOffset>& front, const std::optional<PixelOffset>& side);
    // Refuses a marker: gone from this frame, with the reason.
    void refuse(std::optional<PixelOffset>& offset, SensorTrust& verdict, SensorTrust why,
                std::string text);
    Trusted check_jumps(double now_s, Trusted seen);
    // The positions the next frame's jump checks compare with.
    void remember(double now_s, const Trusted& seen);
    HoldStage resting_stage() const {
        return calibration_ ? HoldStage::kHolding : HoldStage::kHovering;
    }
    HoldCommand hold(const Trusted& seen) const;
    HoldCommand circle(double now_s, const Trusted& seen);
    void end_circle(std::string reason);
    bool near_home(bool with_forward) const;

    HoldSessionParams params_;
    HoldStage stage_ = HoldStage::kHovering;
    std::optional<Calibration> calibration_;
    Calibrator calibrator_;
    double circle_start_s_ = 0.0;
    double circle_last_s_ = 0.0;  // the last update during a circle
    double front_seen_s_ = 0.0;   // when each sensor was last trusted, during a circle
    double side_seen_s_ = 0.0;
    CirclePlane plane_ = CirclePlane::kVertical;
    std::string circle_end_;
    Trusted last_trusted_;  // the last frame's trusted positions, while holding or circling
    std::string caution_;
    JumpGuard front_guard_;
    JumpGuard side_guard_;
    SensorTrust front_trust_ = SensorTrust::kTrusted;
    SensorTrust side_trust_ = SensorTrust::kTrusted;
};

}  // namespace lpd
