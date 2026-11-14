#pragma once

#include <optional>

#include "lpd/led_tracker.hpp"

namespace lpd {

// How far the LED is from home, in image pixels, as the camera sees it: x grows to the right of
// the picture and y grows downwards. The camera faces the drone, so the drone's right is minus x.
struct PixelOffset {
    double x_px = 0.0;
    double y_px = 0.0;
};

// The spot in the image where the drone should stay. Set it once while hovering, then compare
// every new detection with it.
class HomePoint {
  public:
    void set(const LedDetection& led) { home_ = led; }
    bool is_set() const { return home_.has_value(); }
    std::optional<LedDetection> position() const { return home_; }

    std::optional<PixelOffset> offset_of(const LedDetection& led) const {
        if (!home_) return std::nullopt;
        return PixelOffset{led.x_px - home_->x_px, led.y_px - home_->y_px};
    }

  private:
    std::optional<LedDetection> home_;
};

}  // namespace lpd
