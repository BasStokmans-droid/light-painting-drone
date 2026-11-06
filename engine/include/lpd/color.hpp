#pragma once

#include <cstdint>

namespace lpd {

// One LED colour: red, green, blue and the separate white LED, each 0-255.
struct Rgbw {
    std::uint8_t r = 0;
    std::uint8_t g = 0;
    std::uint8_t b = 0;
    std::uint8_t w = 0;

    bool operator==(const Rgbw&) const = default;
    constexpr bool is_off() const { return r == 0 && g == 0 && b == 0 && w == 0; }
};

inline constexpr Rgbw kLedOff{};

}  // namespace lpd
