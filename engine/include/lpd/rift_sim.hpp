#pragma once
// The drone and the two Rift sensors in one simulated room, to try the flight code (HoldSession)
// before a real flight. Fitted to the flight of 2026-12-03:
// - The drone: speed commands arrive after about 0.2 s, it reaches the new speed in about
//   0.35 s, and gusts push it around by about 2 cm/s (fitted from the commands and what the
//   sensors saw).
// - The sensors: at home they see the scales calibrated in that flight (pixels per metre). They
//   are pinhole cameras at a distance, so away from home those scales change, as on the real
//   sensors: the side sensor, above the drone, sees it lower when it flies left (toward it).
//   Their distances are estimated from that effect; measure them for better numbers.
// - Every report has a little noise, and now and then a sensor loses the marker for a while.
// Axes, from the drone's home: x right, y forward, z up, in metres.

#include <optional>
#include <random>

#include "lpd/flight_space.hpp"
#include "lpd/hold_command.hpp"
#include "lpd/home_point.hpp"
#include "lpd/sim_camera.hpp"
#include "lpd/sim_drone.hpp"

namespace lpd {

struct RiftSimParams {
    SimDroneParams drone{.command_delay_s = 0.2,
                         .response_time_s = 0.35,
                         .drift_mps = {},
                         .gust_mps = {0.018, 0.018, 0.009}};
    double step_s = 0.02;            // the tracker's rounds: 50 a second
    Vec3 start_m{0.05, 0.0, -0.02};  // where the drone is when the code takes over
    // The front sensor, in front of the drone, looking at it; the side sensor on its left.
    double front_distance_m = 2.0;
    double front_height_m = 0.0;  // above the drone's home
    double side_distance_m = 2.5;
    double side_height_m = 0.47;
    // Pixels per metre at home, from the calibration of 2026-12-03 (sizes only; the signs follow
    // from where the sensors are).
    double front_right_px_per_m = 270.5;
    double front_up_px_per_m = 318.2;
    double side_forward_px_per_m = 289.3;
    double side_up_px_per_m = 266.8;
    // These sensors instead of the ones above: a copy of a real room (see real_room.hpp).
    std::optional<SimCamera> front_camera;
    std::optional<SimCamera> side_camera;
    double noise_px = 0.8;                   // measured while holding: 0.77 px frame to frame
    double front_losses_per_s = 1.0 / 30.0;  // how often a sensor loses the marker
    double side_losses_per_s = 1.0 / 90.0;
    double loss_min_s = 0.3;  // and for how long
    double loss_max_s = 2.0;
    unsigned seed = 1;
};

class RiftSim {
  public:
    explicit RiftSim(const RiftSimParams& params = {});

    // One tracker round: the drone flies this command for step_s, then both sensors look.
    void step(const HoldCommand& command);

    double time_s() const { return time_s_; }
    // Where the drone really is: x right, y forward, z up, metres from home.
    const Vec3& position_m() const { return drone_.position_m(); }
    // What each sensor reports now, as an offset from where it sees home. Empty while lost.
    const std::optional<PixelOffset>& front() const { return front_; }
    const std::optional<PixelOffset>& side() const { return side_; }
    // Where the sensors would see a light at this place (metres from home), without noise: to mark
    // the corners of a simulated flight space.
    SpaceCorner corner_at(const Vec3& place_m) const;

  private:
    struct Sensor {
        SimCamera camera;
        PixelPoint home;
        double losses_per_s = 0.0;
        double lost_until_s = -1.0;
    };
    std::optional<PixelOffset> look(Sensor& sensor);

    RiftSimParams params_;
    SimDrone drone_;
    Sensor front_sensor_;
    Sensor side_sensor_;
    std::optional<PixelOffset> front_;
    std::optional<PixelOffset> side_;
    double time_s_ = 0.0;
    std::mt19937 random_;
};

}  // namespace lpd
