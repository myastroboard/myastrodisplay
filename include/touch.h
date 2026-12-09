// MyAstroDisplay - CST816 touch controller as an LVGL pointer.
#pragma once

namespace mad {

// Resets the controller, checks it answers, and registers it with LVGL. Needs display_init().
// Returns false (and the screen still works without touch) when the controller is missing.
bool touch_init();

// Puts the controller in its lowest-power mode; only a reset (touch_init) wakes it up.
void touch_sleep();

}  // namespace mad
