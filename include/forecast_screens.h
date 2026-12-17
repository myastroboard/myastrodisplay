// MyAstroDisplay - the screens about the hours and nights ahead: "Next hours" (weather), "Next
// nights" (darkness) and "Moon" (its phase and next phases).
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
void forecast_screens_create(lv_event_cb_t on_input);

// The next 6 hours under drawn headings (cloud, thermometer, rain, wind) and their units: clouds,
// temperature (amber when dew is likely), rain probability, wind; the
// hours of full night marked.
void weather_screen_update(const Summary& summary);
void weather_screen_show();

// The coming nights as bars of darkness (moonless astronomical night), a Moon under each as
// bright as it gets; the next dark night above them. today: the local date (days since
// 1970-01-01), unknown until the clock is set.
void nights_screen_update(const Summary& summary, std::optional<int64_t> today);
void nights_screen_show();

// The Moon drawn at its phase (lit side as seen from the northern hemisphere), its illumination,
// waxing or waning, its next rise and set, and the next new and full Moons with a countdown.
void moon_screen_update(const Summary& summary, std::optional<int64_t> today);
void moon_screen_show();

}  // namespace mad
