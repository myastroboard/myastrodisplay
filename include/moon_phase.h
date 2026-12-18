// MyAstroDisplay - which part of the Moon's disc is lit, drawn as MyAstroBoard draws it.
#pragma once

namespace mad {

// How much of a pixel is lit, 0 (shadow) to 1, for a disc of radius 1 centred on 0,0 (x to the
// right, y down). The terminator is half an ellipse from pole to pole; the lit side is on the
// right while waxing (as seen from the northern hemisphere), on the left while waning. pixel is
// the pixel's width in the same unit: the terminator is smoothed over it.
float moon_lit(float x, float y, int illumination_pct, bool waxing, float pixel);

// How much of a pixel is inside that disc, 0 to 1, its edge smoothed the same way.
float moon_disc_coverage(float x, float y, float pixel);

}  // namespace mad
