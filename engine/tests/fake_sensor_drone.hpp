#pragma once
// A drone as the two Rift sensors see it, for tests: it flies the commanded speeds exactly, and
// the sensors turn its position (metres from home) into pixel offsets with fixed scales.

#include <optional>

#include "lpd/calibration.hpp"
#include "lpd/hold_command.hpp"
#include "lpd/home_point.hpp"

namespace test {

struct FakeSensorDrone {
    // How the sensors see it: right is minus x in the front sensor, up is minus y in both.
    double right_px_per_m = -200.0;
    double up_px_per_m = -300.0;
    double forward_px_per_m = -370.0;
    double side_up_px_per_m = -230.0;
    // Where it is, in metres from home.
    double right_m = 0.0;
    double up_m = 0.0;
    double forward_m = 0.0;
    double right_response = 1.0;   // 0: ignores right commands
    double drift_right_mps = 0.0;  // the air pushing it, whatever it is told

    lpd::PixelOffset front() const { return {right_m * right_px_per_m, up_m * up_px_per_m}; }
    lpd::PixelOffset side() const {
        return {forward_m * forward_px_per_m, up_m * side_up_px_per_m};
    }

    void fly(const lpd::HoldCommand& command, double dt_s) {
        right_m += (command.right_mps * right_response + drift_right_mps) * dt_s;
        up_m += command.up_mps * dt_s;
        forward_m += command.forward_mps * dt_s;
    }

    lpd::Calibration true_calibration() const {
        return {.right = {right_px_per_m},
                .up = {up_px_per_m},
                .forward = lpd::AxisScale{forward_px_per_m},
                .side_up = lpd::AxisScale{side_up_px_per_m}};
    }
};

}  // namespace test
