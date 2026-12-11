#pragma once
// The space the drone may use, like the boundary you draw for a VR headset: a box around home,
// in metres from home (right, forward, up), recorded by moving the marker along its edges. The
// flight code never steers the drone out of it, and doesn't start a move that would leave it.

#include <optional>
#include <string>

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

    // Grows the box so this point is inside.
    void extend(const BoxPoint& point);
    // Whether the point is inside, at least margin_m from every edge.
    bool contains(const BoxPoint& point, double margin_m = 0.0) const;
};

// A box that starts as the first point it is given.
class BoxRecorder {
  public:
    void add(const BoxPoint& point);
    const std::optional<FlightBox>& box() const { return box_; }

  private:
    std::optional<FlightBox> box_;
};

// Saved as text, one edge per line, so it can be read and changed by hand.
std::string flight_box_to_text(const FlightBox& box);
// Nothing if a line is missing, or an edge is not on the right side of home.
std::optional<FlightBox> flight_box_from_text(const std::string& text);

}  // namespace lpd
