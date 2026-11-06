#pragma once

#include <optional>
#include <string_view>
#include <vector>

#include "lpd/show.hpp"

namespace lpd {

// Ready-made shows, until shows are loaded from files.
StrokeShow sun_show();
StrokeShow fox_show();

// The show with this name ("sun", "fox"), or nothing if there is no such show.
std::optional<StrokeShow> find_show(std::string_view name);

}  // namespace lpd
