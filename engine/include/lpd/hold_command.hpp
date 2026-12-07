#pragma once

namespace lpd {

// What to send to the drone this frame: speeds in m/s, from the drone's point of view.
struct HoldCommand {
    double right_mps = 0.0;
    double up_mps = 0.0;
    double forward_mps = 0.0;
};

}  // namespace lpd
