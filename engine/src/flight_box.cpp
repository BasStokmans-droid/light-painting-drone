#include "lpd/flight_box.hpp"

namespace lpd {

bool FlightBox::contains(const BoxPoint& point, double margin_m) const {
    return point.right_m >= min.right_m + margin_m && point.right_m <= max.right_m - margin_m &&
           point.forward_m >= min.forward_m + margin_m &&
           point.forward_m <= max.forward_m - margin_m && point.up_m >= min.up_m + margin_m &&
           point.up_m <= max.up_m - margin_m;
}

}  // namespace lpd
