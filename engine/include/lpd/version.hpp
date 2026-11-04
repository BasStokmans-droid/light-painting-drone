#pragma once

#include <string_view>

namespace lpd {

// Project version, e.g. "0.1.0". Set by CMake from project(VERSION ...).
std::string_view version() noexcept;

}  // namespace lpd
