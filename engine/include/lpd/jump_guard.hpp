#pragma once

#include <optional>

namespace lpd {

// Refuses a marker position the drone can't have reached: one too far from the last position
// it trusted. The allowed distance grows with the time since then, so a drone that really drifted
// while the marker was not trusted is found again. A tracker that jumps to another bright spot
// (a reflection, a lamp) is not believed until that spot is close to where the drone could be.
struct JumpGuardParams {
    double max_jump_px = 15.0;  // allowed straight away: a few frames of the fastest movement
    double drift_px_s = 30.0;   // added per second since the last trusted position
};

class JumpGuard {
  public:
    JumpGuard() = default;
    explicit JumpGuard(const JumpGuardParams& params) : params_(params) {}

    // Whether to trust the marker at this position now.
    bool accept(double now_s, double x_px, double y_px);

  private:
    struct Trusted {
        double time_s;
        double x_px;
        double y_px;
    };
    JumpGuardParams params_;
    std::optional<Trusted> last_;
};

}  // namespace lpd
