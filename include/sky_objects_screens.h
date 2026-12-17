// MyAstroDisplay - the screens about what is in the sky: "Targets" (SkyTonight's best deep-sky
// objects), "Planets" (those up tonight) and "Coming up" (notable events after tonight's).
//
// Each is built once and filled from the summary; the screen deck (screen_deck.h) decides which
// one is shown and hides the ones with nothing to show.
#pragma once

#include <lvgl.h>

#include <cstdint>
#include <optional>

#include "summary.h"

namespace mad {

// Builds the three screens, without showing them. Call once, after display_init(). on_input gets
// every event of the screens (touch navigation).
void sky_objects_screens_create(lv_event_cb_t on_input);

// Up to 3 targets, best first: a small picture of the object's type, its name, type and
// constellation, highest altitude, when it is highest and its magnitude.
void targets_screen_update(const Summary& summary);
void targets_screen_show();

// Up to 4 planets by transit: a disc of the planet's colour, its name and highest altitude, its
// transit and its rise and set.
void planets_screen_update(const Summary& summary);
void planets_screen_show();

// Up to 3 coming events: their importance, day, a countdown in days, the time and title.
// today: the local date (days since 1970-01-01), unknown until the clock is set.
void upcoming_screen_update(const Summary& summary, std::optional<int64_t> today);
void upcoming_screen_show();

}  // namespace mad
