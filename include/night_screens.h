// MyAstroDisplay - the night screens: "Hour by hour", "Tonight" (events) and "Plan".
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
void night_screens_create(lv_event_cb_t on_input);

// 12 bars from 18:00, coloured by verdict; a mark under each bar, blue for night hours, day
// hours dimmed. Tonight's score and best window above them.
void hourly_screen_update(const Summary& summary);
void hourly_screen_show();

// Up to 4 events with their time; past ones dimmed, a countdown on those whose reminder is on.
// now_unix: the current time, unknown until the clock is set.
void tonight_screen_update(const Summary& summary, std::optional<int64_t> now_unix);
void tonight_screen_show();

// The running (or upcoming) plan: current target, progress, next target, end.
void plan_screen_update(const Summary& summary);
void plan_screen_show();

}  // namespace mad
