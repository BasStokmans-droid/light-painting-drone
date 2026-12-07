#pragma once

#include <optional>
#include <string>
#include <string_view>

namespace lpd {

// What one Rift sensor saw of the blinking IR marker in one frame, as rift_view sends it:
//   rift SERIAL STATUS CONFIRMED X Y
// for example "rift WMTD305C4000QQ seen 1 612.5 433.0". STATUS is search (not found yet), seen
// (in this frame) or dark (in a blink: the last position is kept). CONFIRMED is 1 once the spot
// has blinked like the marker, so it is not a lamp. X and Y are pixels in the 1280 x 960 picture.
struct RiftSighting {
    std::string serial;
    bool searching = true;
    bool dark = false;
    bool confirmed = false;
    double x_px = 0.0;
    double y_px = 0.0;

    // Whether the drone may steer on this: the marker is found and has proved it blinks.
    bool usable() const { return !searching && confirmed; }
};

// Reads one message. Nothing if it is not a well-formed Rift message.
std::optional<RiftSighting> parse_rift_message(std::string_view message);

}  // namespace lpd
