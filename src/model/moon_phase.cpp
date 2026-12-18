// MyAstroDisplay - which part of the Moon's disc is lit.
#include "moon_phase.h"

#include <algorithm>
#include <cmath>

namespace mad {

float moon_lit(float x, float y, int illumination_pct, bool waxing, float pixel) {
    const int pct = std::clamp(illumination_pct, 0, 100);
    if (pct == 0 || pct == 100) {
        return pct == 0 ? 0.0F : 1.0F;  // No terminator to smooth along the edge of the disc.
    }
    // On each row the lit part runs from the terminator to the edge of the lit side, and is the
    // illuminated fraction of the row's width.
    const float half_width = std::sqrt(std::max(0.0F, 1.0F - y * y));
    const float terminator = (1.0F - 2.0F * static_cast<float>(pct) / 100.0F) * half_width;
    const float towards_lit_side = waxing ? x : -x;
    return std::clamp((towards_lit_side - terminator) / pixel + 0.5F, 0.0F, 1.0F);
}

float moon_disc_coverage(float x, float y, float pixel) {
    return std::clamp((1.0F - std::sqrt(x * x + y * y)) / pixel + 0.5F, 0.0F, 1.0F);
}

}  // namespace mad
