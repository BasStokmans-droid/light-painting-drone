#pragma once

#include <optional>
#include <string>
#include <vector>

#include "lpd/axis_hold.hpp"
#include "lpd/calibration.hpp"
#include "lpd/circle_path.hpp"
#include "lpd/flight_box.hpp"
#include "lpd/flight_space.hpp"
#include "lpd/hold_command.hpp"
#include "lpd/home_point.hpp"
#include "lpd/jump_guard.hpp"
#include "lpd/show.hpp"

namespace lpd {

// What the code does with the drone once it has control. Holding home is what it does whenever
// it is not doing something else; it can only hold once it knows how the sensors see the drone
// move (a calibration), so without one it hovers.
enum class HoldStage {
    kHovering,     // no calibration yet: zero speed
    kHolding,      // steering back to home
    kCalibrating,  // the calibration flight (C)
    kFollowing,    // flying a path (or a circle) from home, then holding again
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
    // A drone that keeps drifting the same way gets a steady push against it, learned from how far
    // it stays off: this many m/s extra, every second, per metre off. 0: don't learn. On
    // 2026-12-13 it drifted 5 cm/s to the left, and the calibration was refused for it.
    double learn_per_s2 = 0.08;
    double push_max_mps = 0.10;
    double learn_within_m = 0.15;  // farther off it is on its way, not drifting
    CalibrationParams calibration;
    CircleParams circle;
    JumpGuardParams guard;
    bool with_side = false;  // a side sensor is there to see forward and back
    // How much the sensors' lens magnifies, to correct for how near the drone is. 0: don't.
    double focal_px = 0.0;
    // Safety: never steer on a marker this far from home, or when the two sensors disagree this
    // much on the height. Both mean a sensor is probably following the wrong spot.
    double fence_m = 0.8;
    // The sensors disagree a little more the farther the drone is from home sideways or forward:
    // it is then closer to one sensor than at home, so that sensor sees its height bigger. In the
    // circles of 2026-12-03 that was up to 15 cm at 65 cm from home.
    double height_disagreement_m = 0.10;
    double height_disagreement_per_m = 0.25;  // added per metre from home, sideways or forward
    // On a path (a circle is one), a sensor may lose the marker this long before the path
    // pauses; meanwhile its directions fly the path's own speed. Short losses (a missed blink, a
    // lost picture) were what stopped most circles in simulation.
    double coast_s = 1.0;
    // Lost longer than coast_s: the path pauses, the drone stays where it is, and the path goes
    // on when the marker is back. Lost longer than this as well: the path stops.
    double pause_s = 5.0;
    // A path only starts this close to home, with the sensors it needs trusted, and must start
    // at home itself: a drone left hovering elsewhere would fly it in the wrong place.
    double start_radius_m = 0.10;
    // With a flight box: never steer closer to its edges than this, and only start a path that
    // stays this far inside. The corners are marked by flying the drone into them, so the real wall
    // is at least half a drone farther away.
    double box_margin_m = 0.10;
    // The light goes ahead of the path, for one round of the tracker and the way to the light. The
    // drone itself is on time, as the path waits for it: on 2026-12-13 it was
    // 0.2 cm behind on average, and a light 0.4 s later than the path missed the first 5 cm of
    // every line.
    double light_ahead_s = 0.03;
    // The path waits for the drone: up to the first distance from the path's point it runs at full
    // speed, then slower, and from the second on it almost stands still until the drone is back.
    double on_path_m = 0.02;
    double wait_path_m = 0.08;
    // The same while the light draws. Wider, because waiting makes the line shake: on 2026-12-14 a
    // word ran between 22% and 98% of its speed. With the drift of three real flights calculated
    // again, this halved the shaking (not flown yet).
    double lit_on_path_m = 0.06;
    double lit_wait_path_m = 0.20;
    // Closer to a wall than that, the drone is pushed back in: this many m/s per metre too close,
    // up to the maximum. Gentle, because the drone reacts about half a second late.
    double push_back_per_s = 0.6;
    double push_back_max_mps = 0.15;
    // Seen farther outside the walls than this, it is not the drone.
    double beyond_walls_m = 0.5;
    // A path asking for more speed than this is refused: holding steers at up to 0.2 m/s, and
    // the drone needs some of that to correct. The circle peaks at about 0.09 m/s.
    double path_max_mps = 0.15;
};

// Decides the drone's speeds for each frame. It never talks to the drone itself, so every step
// can be tested without one.
class HoldSession {
  public:
    explicit HoldSession(const HoldSessionParams& params = {});

    // A calibration from an earlier flight (from a file), so holding can start straight away.
    void set_calibration(const Calibration& calibration) { calibration_ = calibration; }
    const std::optional<Calibration>& calibration() const { return calibration_; }

    // The space the drone may use (see flight_box.hpp). Without one, only the fence applies.
    void set_box(const FlightBox& box) { box_ = box; }
    void clear_box() { box_.reset(); }
    // Where the drone is, in metres from home, if both sensors together can tell (see
    // flight_space.hpp). Every round, before update. Without it, the box is checked with each
    // sensor's own offset from home, which is less exact away from home.
    void set_place(const std::optional<BoxPoint>& place) { place_ = place; }
    const std::optional<FlightBox>& box() const { return box_; }

    // The code takes control: holds home if calibrated, otherwise hovers. The jump checks start
    // fresh from wherever the drone is now: the remote may have flown it anywhere.
    void take_control();
    // Home was moved: every offset from it changes at once, which is not the marker jumping. With
    // how far it moved in both pictures, the calibration follows it there: nearer to a sensor the
    // same move is more pixels.
    void home_moved(const PixelOffset& front = {}, const PixelOffset& side = {});
    // The calibration as it would be this far from home.
    std::optional<Calibration> calibration_from_home(const PixelOffset& front,
                                                     const PixelOffset& side) const;
    // The same corners of the flight space, seen from this home, now knowing where they are.
    std::vector<SpaceCorner> with_places(std::vector<SpaceCorner> corners,
                                         const HomePoint& front_home,
                                         const HomePoint& side_home) const;

    // Starts the calibration flight. Returns false if a sensor it needs can't see the marker.
    // When it ends, the drone holds home with the new calibration, or with the old one if it
    // failed (calibrator().failure() says why), or hovers if there is none.
    bool start_calibration(double now_s, const std::optional<PixelOffset>& front,
                           const std::optional<PixelOffset>& side);
    const Calibrator& calibrator() const { return calibrator_; }

    // Flies a path: a list of timed points in metres from home (x right, y forward, z up),
    // straight between them, starting at home. Only while holding within start_radius_m of
    // home, with the sensors it needs trusted in the last frame (the side sensor too if the path
    // moves forward or back), no faster than path_max_mps, and inside the flight box if there is
    // one. Returns whether it started; if not, path_end() says why. When a sensor it needs is
    // lost for long the path stops; either way the drone holds home again afterwards.
    // path_end() says how the last path ended. name is used in those texts ("circle").
    bool start_path(double now_s, const Show& path, std::string name = "path");
    // One circle around home (see circle_path.hpp) as a path. A flat one needs the side sensor.
    bool start_circle(double now_s, CirclePlane plane);
    void stop_path() { end_path(path_name_ + " stopped with X"); }
    const std::string& path_end() const { return path_end_; }
    // How far into the circle or path it is, or was when it stopped.
    double path_time_s() const { return path_time_s_; }
    // The light the path asks for now. Off when no path is flown, or while it waits for a lost
    // marker.
    Rgbw path_light() const { return stage_ == HoldStage::kFollowing ? path_light_ : kLedOff; }

    // The speeds to send now, from the marker's offset from home in the front sensor and, if
    // there is one, the side sensor. Empty means not in view. Each direction only steers on its
    // own sensor, so losing the side view only stops forward and back.
    HoldCommand update(double now_s, const std::optional<PixelOffset>& front,
                       const std::optional<PixelOffset>& side = std::nullopt);

    HoldStage stage() const { return stage_; }
    // The steady push against the drift, in m/s: x right, y forward, z up.
    const Vec3& drift_push() const { return drift_push_; }
    // Why this frame did not steer on a sensor it could see (the safety checks), or empty.
    const std::string& caution() const { return caution_; }
    // Each sensor's verdict this frame.
    SensorTrust front_trust() const { return front_trust_; }
    SensorTrust side_trust() const { return side_trust_; }

  private:
    struct Trusted {
        std::optional<PixelOffset> front;
        std::optional<PixelOffset> side;
        std::optional<double> up_m;  // the height: from the front sensor, without it from the side
    };
    // Takes out what the other directions leak into each picture, so every offset shows only its
    // own direction.
    Trusted straighten(Trusted seen);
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
    // Where the drone is, in metres from home: x right, y forward, z up. A lost sensor's
    // directions stay as they were.
    Vec3 place(const Trusted& seen, const Vec3& was_m) const;
    HoldCommand hold(double now_s, const Trusted& seen);
    HoldCommand follow(double now_s, const Trusted& seen);
    // Learns the push against the drift from how far the drone is from where it should be.
    // Moving along a path it is always a bit behind: only what is beside the line counts.
    void learn_drift(double now_s, const Trusted& seen, const Vec3& target_m,
                     const Vec3& speed_mps);
    HoldCommand against_drift(HoldCommand command) const;
    void end_path(std::string reason);
    // How fast the path may run with the drone where it is: 1 as planned, less when it is behind.
    double path_pace(const ShowSample& point, const Trusted& seen) const;
    // Why this path can't start now, or empty.
    std::string path_refusal(const Show& path, bool needs_side) const;
    // Both sensors together put the drone in the flight space, or just outside it.
    bool placed() const;
    // No speed that would take the drone closer than box_margin_m to a wall, and a push back in
    // when it is closer.
    HoldCommand keep_in_box(HoldCommand command, const Trusted& seen) const;

    HoldSessionParams params_;
    HoldStage stage_ = HoldStage::kHovering;
    std::optional<Calibration> calibration_;
    std::optional<FlightBox> box_;
    std::optional<BoxPoint> place_;
    Rgbw path_light_;
    Vec3 drift_push_;
    double learned_s_ = 0.0;  // when it last learned
    Vec3 last_place_m_;       // x right, y forward, z up: for the directions of a lost sensor
    Calibrator calibrator_;
    double path_start_s_ = 0.0;
    double path_time_s_ = 0.0;
    double path_last_s_ = 0.0;   // the last update during a path
    double front_seen_s_ = 0.0;  // when each sensor was last trusted, during a path
    double side_seen_s_ = 0.0;
    Show path_;
    std::string path_name_ = "path";
    bool path_needs_side_ = false;
    std::string path_end_;
    Trusted last_trusted_;  // the last frame's trusted positions, while holding or on a path
    std::string caution_;
    JumpGuard front_guard_;
    JumpGuard side_guard_;
    SensorTrust front_trust_ = SensorTrust::kTrusted;
    SensorTrust side_trust_ = SensorTrust::kTrusted;
};

}  // namespace lpd
