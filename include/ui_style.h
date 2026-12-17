// MyAstroDisplay - colours and widgets shared by the screens.
#pragma once

#include <lvgl.h>

#include "summary.h"

namespace mad {

constexpr uint32_t kColorBackground = 0x10141C;  // Screens without a verdict colour.
constexpr uint32_t kColorMuted = 0x9FB3C8;       // Titles and secondary text.
constexpr uint32_t kColorText = 0xE6ECF2;
constexpr uint32_t kColorTrack = 0x1C2433;  // Empty part of progress bars.
constexpr uint32_t kColorNight = 0x5B6BD6;  // The strip under the night hours.
constexpr uint32_t kColorDay = 0x3A4250;    // The mark under the day hours.
constexpr uint32_t kColorWarning = 0xFFD27A;

// The verdict as a colour: full background on "Now", bars on "Hour by hour".
lv_color_t verdict_color(Verdict verdict);

// The colour of an event's importance (dot in the list, accent of its animation).
lv_color_t importance_color(Importance importance);

// A fresh screen with the plain background, not scrollable.
lv_obj_t* make_screen(uint32_t background);

// A centred, single-line label (long text ends in "...") of the given width.
lv_obj_t* make_label(lv_obj_t* parent, const lv_font_t* font, int32_t width, uint32_t color);

// A filled, non-clickable rectangle, sized and placed by the caller.
lv_obj_t* make_rect(lv_obj_t* parent);

// A filled disc of the given diameter, placed by the caller.
lv_obj_t* make_disc(lv_obj_t* parent, int32_t size, uint32_t color);

// Loads screen unless it is already the active one.
void show_screen(lv_obj_t* screen);

}  // namespace mad
