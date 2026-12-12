#include "lpd/sim_drone.hpp"

#include <cmath>
#include <cstddef>

namespace lpd {

SimDrone::SimDrone(const SimDroneParams& params, const Vec3& start_position_m, double time_step_s)
    : params_(params),
      time_step_s_(time_step_s),
      position_m_(start_position_m),
      random_(params.seed) {
    // The delay is a queue of commands: each step one goes in and the oldest one comes out.
    const auto delay_steps =
        static_cast<std::size_t>(std::lround(params.command_delay_s / time_step_s));
    commands_in_flight_.assign(delay_steps, Vec3{});
}

void SimDrone::step(const Vec3& velocity_command_mps) {
    commands_in_flight_.push_back(clamp_length(velocity_command_mps, params_.max_speed_mps));
    const Vec3 arrived_mps = commands_in_flight_.front();
    commands_in_flight_.pop_front();

    // Inertia as a first-order lag: each step the speed closes the same fraction of the gap to
    // the command, so after about response_time_s it has covered ~63% of a sudden change.
    const double blend = time_step_s_ / (params_.response_time_s + time_step_s_);
    velocity_mps_ += (arrived_mps - velocity_mps_) * blend;
    // Each gust fades over gust_time_s while new random pushes come in: strength stays about
    // gust_mps, and the direction wanders.
    std::normal_distribution<double> push(0.0, 1.0);
    const double fade = time_step_s_ / params_.gust_time_s;
    const double kick = std::sqrt(2.0 * fade);
    gust_now_mps_.x += -gust_now_mps_.x * fade + params_.gust_mps.x * kick * push(random_);
    gust_now_mps_.y += -gust_now_mps_.y * fade + params_.gust_mps.y * kick * push(random_);
    gust_now_mps_.z += -gust_now_mps_.z * fade + params_.gust_mps.z * kick * push(random_);
    position_m_ += (velocity_mps_ + params_.drift_mps + gust_now_mps_) * time_step_s_;
}

}  // namespace lpd
