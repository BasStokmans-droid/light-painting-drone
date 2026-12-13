#include "lpd/rift_sim.hpp"

namespace lpd {

RiftSim::RiftSim(const RiftSimParams& params)
    : params_(params),
      drone_(params.drone, params.start_m, params.step_s),
      random_(params.seed + 1000) {
    const double df = params.front_distance_m;
    const double ds = params.side_distance_m;
    front_sensor_.camera = {.position_m = {0.0, df, params.front_height_m},
                            .look = {0.0, -1.0, 0.0},
                            .image_right = {-1.0, 0.0, 0.0},
                            .image_down = {0.0, 0.0, -1.0},
                            .fx_px = params.front_right_px_per_m * df,
                            .fy_px = params.front_up_px_per_m * df};
    side_sensor_.camera = {.position_m = {-ds, 0.0, params.side_height_m},
                           .look = {1.0, 0.0, 0.0},
                           .image_right = {0.0, -1.0, 0.0},
                           .image_down = {0.0, 0.0, -1.0},
                           .fx_px = params.side_forward_px_per_m * ds,
                           .fy_px = params.side_up_px_per_m * ds};
    if (params.front_camera) front_sensor_.camera = *params.front_camera;
    if (params.side_camera) side_sensor_.camera = *params.side_camera;
    front_sensor_.losses_per_s = params.front_losses_per_s;
    side_sensor_.losses_per_s = params.side_losses_per_s;
    for (Sensor* sensor : {&front_sensor_, &side_sensor_})
        sensor->home = *project(sensor->camera, {});
    front_ = look(front_sensor_);
    side_ = look(side_sensor_);
}

void RiftSim::step(const HoldCommand& command) {
    drone_.step({command.right_mps, command.forward_mps, command.up_mps});
    time_s_ += params_.step_s;
    front_ = look(front_sensor_);
    side_ = look(side_sensor_);
}

SpaceCorner RiftSim::corner_at(const Vec3& place_m) const {
    const auto front = project(front_sensor_.camera, place_m);
    const auto side = project(side_sensor_.camera, place_m);
    if (!front || !side) return {};  // behind a sensor
    return {.front = {.x_px = front->x_px, .y_px = front->y_px},
            .side = {.x_px = side->x_px, .y_px = side->y_px}};
}

std::optional<PixelOffset> RiftSim::look(Sensor& sensor) {
    std::uniform_real_distribution<double> chance(0.0, 1.0);
    if (time_s_ < sensor.lost_until_s) return std::nullopt;
    if (chance(random_) < sensor.losses_per_s * params_.step_s) {
        std::uniform_real_distribution<double> how_long(params_.loss_min_s, params_.loss_max_s);
        sensor.lost_until_s = time_s_ + how_long(random_);
        return std::nullopt;
    }
    const auto seen = project(sensor.camera, drone_.position_m());
    if (!seen) return std::nullopt;
    std::normal_distribution<double> noise(0.0, params_.noise_px);
    return PixelOffset{seen->x_px - sensor.home.x_px + noise(random_),
                       seen->y_px - sensor.home.y_px + noise(random_)};
}

}  // namespace lpd
