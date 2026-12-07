#pragma once
// The size of a Rift CV1 sensor picture: 1280 x 960, 8-bit grey, one byte per pixel.

namespace rift {

constexpr int kWidth = 1280;
constexpr int kHeight = 960;
constexpr int kFrameSize = kWidth * kHeight;

}  // namespace rift
