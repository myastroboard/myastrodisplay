// MyAstroDisplay - the event animations, played over whatever screen is shown.
//
// One drawing per family of events (event_status.h), on a starry background, with the event's
// title and its moment ("in 7 min", "Happening now") below. Drawn with LVGL shapes and
// animations; the Moon and the planets are pictures (moon_canvas.h, planet_images.h). It stays
// while the event is coming or under way (the caller updates the moment and closes it when the
// event is over); a tap closes it.
#pragma once

#include <string>
#include <vector>

#include "event_status.h"
#include "summary.h"

namespace mad {

// kind refines the drawing within its family (the Sun or the Moon for a transit), bodies the
// planets to show (Event::bodies): without one the firmware can draw, a plain disc stands for it.
void event_animation_play(const std::string& kind, Importance importance, const std::string& title,
                          const std::string& moment, const std::vector<std::string>& bodies = {});

// False once closed, by the caller or by a tap.
bool event_animation_playing();

void event_animation_set_moment(const std::string& moment);

void event_animation_close();

}  // namespace mad
