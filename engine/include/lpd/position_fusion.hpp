#pragma once

#include <optional>
#include <vector>

#include "lpd/home_point.hpp"

namespace lpd {

// Where a position came from: the LED itself, or the drone's body moved to where its LED sits.
enum class PositionSource { kLed, kDrone };

struct FusedPosition {
    PixelOffset point;  // where the LED is, in image pixels
    PositionSource source = PositionSource::kLed;
};

struct FusionParams {
    double learn_rate = 0.1;       // how fast the LED-to-drone offset follows new measurements
    int frames_to_trust = 15;      // both seen this often before the drone may stand in for the LED
    double max_led_gap_px = 150;   // a drone candidate further from the LED than this is not it
    double max_jump_px = 60;       // between frames; further means another moving thing
    int max_stand_in_frames = 60;  // about 2 s at 30 fps: longer without the LED is "lost"
};

// Decides, for one camera, where the LED is. If the camera sees the LED, that's the answer. If not,
// the drone's body stands in: the LED sits at the front of the drone, not at its centre, so while
// both are visible this learns the offset between the two, and adds it to the drone's centre
// when the LED is out. Without that offset, every switch would make the position jump.
class PositionFusion {
  public:
    explicit PositionFusion(const FusionParams& params = {}) : params_(params) {}

    // Every frame: the LED if seen, and the centres of everything the drone detector found (it
    // can find more than one moving thing). Returns where the LED is, or nothing.
    std::optional<FusedPosition> update(const std::optional<PixelOffset>& led,
                                        const std::vector<PixelOffset>& drone_candidates);

    // The learned offset from the drone's centre to its LED, once it can be trusted.
    std::optional<PixelOffset> led_offset() const;

  private:
    // The candidate closest to `near`, if it is within `max_px` of it.
    static std::optional<PixelOffset> closest(const std::vector<PixelOffset>& candidates,
                                              const PixelOffset& near, double max_px);

    FusionParams params_;
    PixelOffset offset_;  // LED minus drone centre, averaged
    int both_seen_ = 0;
    int standing_in_ = 0;              // frames in a row the drone has stood in for the LED
    std::optional<PixelOffset> last_;  // the last position given out
};

}  // namespace lpd
