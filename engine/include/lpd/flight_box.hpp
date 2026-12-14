#pragma once
// The space the drone may use, like the boundary you draw for a VR headset: a box around home,
// in metres from home. The flight code never steers the drone out of it, and doesn't start a path
// that would leave it. recorded_box.hpp records one by carrying the drone along its edges.

namespace lpd {

// A position in metres from home, from the drone's point of view.
struct BoxPoint {
    double right_m = 0.0;
    double forward_m = 0.0;
    double up_m = 0.0;
};

struct FlightBox {
    BoxPoint min;  // the left, back and bottom edges (usually negative)
    BoxPoint max;  // the right, front and top edges

    // Whether the point is inside, at least margin_m from every edge.
    bool contains(const BoxPoint& point, double margin_m = 0.0) const;
};

}  // namespace lpd
