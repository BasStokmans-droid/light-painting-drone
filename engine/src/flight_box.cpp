#include "lpd/flight_box.hpp"

#include <algorithm>
#include <format>
#include <map>
#include <sstream>

namespace lpd {

void FlightBox::extend(const BoxPoint& point) {
    min.right_m = std::min(min.right_m, point.right_m);
    min.forward_m = std::min(min.forward_m, point.forward_m);
    min.up_m = std::min(min.up_m, point.up_m);
    max.right_m = std::max(max.right_m, point.right_m);
    max.forward_m = std::max(max.forward_m, point.forward_m);
    max.up_m = std::max(max.up_m, point.up_m);
}

bool FlightBox::contains(const BoxPoint& point, double margin_m) const {
    return point.right_m >= min.right_m + margin_m && point.right_m <= max.right_m - margin_m &&
           point.forward_m >= min.forward_m + margin_m &&
           point.forward_m <= max.forward_m - margin_m && point.up_m >= min.up_m + margin_m &&
           point.up_m <= max.up_m - margin_m;
}

void BoxRecorder::add(const BoxPoint& point) {
    if (!box_)
        box_ = FlightBox{point, point};
    else
        box_->extend(point);
}

std::string flight_box_to_text(const FlightBox& box) {
    return std::format("left_m {}\nright_m {}\nback_m {}\nfront_m {}\nbottom_m {}\ntop_m {}\n",
                       box.min.right_m, box.max.right_m, box.min.forward_m, box.max.forward_m,
                       box.min.up_m, box.max.up_m);
}

std::optional<FlightBox> flight_box_from_text(const std::string& text) {
    std::map<std::string, double> values;
    std::istringstream lines(text);
    std::string key;
    double value = 0.0;
    while (lines >> key >> value) values[key] = value;
    for (const char* needed : {"left_m", "right_m", "back_m", "front_m", "bottom_m", "top_m"})
        if (!values.contains(needed)) return std::nullopt;
    const FlightBox box{{values["left_m"], values["back_m"], values["bottom_m"]},
                        {values["right_m"], values["front_m"], values["top_m"]}};
    // Home must be inside the box.
    if (!box.contains({})) return std::nullopt;
    return box;
}

}  // namespace lpd
