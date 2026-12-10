// MyAstroDisplay - the "Now" screen: big score, verdict as the background colour, clouds, Moon.
#pragma once

#include <lvgl.h>

#include <cstddef>

#include "summary.h"

namespace mad {

// Builds the screen and its widgets, without showing it. Call once, after display_init().
lv_obj_t* now_screen_create();

// Makes it the active screen.
void now_screen_show();

// A line in place of the "Now" title while the server cannot be reached; null clears it.
void now_screen_set_problem(const char* problem);

// Shows a summary; in rotation mode, the location at location_index. Unknown values read "-";
// texts come from summary.labels, English otherwise.
void now_screen_update(const Summary& summary, std::size_t location_index = 0);

}  // namespace mad
