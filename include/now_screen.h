// MyAstroDisplay - the "Now" screen: big score, verdict as the background colour, clouds, Moon.
#pragma once

#include <lvgl.h>

#include "summary.h"

namespace mad {

// Builds the screen and its widgets, without showing it. Call once, after display_init().
lv_obj_t* now_screen_create();

// Makes it the active screen.
void now_screen_show();

// Shows a summary. Unknown values read "-"; texts come from summary.labels, English otherwise.
void now_screen_update(const Summary& summary);

}  // namespace mad
