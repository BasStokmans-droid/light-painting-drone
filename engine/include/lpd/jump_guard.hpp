#pragma once

#include <optional>

namespace lpd {

// Refuses a marker position the drone can't have reached: one too far from the last position
// that was trusted. The allowed distance grows with the time since then, so a drone that really
// drifted while the marker was not trusted is found again, but never beyond a limit: after a long
// loss, a spot far away is more likely something else than the drone.
// Checking and remembering are separate steps, so a position is only remembered once every other
// safety check has passed too. A wrong spot never becomes the place to compare with.
struct JumpGuardParams {
    double max_jump_px = 15.0;      // allowed straight away: a few frames of the fastest movement
    double drift_px_s = 60.0;       // added per second: about the hold's top speed, 0.2 m/s
    double max_allowed_px = 150.0;  // never more than this, however long it was not trusted
};

class JumpGuard {
  public:
    JumpGuard() = default;
    explicit JumpGuard(const JumpGuardParams& params) : params_(params) {}

    // Whether the marker could really be at this position now. Always true with nothing to
    // compare with yet.
    bool plausible(double now_s, double x_px, double y_px) const;
    // Remembers this position as the last one trusted.
    void trust(double now_s, double x_px, double y_px) { last_ = Trusted{now_s, x_px, y_px}; }
    // Forgets it: the next position is trusted as it is.
    void reset() { last_.reset(); }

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
