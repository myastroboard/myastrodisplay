// MyAstroDisplay - the "Now" screen: big score, verdict as the background colour, clouds, Moon.
#pragma once

#include "summary.h"

namespace mad {

// Builds the screen's widgets on the active LVGL screen. Call once, after display_init().
void now_screen_create();

// Shows a summary. Unknown values read "-"; texts come from summary.labels, English otherwise.
void now_screen_update(const Summary& summary);

}  // namespace mad
