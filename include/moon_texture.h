// MyAstroDisplay - the Moon's surface, the same texture as MyAstroBoard's (scripts/gen_moon.mjs).
#pragma once

#include <cstdint>

namespace mad {

constexpr int kMoonTextureSize = 92;

// Red, green, blue per pixel, row by row; the Moon's disc touches the four sides.
extern const uint8_t kMoonTexture[kMoonTextureSize * kMoonTextureSize * 3];

}  // namespace mad
