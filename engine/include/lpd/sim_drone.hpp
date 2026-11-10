#pragma once

#include <deque>

#include "lpd/vec3.hpp"

namespace lpd {

// How the simulated drone behaves. Defaults are rough guesses for a DJI Mini 2 under Virtual Stick;
// real values come from test flights later.
struct SimDroneParams {
    double command_delay_s = 0.15;   // laptop -> phone -> remote -> drone
    double response_time_s = 0.30;   // how fast the speed follows a command (inertia)
    double max_speed_mps = 2.0;      // the drone refuses anything faster
    Vec3 drift_mps{0.05, 0.0, 0.0};  // steady air flow pushing it sideways
};

// A point-mass drone that is steered with velocity commands, like Virtual Stick.
// The simulation advances in fixed time steps, so the same inputs always give the same flight.
class SimDrone {
  public:
    SimDrone(const SimDroneParams& params, const Vec3& start_position_m, double time_step_s);

    // Advance one time step with this velocity command.
    void step(const Vec3& velocity_command_mps);

    const Vec3& position_m() const { return position_m_; }
    const Vec3& velocity_mps() const { return velocity_mps_; }

  private:
    SimDroneParams params_;
    double time_step_s_;
    Vec3 position_m_;
    Vec3 velocity_mps_;
    std::deque<Vec3> commands_in_flight_;  // sent, but not yet arrived at the drone
};

}  // namespace lpd
