#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace lpd {

// The names of the cameras Windows knows, in the order OpenCV numbers them (DirectShow's order).
// Empty on other systems. Those numbers can change between restarts; the names don't.
std::vector<std::string> list_cameras();

// The number of the one camera whose name contains `part`, ignoring upper and lower case.
// Nothing if no camera matches, or more than one does: better to stop than to guess.
std::optional<int> find_camera(const std::vector<std::string>& names, std::string_view part);

}  // namespace lpd
