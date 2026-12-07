#include "lpd/rift_message.hpp"

#include <sstream>

namespace lpd {

std::optional<RiftSighting> parse_rift_message(std::string_view message) {
    std::istringstream words{std::string(message)};
    std::string kind;
    std::string status;
    int confirmed = 0;
    RiftSighting sighting;
    if (!(words >> kind >> sighting.serial >> status >> confirmed >> sighting.x_px >>
          sighting.y_px))
        return std::nullopt;
    if (kind != "rift") return std::nullopt;
    if (status == "search") {
        sighting.searching = true;
    } else if (status == "seen" || status == "dark") {
        sighting.searching = false;
        sighting.dark = status == "dark";
    } else {
        return std::nullopt;
    }
    sighting.confirmed = confirmed == 1;
    return sighting;
}

}  // namespace lpd
