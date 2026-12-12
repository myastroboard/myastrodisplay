// MyAstroDisplay - the "Sun and Moon" screen: the 24 h from noon to noon, the night in the middle.
//
// The sky behind takes the colour of the Sun's phase (day, the three twilights, full night), from
// the Sun's own altitude; the Sun's and the Moon's altitude curves cross the horizon line; a line
// marks the present, with the Sun and the Moon where they are now. Above: full night, from
// astronomical dusk to dawn; below: the Moon's next rise and set. The screen exists only when the
// server sends the sky track (screen_deck.h).
#pragma once

#include <lvgl.h>

#include <cstdint>
#include <optional>

#include "summary.h"

namespace mad {

// Builds the screen, without showing it. Call once, after display_init(). on_input gets every
// event of the screen (touch navigation).
void sky_screen_create(lv_event_cb_t on_input);

// Fills it from the summary, the present at now_unix (unknown until the clock is set: no marker).
void sky_screen_update(const Summary& summary, std::optional<int64_t> now_unix);
void sky_screen_show();

}  // namespace mad
